#!/usr/bin/env python3
"""Dessine l'image d'apercu du launcher (<voiture>-preview.jpg) d'apres le modele 3D, pour chaque peinture.
Usage, depuis la racine du depot : python3 contenu/outils/apercu.py <voiture> [peinture ...]
Demande numpy et Pillow. Marche pour une voiture de contenu/cars/models/ avec les roues d'origine du jeu."""
import math
import re
import sys

import numpy as np
from PIL import Image, ImageFilter

car, skins = sys.argv[1], [''] + sys.argv[2:]
DIR = 'contenu/cars/models/%s/' % car
W, H, AA = 800, 500, 2


def load(path):
    """Objects of an .acc file : name, texture, triangles (n, 3, 8) with position, normal and texture."""
    out, name, tex, v = [], '', '', []
    lines = open(path, encoding='latin1').read().replace('\r', '').split('\n')
    i = 0
    while i < len(lines):
        l = lines[i]
        if l.startswith('OBJECT'):
            name = tex = ''
        elif l.startswith('name'):
            name = l[6:-1]
        elif l.startswith('texture') and not tex:
            tex = l.split('"')[1]
        elif l.startswith('numvert'):
            n = int(l.split()[1])
            v = [[float(x) for x in s.split()[:6]] for s in lines[i + 1:i + 1 + n]]
            i += n
            tri = []
        elif l.startswith('SURF'):
            strip = int(l.split()[1], 0) & 15 == 4
            n = int(lines[i + 2].split()[1])
            r = [s.split() for s in lines[i + 3:i + 3 + n]]
            r = [v[int(s[0])] + [float(s[1]), float(s[2])] for s in r]
            i += 2 + n
            for k in range(n - 2):
                a, b, c = (r[k], r[k + 1], r[k + 2]) if strip else (r[0], r[k + 1], r[k + 2])
                if a[:3] != b[:3] and b[:3] != c[:3] and a[:3] != c[:3]:
                    tri.append([a, b, c])
        elif l.startswith('kids 0') and tex:
            out.append((name, tex, np.array(tri)))
        i += 1
    return out


def xml(section, name):
    text = open(DIR + car + '.xml', encoding='utf-8').read()
    s = text[text.index('<section name="%s">' % section):]
    return float(re.search(r'name="%s"[^>]* val="([^"]*)"' % name, s)[1])


def scene(skin):
    parts = [(n, t, a) for n, t, a in load(DIR + car + '.acc')]
    for w in ('Front Right', 'Front Left', 'Rear Right', 'Rear Left'):
        width, rim = xml(w + ' Wheel', 'tire width') / 1000, xml(w + ' Wheel', 'rim diameter') * .0254
        dia = rim + 2 * width * xml(w + ' Wheel', 'tire height-width ratio')
        x, z = xml(w.split()[0] + ' Axle', 'xpos'), -xml(w + ' Wheel', 'ypos')
        for n, t, a in load('speed-dreams-data/data/data/objects/wheel0.acc'):
            a = a.copy()
            if 'Right' in w:
                a[..., [0, 2, 3, 5]] *= -1
            a[..., 0:3] = a[..., 0:3] * [dia, dia, width] + [x, dia / 2 - GROUND, z]
            parts.append(('WHEEL', t, a))
    return parts


GROUND = xml('Front Right Wheel', 'ride height') / 1000 - .01
eye, target = np.array([4.9, 1.45, 4.2]), np.array([.0, .47, .0])
fwd = target - eye
fwd /= np.linalg.norm(fwd)
side = np.cross(fwd, [0, 1, 0])
side /= np.linalg.norm(side)
up = np.cross(side, fwd)
w, h = W * AA, H * AA
focal = w * 1.27
key = np.array([.35, .85, .45]) / np.linalg.norm([.35, .85, .45])


def background():
    y, x = np.mgrid[0:h, 0:w]
    ray = fwd + side * ((x - w / 2) / focal)[..., None] + up * ((h / 2 - y) / focal)[..., None]
    with np.errstate(divide='ignore'):
        t = np.where(ray[..., 1] < -1e-3, -(eye[1] + GROUND) / ray[..., 1], 1e3)
    gx, gz = eye[0] + ray[..., 0] * t, eye[2] + ray[..., 2] * t
    floor = 95 * np.exp(-(gx ** 2 + gz ** 2) / 40) + 26
    q = np.maximum(np.abs(gx) / 2.35, 0) ** 4 + (np.abs(gz) / 1.05) ** 4
    floor *= 1 - .88 * np.exp(-np.maximum(q - .35, 0) * 1.1)
    c = np.where(t < 60, floor, 26 + 12 * (1 - y / h))
    return np.dstack([c, c * 1.02, c * 1.06])


