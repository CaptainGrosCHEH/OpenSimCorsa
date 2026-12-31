#!/usr/bin/env python3
"""Fabrique le modele 3D et les images de la Boxer RS, a partir de la Boxer 96 RSR de Speed Dreams
(contenu/outils/boxer/) et du volant et du pilote de la Cavallo 360. Demande numpy et Pillow.
Usage, depuis la racine du depot : python3 contenu/outils/boxer.py
Les reglages (.xml) sont faits par voitures.py ; les apercus sont des captures du jeu."""
import math
import os
import re

import cockpit
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

SRC = 'contenu/outils/boxer/'
CAV = 'speed-dreams-data/data/cars/models/sc-cavallo-360/'
OUT = 'contenu/cars/models/sc-boxer-rs/'
ID = 'sc-boxer-rs'
# The body of the RSR is brought to the length, height and width of the modern car
SCALE = np.array([1.032, 1.045, 1.0])
FONT = '/usr/share/fonts/truetype/dejavu/DejaVuSans-BoldOblique.ttf'
FONT2 = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'

# ---------------------------------------------------------------- 3D model


class Mesh:
    """An object of the .acc file, made of triangles."""

    def __init__(self, name, texture):
        self.name, self.texture, self.v, self.t = name, texture, [], []

    def tri(self, a, b, c, ua, ub, uc):
        n = len(self.v)
        self.v += [a, b, c]
        self.t.append(((n, ua), (n + 1, ub), (n + 2, uc)))

    def quad(self, a, b, c, d, ua, ub, uc, ud):
        self.tri(a, b, c, ua, ub, uc)
        self.tri(a, c, d, ua, uc, ud)

    def plate(self, outline, z, thickness, k=2.0):
        """A vertical plate, from its outline in the x, y plane (convex parts are cut by ear)."""
        z0, z1 = z - thickness / 2, z + thickness / 2
        for i, j, l in ears(outline):
            p, q, r = outline[i], outline[j], outline[l]
            uv = [(a[0] * k, a[1] * k) for a in (p, q, r)]
            self.tri((*p, z1), (*q, z1), (*r, z1), *uv)
            self.tri((*r, z0), (*q, z0), (*p, z0), *uv[::-1])
        n = len(outline)
        for i in range(n):
            p, q = outline[i], outline[(i + 1) % n]
            self.quad((*p, z0), (*q, z0), (*q, z1), (*p, z1), (p[0] * k, 0), (q[0] * k, 0), (q[0] * k, .02), (p[0] * k, .02))

    def text(self, mat=0):
        out = ['OBJECT poly', 'name "%s"' % self.name]
        out += ['texture "%s" %s' % (self.texture, t) for t in ('base', 'tiled', 'skids', 'shad')]
        out.append('numvert %d' % len(self.v))
        for t in self.t:
            a, b, c = (np.array(self.v[i[0]]) for i in t)
            n = np.cross(b - a, c - a)
            n = n / (np.linalg.norm(n) or 1)
            out += ['%.5f %.5f %.5f %.4f %.4f %.4f' % (*p, *n) for p in (a, b, c)]
        out.append('numsurf %d' % len(self.t))
        for t in self.t:
            out += ['SURF 0x14', 'mat %d' % mat, 'refs 3']
            out += ['%d ' % i + ' '.join(['%.5f %.5f' % uv] * 4) for i, uv in t]
        return out + ['kids 0']


def area(p):
    return sum(p[i][0] * p[(i + 1) % len(p)][1] - p[(i + 1) % len(p)][0] * p[i][1] for i in range(len(p))) / 2