def render(skin):
    img, depth, cache = background(), np.full((h, w), 1e9), {}
    parts = scene(skin)
    for glass in (False, True):
        for name, tex, a in parts:
            if name.startswith('WI') != glass or not len(a):
                continue
            if tex not in cache:
                stem, ext = tex.rsplit('.', 1)
                for p in ([DIR + '%s-%s.%s' % (stem, skin, ext)] if skin else []) + [DIR + tex, 'speed-dreams-data/data/data/textures/' + tex]:
                    try:
                        cache[tex] = np.asarray(Image.open(p).convert('RGBA')).astype(float)
                        break
                    except FileNotFoundError:
                        pass
            draw(img, depth, cache[tex], a, glass, name == 'WHEEL', tex)
    out = Image.fromarray(np.clip(img, 0, 255).astype('uint8')).resize((W, H), Image.LANCZOS)
    out.filter(ImageFilter.UnsharpMask(1, 60, 2)).save(DIR + car + ('-' + skin if skin else '') + '-preview.jpg', quality=92)


def draw(img, depth, tex, tris, glass, wheel, name):
    p = tris[..., :3] - eye
    z = p @ fwd
    sx, sy = w / 2 + focal * (p @ side) / z, h / 2 - focal * (p @ up) / z
    for i in range(len(tris)):
        X, Y, Z = sx[i], sy[i], z[i]
        if Z.min() < .1:
            continue
        x0, x1 = max(int(X.min()), 0), min(int(X.max()) + 2, w)
        y0, y1 = max(int(Y.min()), 0), min(int(Y.max()) + 2, h)
        d = (Y[1] - Y[2]) * (X[0] - X[2]) + (X[2] - X[1]) * (Y[0] - Y[2])
        if x0 >= x1 or y0 >= y1 or abs(d) < 1e-6:
            continue
        gy, gx = np.mgrid[y0:y1, x0:x1] + .5
        a = ((Y[1] - Y[2]) * (gx - X[2]) + (X[2] - X[1]) * (gy - Y[2])) / d
        b = ((Y[2] - Y[0]) * (gx - X[2]) + (X[0] - X[2]) * (gy - Y[2])) / d
        c = 1 - a - b
        m = (a >= -1e-4) & (b >= -1e-4) & (c >= -1e-4)
        if not m.any():
            continue
        q = np.stack([a[m] / Z[0], b[m] / Z[1], c[m] / Z[2]], -1)
        zz = 1 / q.sum(-1)
        f = (q * zz[:, None]) @ tris[i]
        iy, ix = np.nonzero(m)
        iy, ix = iy + y0, ix + x0
        ok = zz < depth[iy, ix]
        f, iy, ix, zz = f[ok], iy[ok], ix[ok], zz[ok]
        th, tw = tex.shape[:2]
        t = tex[((1 - f[:, 7]) * th).astype(int) % th, (f[:, 6] * tw).astype(int) % tw]
        n = f[:, 3:6]
        n = n / np.maximum(np.linalg.norm(n, axis=1), 1e-6)[:, None]
        view = eye - f[:, :3]
        view /= np.linalg.norm(view, axis=1)[:, None]
        n = np.where((n * view).sum(1)[:, None] < 0, -n, n)
        r = 2 * (n * view).sum(1)[:, None] * n - view
        light = .38 + .22 * n[:, 1] + .62 * np.clip(n @ key, 0, 1)
        fres = .05 + .5 * (1 - np.clip((n * view).sum(1), 0, 1)) ** 4
        # A long lamp above the car, seen in the paint
        lamp = np.exp(-((r[:, 1] - .80) / .13) ** 2) * 200 + np.clip(r[:, 1], 0, 1) * 70 + 15
        spec = lamp * fres + 200 * np.clip(r @ key, 0, 1) ** 60 * (0 if wheel else .5)
        if wheel:
            spec *= .4
        alpha = t[:, 3] / 255
        if glass:
            alpha = np.clip(alpha, .25, .75)
            col = t[:, :3] * .5 * light[:, None] + spec[:, None] * 1.6
        else:
            see = alpha > .4
            col, iy, ix, zz, alpha = (t[:, :3] * light[:, None] + spec[:, None])[see], iy[see], ix[see], zz[see], np.ones(see.sum())
            depth[iy, ix] = zz
        img[iy, ix] = img[iy, ix] * (1 - alpha[:, None]) + col * alpha[:, None]


for s in skins:
    render(s)