def ears(p):
    """Triangles, counterclockwise, of a simple polygon."""
    idx = list(range(len(p)))
    if area(p) < 0:
        idx.reverse()
    cross = lambda a, b, c: (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
    while len(idx) > 3:
        for k in range(len(idx)):
            i, j, l = idx[k - 1], idx[k], idx[(k + 1) % len(idx)]
            if cross(p[i], p[j], p[l]) <= 0:
                continue
            if any(cross(p[i], p[j], p[m]) >= 0 and cross(p[j], p[l], p[m]) >= 0 and cross(p[l], p[i], p[m]) >= 0
                   for m in idx if m not in (i, j, l)):
                continue
            yield i, j, l
            idx.pop(k)
            break
        else:
            raise ValueError('polygone')
    yield tuple(idx)


def foil(chord, thick, camber, n=9):
    """Closed outline of an upside down wing profile ; x from 0 (leading edge) to -chord."""
    s = [(1 - math.cos(math.pi * i / n)) / 2 for i in range(n + 1)]
    half = lambda x: 5 * thick * (.2969 * x ** .5 - .126 * x - .3516 * x * x + .2843 * x ** 3 - .1036 * x ** 4)
    mean = lambda x: -4 * camber * x * (1 - x)
    top = [(-chord * x, chord * (mean(x) + half(x))) for x in s]
    low = [(-chord * x, chord * (mean(x) - half(x))) for x in s]
    return top + low[-2:0:-1]


def wing_span(mesh, profile, at, angle, width, paint=None):
    """Extrude a profile over the width of the car. Tips slightly lower, as on the real thing."""
    c, s = math.cos(angle), math.sin(angle)
    zs = np.linspace(-width / 2, width / 2, 13)
    ring = []
    for z in zs:
        drop = .035 * max(0, abs(z) / (width / 2) - .55) / .45
        ring.append([(at[0] + x * c + y * s, at[1] - x * s + y * c - drop, z) for x, y in profile])
    n = len(profile)
    for a in range(len(zs) - 1):
        for i in range(n):
            j = (i + 1) % n
            uv = lambda q, k: (q[2] * 2, k / n * 1.2)
            p = ring[a][i], ring[a][j], ring[a + 1][j], ring[a + 1][i]
            mesh.quad(p[0], p[3], p[2], p[1], uv(p[0], i), uv(p[3], i), uv(p[2], i + 1), uv(p[1], i + 1))


def triangles(o):
    """Triangles of the roof lining, which keeps the sky from the cabin."""
    if not o[1].startswith('name "INTUPPER'):
        return None
    i = next(i for i, l in enumerate(o) if l.startswith('numvert'))
    n = int(o[i].split()[1])
    v = [[float(x) for x in l.split()[:3]] for l in o[i + 1:i + 1 + n]]
    t = []
    while i < len(o):
        if o[i].startswith('refs'):
            r = [int(l.split()[0]) for l in o[i + 1:i + 1 + int(o[i].split()[1])]]
            t += [[v[a], v[b], v[c]] for a, b, c in zip(r, r[1:], r[2:]) if len({a, b, c}) == 3]
        i += 1
    return np.array(t)


def cloth(o):
    """Give the lining of the roof and of the pillars its cloth, laid by their position."""
    o[:] = [l.replace(ID + '.png', 'garniture.png').replace('mat 0', 'mat 1') for l in o]
    i = next(i for i, l in enumerate(o) if l.startswith('numvert'))
    n = int(o[i].split()[1])
    v = [[float(x) for x in l.split()[:3]] for l in o[i + 1:i + 1 + n]]
    while i < len(o):
        if o[i].startswith('refs'):
            k = int(o[i].split()[1])
            for j in range(i + 1, i + 1 + k):
                p = v[int(o[j].split()[0])]
                o[j] = '%s %.4f %.4f' % (o[j].split()[0], p[0] * 3.3, (p[1] + p[2]) * 3.3)
            i += k
        i += 1


def model():
    lines = open(SRC + 'ls2-boxer-96rsr.acc', encoding='latin1').read().replace('\r', '').split('\n')
    first = next(i for i, l in enumerate(lines) if l == 'OBJECT poly')
    objects, cur = [], None
    for l in lines[first:]:
        if l.startswith('OBJECT'):
            cur = []
            objects.append(cur)
        cur.append(l)
    # Replaced : the wing, and the driver and steering wheel, which are animated here
    drop = ('DRIVER', 'DRIVERHAND', 'HEAD_', 'STEERINGWHE', '1REARWING', '3REARWING', '8REARWING', '9REARWING',
            '11WINGLET', 'RWINGHOLDER', 'ANTENNA', 'WIPER',
            'CABINCELL', 'CONSOLEFRON', 'CONSOLETOP', 'ROLLBAR', 'SEATLEFT', 'STENGTHENER', 'INNERFRAME')
    out = []
    for o in objects:
        name = re.search('"(.*)"', o[1])[1]
        if name.startswith(drop):
            continue
        n, i = 0, 0
        while i < len(o):
            if o[i].startswith('numvert'):
                n = int(o[i].split()[1])
                for k in range(i + 1, i + 1 + n):
                    f = [float(x) for x in o[k].split()]
                    p, q = np.array(f[:3]) * SCALE, np.array(f[3:6]) / SCALE
                    q = q / (np.linalg.norm(q) or 1)
                    o[k] = '%.6f %.6f %.6f %.6f %.6f %.6f' % (*p, *q)
                i += n
            i += 1
        out.append([l.replace('ls2-boxer-96rsr', ID) for l in o if l.strip()])

    carbon = 'carbone.png'
    # Rear wing : main plane and flap, side plates, two swan neck supports holding it from above
    w = Mesh('REARWING_s_0', carbon)
    X, Y, W = -1.93, 1.165, 1.82
    wing_span(w, foil(.30, .11, .055), (X, Y), math.radians(-6), W)
    out.append(w.text())
    flap = Mesh('REARFLAP_s_0', ID + '.png')
    prof = foil(.13, .10, .05)
    wing_span(flap, prof, (X - .285, Y + .062), math.radians(-24), W)
    # The flap has the colour of the car : a plain area of the paint, on the roof
    flap.t = [tuple((i, (.44 + uv[0] * .01, .31 + uv[1] * .01)) for i, uv in t) for t in flap.t]
    out.append(flap.text())
    ends = Mesh('WINGENDS_s_0', carbon)
    for side in (-1, 1):
        ends.plate([(X + .05, Y - .10), (X + .06, Y + .03), (X - .02, Y + .065), (X - .30, Y + .125), (X - .425, Y + .135),
                    (X - .43, Y - .10), (X - .36, Y - .165), (X - .10, Y - .165)], side * W / 2, .010)
        front = [(-1.60, .845), (-1.635, .96), (-1.70, 1.07), (-1.78, 1.18), (-1.87, 1.255), (-1.97, 1.275),
                 (-2.06, 1.24), (-2.10, 1.175)]
        back = [(-2.045, 1.155), (-2.02, 1.195), (-1.965, 1.218), (-1.90, 1.20), (-1.84, 1.135), (-1.79, 1.04),
                (-1.76, .95), (-1.79, .82)]
        ends.plate(front + back, side * .37, .014)
    out.append(ends.text())
    # Small carbon fins on the front bumper and blades behind the front wheels
    fins = Mesh('FINS_s_0', carbon)
    for side in (-1, 1):
        for x0, y0, l in ((2.02, .215, .26), (1.99, .315, .22)):
            a, b = (x0, y0, side * .80), (x0 - l, y0 + .085, side * .925)
            c, d = (x0 - l, y0 + .085, side * .99), (x0 - .10, y0 + .02, side * .93)
            up = lambda p: (p[0], p[1] + .008, p[2])
            uv = [(p[0] * 2, p[2] * 2) for p in (a, b, c, d)]
            for q in ((a, b, c, d), tuple(up(p) for p in (d, c, b, a))) if side < 0 else ((d, c, b, a), tuple(up(p) for p in (a, b, c, d))):
                fins.quad(*q, *uv)
            fins.quad(a, d, up(d), up(a), *uv)
            fins.quad(d, c, up(c), up(d), *uv)
    out.append(fins.text())
    # The whole cabin, and the panel of its instruments
    roof = np.concatenate([o for o in map(triangles, out) if o is not None])
    out += cockpit.make(OUT + 'habitacle.png', 'habitacle.png', roof)
    dash = Mesh('DASH_s_0', 'cadran.png')
    c = cockpit.CLUSTER
    uv = lambda z, y: ((z - cockpit.DZ) / (2 * c['half']) + .5, (y - c['y0']) / (c['y1'] - c['y0']))
    shape = cockpit.cluster_shape()
    for (z, a, b), (z2, a2, b2) in zip(shape, shape[1:]):
        dash.quad(*[(cockpit.cluster_x(y), y, q) for q, y in ((z, a), (z2, a2), (z2, b2), (z, b))], *[uv(*q) for q in ((z, a), (z2, a2), (z2, b2), (z, b))])
    out.append(dash.text(1))
    # The strip at the top of the windscreen : black, it was seen in the colour of the car from inside
    cockpit.lining(OUT + 'garniture.png')
    for o in out:
        if o[1].startswith('name "SUNSHADE'):
            o[:] = [l.replace(ID + '.png', 'carbone.png') for l in o]
        if o[1].startswith(('name "INTRUBBER', 'name "INTUPPER')):
            cloth(o)

    # Cloth and leather do not shine, carbon and metal a little
    dull = 'MATERIAL "tissu" rgb 1 1 1 amb 0.6 0.6 0.6 emis 0.16 0.16 0.16 spec 0 0 0 shi 0 trans 0 '
    satin = 'MATERIAL "satin" rgb 1 1 1 amb 0.6 0.6 0.6 emis 0.14 0.14 0.14 spec 0.22 0.22 0.22 shi 40 trans 0 '
    head = ['AC3Db', lines[1], dull, satin, 'OBJECT world', 'kids %d' % len(out)]
    text = '\n'.join(head + ['\n'.join(o) for o in out]) + '\n'
    open(OUT + ID + '.acc', 'w', encoding='latin1', newline='\n').write(text)

    # Animated parts, taken from the Cavallo
    parts = [f for f in os.listdir(CAV) if re.fullmatch(r'(driver([LR]\d)?|steer[hl]r|speedometer)\.acc', f)]
    # A shorter needle for the speedometer
    t = open(CAV + 'speedometer.acc', encoding='latin1').read().replace('\r', '').split('\n')
    n = 0
    for i, l in enumerate(t):
        if l.startswith('numvert'):
            n = int(l.split()[1])
        elif n:
            p = l.split()
            t[i] = ' '.join(['%.6f' % (float(x) * q) for x, q in zip(p[:3], (.8, .80, .80))] + p[3:])
            n -= 1
    open(OUT + 'aiguille-vitesse.acc', 'w', encoding='latin1', newline='\n').write('\n'.join(t))
    for f in parts:
        t = open(CAV + f, encoding='latin1', newline='').read()
        open(OUT + f, 'w', encoding='latin1', newline='').write(t.replace('sc-cavallo-360', ID))


# ---------------------------------------------------------------- Images

T = 2048
px = lambda x: (.1757 * x + .4875) * T          # column of a point of the body, x in metres of the RSR
top = lambda z: (1 - .3204 + .2 * z) * T        # row, for what is seen from above (z > 0 : right side)
right = lambda y: (1 - .0033 - .1985 * y) * T   # row, for the right side
left = lambda y: T * .357 + (right(0) - right(y))  # and for the left side, upside down


def paint(rgb, stripe, white=False):
    a = np.asarray(Image.open(SRC + 'ls2-boxer-96rsr.png').convert('RGBA')).astype(float)
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    blue = np.clip((b - r) / np.maximum(b, 1) * 2 - .6, 0, 1) * (b >= g)
    # Not the seats, the driver, the gauge and the lights of the atlas
    keep = np.zeros(blue.shape, bool)
    keep[:int(.346 * T), :int(.49 * T)] = True
    keep[int(.115 * T):int(.225 * T), int(.59 * T):] = True
    blue[keep] = 0
    light = (b / 116.0)
    light = np.clip(light, 0, 1.25)
    col = np.array(rgb, float)
    new = np.clip(col * np.where(light > 1, 1 + (light - 1) * .35, light ** .85)[..., None], 0, 255)
    out = a.copy()
    out[..., :3] = a[..., :3] * (1 - blue[..., None]) + new * blue[..., None]
    # The old gauge of the RSR, hidden behind the new instruments
    box = (slice(int(.13 * T), int(.223 * T)), slice(int(.597 * T), int(.782 * T)))
    out[box][..., :3] = 20
    img = Image.fromarray(out.astype('uint8'), 'RGBA')
    draw_details(img, stripe)
    return img


def soft(img, shapes, color, blur=0, alpha=255):
    """Draw polygons four times larger than needed, for clean edges."""
    xs = [p[0] for s in shapes for p in s]
    ys = [p[1] for s in shapes for p in s]
    m = 12
    x0, y0, x1, y1 = int(min(xs)) - m, int(min(ys)) - m, int(max(xs)) + m, int(max(ys)) + m
    mask = Image.new('L', ((x1 - x0) * 4, (y1 - y0) * 4))
    d = ImageDraw.Draw(mask)
    for s in shapes:
        d.polygon([((x - x0) * 4, (y - y0) * 4) for x, y in s], fill=alpha)
    mask = mask.resize((x1 - x0, y1 - y0), Image.LANCZOS)
    if blur:
        mask = mask.filter(ImageFilter.GaussianBlur(blur))
    img.paste(Image.new('RGBA', mask.size, (*color, 255)), (x0, y0), mask)


def draw_details(img, stripe):
    P = lambda pts: [(px(x), top(z)) for x, z in pts]
    dark, edge = (14, 15, 17), (40, 42, 46)
    for s in (-1, 1):
        # Two large air outlets on the bonnet
        vent = [(1.24, .10), (1.70, .13), (1.66, .37), (1.55, .43), (1.30, .40), (1.22, .30)]
        grow = [(x + (.02 if x > 1.45 else -.02), z + (.02 if z > .25 else -.02)) for x, z in vent]
        soft(img, [P([(x, s * z) for x, z in grow])], edge, 1)
        soft(img, [P([(x, s * z) for x, z in vent])], dark)
        for k in range(4):
            x = 1.31 + k * .095
            soft(img, [P([(x, s * .13), (x + .025, s * .13), (x + .025, s * .385), (x, s * .385)])], edge)
        # Louvres above the front wheels
        for k in range(5):
            x = 1.02 + k * .075
            soft(img, [P([(x, s * .70), (x + .04, s * .69), (x + .04, s * .81), (x, s * .82)])], dark)
    # Lower part of the sides : stripe and name
    f = ImageFont.truetype(FONT, 4 * 46)
    t = Image.new('L', (1800, 260))
    ImageDraw.Draw(t).text((10, 10), 'BOXER  RS', font=f, fill=255)
    t = t.crop(t.getbbox())
    t = t.resize((t.width // 4, t.height // 4), Image.LANCZOS)
    ink = Image.new('RGBA', t.size, (*stripe, 255))
    y = int(right(.275))
    x = int(px(-.02)) - t.width // 2
    img.paste(ink, (x, y - t.height // 2), t)
    y2 = int(left(.275))
    img.paste(ink, (x, y2 - t.height // 2), t.transpose(Image.ROTATE_180))
    # Line under the name
    for yy, d in ((y, 1), (y2, -1)):
        yy += d * 24
        soft(img, [[(px(-.78), yy - 3), (px(.80), yy - 3), (px(.80), yy + 3), (px(-.78), yy + 3)]], stripe)


def carbon():
    n = 256
    y, x = np.mgrid[0:n, 0:n]
    c = ((x // 8 + y // 8) % 4 < 2)
    v = 26 + 14 * c + 6 * np.sin((x + y) / 8 * math.pi)
    a = np.dstack([v, v, v * 1.06, np.full_like(v, 255.0)])
    Image.fromarray(np.clip(a, 0, 255).astype('uint8'), 'RGBA').save(OUT + 'carbone.png', optimize=True)


def dashboard():
    """Three dials : name, rev counter, speedometer. The game turns the needles of the last two."""
    c, k = cockpit.CLUSTER, 2
    W = 1024 * k
    m = W / (2 * c['half'])                                    # pixels for a metre
    H = int(m * math.hypot(c['x1'] - c['x0'], c['y1'] - c['y0']))
    img = Image.new('RGB', (W, H), (9, 9, 11))
    d = ImageDraw.Draw(img)
    f = lambda s, font=FONT2: ImageFont.truetype(font, int(s * k))
    green, white = (150, 215, 40), (236, 236, 236)
    mid = W / 2, H / 2

    def dial(x, r, last, step, small, red, size, label):
        cx, cy, r = mid[0] + x * m, mid[1], r * m
        for q in range(40):                                    # a soft light in the middle
            t = q / 40
            d.ellipse((cx - r * (1 - t), cy - r * (1 - t), cx + r * (1 - t), cy + r * (1 - t)), fill=tuple(int(14 + 13 * t + e) for e in (0, 0, 2)))
        n = last // small
        for i in range(n + 1):
            v = i * small
            a = math.radians(225 - 270 * v / last)
            big = v % step == 0
            col = (228, 38, 28) if red and v >= red else white
            r0, r1 = (.83 if big else .89) * r, .965 * r
            d.line([(cx + r0 * math.cos(a), cy - r0 * math.sin(a)), (cx + r1 * math.cos(a), cy - r1 * math.sin(a))], fill=col, width=(6 if big else 2) * k)
            if big:
                d.text((cx + .70 * r * math.cos(a), cy - .70 * r * math.sin(a)), str(label(v)), font=f(size), anchor='mm', fill=col)
        return cx, cy, r

    cx, cy, r = dial(0, .0640, 10000, 1000, 200, 9000, 25, lambda v: v // 1000)
    if True:                                                   # red zone
        d.arc((cx - r * .985, cy - r * .985, cx + r * .985, cy + r * .985), 225 - 180 + 180 - 180 - 27 + 0, 45, fill=(228, 38, 28), width=5 * k)
    d.text((cx, cy + .33 * r), 'RS', font=f(34, FONT), anchor='mm', fill=green)
    d.text((cx, cy + .56 * r), 'tr/min x1000', font=f(10), anchor='mm', fill=(165, 165, 170))
    cx, cy, r = dial(.121, .0462, 350, 50, 10, 0, 16, lambda v: v)
    d.text((cx, cy + .52 * r), 'km/h', font=f(13), anchor='mm', fill=(165, 165, 170))
    cx, cy, r = mid[0] - .121 * m, mid[1], .0462 * m
    d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=(16, 16, 19))
    d.text((cx, cy - .34 * r), 'BOXER', font=f(24, FONT), anchor='mm', fill=white)
    d.text((cx, cy + .06 * r), 'RS', font=f(46, FONT), anchor='mm', fill=green)
    d.text((cx, cy + .50 * r), 'FLAT-6  4.0', font=f(13), anchor='mm', fill=(165, 165, 170))
    img.resize((W // k, H // k), Image.LANCZOS).save(OUT + 'cadran.png', optimize=True)


def wheels(name, tint):
    a = np.asarray(Image.open(SRC + 'wheel3d.png').convert('RGBA')).astype(float)
    n = 256
    yy, xx = np.mgrid[0:n, 0:n]
    rad = np.hypot(xx - 127.5, yy - 127.5) / 128
    for qy in (0, 1):
        for qx in (0, 1):
            q = a[qy * n:(qy + 1) * n, qx * n:(qx + 1) * n]
            # Tyres without writing : each radius takes the median of its circle
            for i in range(int(.74 * 128), 128):
                m = (rad >= i / 128) & (rad < (i + 1) / 128)
                if np.median(q[m][:, 3]) > 200 and np.median(q[m][:, :3]) < 90:
                    q[m, :3] = np.median(q[m][:, :3], axis=0)
            m = (rad < .80) & (q[..., :3].mean(-1) > 50)
            q[m, :3] = np.clip(q[m, :3] * np.array(tint) / 255, 0, 255)
    Image.fromarray(a.astype('uint8'), 'RGBA').save(OUT + name, optimize=True)


def interior():
    """Steering wheel of the Cavallo, with a plain RS badge."""
    img = Image.open(CAV + 'sc-cavallo-360-int.png').convert('RGBA')
    s = img.width / 900
    d = ImageDraw.Draw(img)
    c = (725 * s, 737 * s)
    d.ellipse((c[0] - 34 * s, c[1] - 34 * s, c[0] + 34 * s, c[1] + 34 * s), fill=(20, 20, 22, 255), outline=(150, 152, 158, 255), width=max(1, int(2 * s)))
    d.text(c, 'RS', font=ImageFont.truetype(FONT, int(30 * s)), anchor='mm', fill=(150, 215, 40, 255))
    img.save(OUT + ID + '-int.png', optimize=True)
    Image.open(CAV + 'driver-sc-cavallo-360.png').save(OUT + 'driver-%s.png' % ID, optimize=True)
    for f in ('speedometer.png', 'shadow.png'):
        open(OUT + f, 'wb').write(open(CAV + f, 'rb').read())
    for f in ('rpm', 'speed'):
        open(OUT + '%s-%s.png' % (ID, f), 'wb').write(open(CAV + 'sc-cavallo-360-%s.png' % f, 'rb').read())


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    model()
    carbon()
    dashboard()
    interior()
    black = (16, 17, 19)
    paint((98, 170, 30), black).save(OUT + ID + '.png', optimize=True)
    paint((226, 88, 14), black).save(OUT + ID + '-orange.png', optimize=True)
    paint((222, 224, 226), (190, 24, 24)).save(OUT + ID + '-blanc.png', optimize=True)
    wheels('wheel3d.png', (92, 94, 100))
    wheels('wheel3d-orange.png', (70, 72, 76))
    wheels('wheel3d-blanc.png', (226, 60, 48))
