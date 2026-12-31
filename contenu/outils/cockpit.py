"""Habitacle de la Boxer RS : formes, matieres, et ombres douces calculees puis peintes dans la texture.
Appele par boxer.py. Axes du modele : x vers l'avant, y vers le haut, z vers la droite, en metres."""
import hashlib
import math
import os
import tempfile

import numpy as np
from PIL import Image, ImageDraw, ImageFont

FONT = '/usr/share/fonts/truetype/dejavu/DejaVuSans-BoldOblique.ttf'
FONT2 = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
DZ = -.2924          # middle of the driver
ATLAS = 2048
rng = np.random.default_rng(7)

# ---------------------------------------------------------------- Shapes


class Patch:
    """A grid of points with its material. `toward` : a point on the side from which it is seen."""

    def __init__(self, P, mat, toward=(0, .95, 0), density=430, decal=None, both=False):
        P = np.asarray(P, float)
        c = P.reshape(-1, 3).mean(0)
        n = np.cross(P[1:, :-1] - P[:-1, :-1], P[:-1, 1:] - P[:-1, :-1]).reshape(-1, 3)
        q = (P[:-1, :-1] + P[1:, 1:]).reshape(-1, 3) / 2
        if ((np.asarray(toward) - q) * n).sum() < 0:
            P = P[:, ::-1]
        self.P, self.mat, self.density, self.decal, self.both = P, mat, density, decal, both
        du = np.linalg.norm(np.diff(P, axis=0), axis=2).mean(1)
        dv = np.linalg.norm(np.diff(P, axis=1), axis=2).mean(0)
        self.u = np.r_[0, np.cumsum(du)]
        self.v = np.r_[0, np.cumsum(dv)]
        self.w = max(6, int(self.u[-1] * density))
        self.h = max(6, int(self.v[-1] * density))

    def outward(self):
        """Turn a closed shape to be seen from outside."""
        P = self.P
        c = P.reshape(-1, 3).mean(0)
        n = np.cross(P[1:, :-1] - P[:-1, :-1], P[:-1, 1:] - P[:-1, :-1])
        q = (P[:-1, :-1] + P[1:, 1:]) / 2
        # Compared with the middle of its own ring, so that bent tubes come out right
        m = q.mean(0, keepdims=True) if self.ring == 0 else q.mean(1, keepdims=True)
        if ((q - m) * n).sum() < 0:
            self.P = P[:, ::-1]
            self.v = self.v[-1] - self.v[::-1]
        return self


def smooth(points, n):
    """Curve through points, with n steps between each (Catmull-Rom)."""
    p = np.asarray(points, float)
    p = np.vstack([2 * p[0] - p[1], p, 2 * p[-1] - p[-2]])
    out = []
    for i in range(1, len(p) - 2):
        for t in np.arange(n) / n:
            a, b, c, d = p[i - 1:i + 3]
            out.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return np.array(out + [p[-2]])


def tube(path, r, mat, sides=10, density=300, caps=False):
    p = np.asarray(path, float)
    t = np.gradient(p, axis=0)
    t /= np.linalg.norm(t, axis=1)[:, None]
    ref = np.array([0, 0, 1.0]) if abs(t[:, 2]).max() < .9 else np.array([1.0, 0, 0])
    if abs(t @ ref).max() > .95:
        ref = np.array([.3, 1.0, .2])
    a = np.cross(t, ref)
    a /= np.linalg.norm(a, axis=1)[:, None]
    b = np.cross(t, a)
    th = np.linspace(0, 2 * math.pi, sides + 1)
    rr = np.broadcast_to(np.asarray(r, float), (len(p),))
    P = p[:, None] + rr[:, None, None] * (a[:, None] * np.cos(th)[None, :, None] + b[:, None] * np.sin(th)[None, :, None])
    if caps:
        P = np.concatenate([np.repeat(p[:1], sides + 1, 0)[None], P, np.repeat(p[-1:], sides + 1, 0)[None]])
    q = Patch(P, mat, density=density)
    q.ring = 1
    return q.outward()


def rbox(center, size, r, mat, tilt=0, density=430, steps=3, yaw=0):
    """Box with round edges ; tilt turns it around z, yaw around y (degrees)."""
    h = np.asarray(size, float) / 2
    r = min(r, *(h * .98))
    q = np.linspace(0, math.pi / 2, steps + 1)
    lat = np.r_[-q[::-1], q]
    lon = np.concatenate([q + k * math.pi / 2 for k in range(4)] + [[2 * math.pi]])
    sgn = lambda k: np.array([1, -1, -1, 1])[k], lambda k: np.array([1, 1, -1, -1])[k]
    P = np.zeros((len(lat), len(lon), 3))
    for i, a in enumerate(lat):
        sy = -1 if i <= steps else 1
        for j, o in enumerate(lon):
            k = min(j // (steps + 1), 3) if j < 4 * (steps + 1) else 0
            P[i, j] = (sgn[0](k) * (h[0] - r) + r * math.cos(a) * math.cos(o), sy * (h[1] - r) + r * math.sin(a),
                       sgn[1](k) * (h[2] - r) + r * math.cos(a) * math.sin(o))
    # The top and the bottom are closed on the middle line of the box
    top, low = P[-1].copy(), P[0].copy()
    P = np.concatenate([np.stack([low * [0, 1, .0]] + [low]), P[1:-1], np.stack([top] + [top * [0, 1, .0]])])
    t, y = math.radians(tilt), math.radians(yaw)
    Rz = np.array([[math.cos(t), -math.sin(t), 0], [math.sin(t), math.cos(t), 0], [0, 0, 1]])
    Ry = np.array([[math.cos(y), 0, math.sin(y)], [0, 1, 0], [-math.sin(y), 0, math.cos(y)]])
    P = P @ Rz.T @ Ry.T + np.asarray(center)
    q = Patch(P, mat, density=density)
    q.ring = 1
    return q.outward()


def quad(a, b, c, d, mat, n=(4, 4), **k):
    a, b, c, d = (np.asarray(p, float) for p in (a, b, c, d))
    s, t = np.linspace(0, 1, n[0] + 1)[:, None, None], np.linspace(0, 1, n[1] + 1)[None, :, None]
    return Patch((a * (1 - s) + b * s) * (1 - t) + (d * (1 - s) + c * s) * t, mat, **k)


def disc(center, normal, r, mat, sides=28, r0=0, **k):
    n = np.asarray(normal, float) / np.linalg.norm(normal)
    a = np.cross(n, [0, 0, 1.0]) if abs(n[2]) < .9 else np.cross(n, [1.0, 0, 0])
    a /= np.linalg.norm(a)
    b = np.cross(n, a)
    th = np.linspace(0, 2 * math.pi, sides + 1)
    ring = np.cos(th)[:, None] * a + np.sin(th)[:, None] * b
    P = np.stack([np.asarray(center) + ring * q for q in (r0, r)], 1)
    return Patch(P, mat, toward=np.asarray(center) + n, **k)


def torus(center, normal, R, r, mat, sides=32, density=600):
    n = np.asarray(normal, float) / np.linalg.norm(normal)
    a = np.cross(n, [0, 0, 1.0])
    a /= np.linalg.norm(a)
    b = np.cross(n, a)
    th = np.linspace(0, 2 * math.pi, sides + 1)
    ph = np.linspace(0, 2 * math.pi, 9)
    ring = np.cos(th)[:, None] * a + np.sin(th)[:, None] * b
    P = np.asarray(center) + ring[:, None] * (R + r * np.cos(ph))[None, :, None] + n * (r * np.sin(ph))[None, :, None]
    q = Patch(P, mat, density=density)
    q.ring = 1
    return q.outward()

# ---------------------------------------------------------------- The cabin


def base_x(z):
    """Foot of the windscreen."""
    return np.interp(abs(z), [0, .23, .39, .5, .64, .72, .77], [.925, .895, .855, .825, .735, .655, .60])


CLUSTER = dict(y0=.640, y1=.815, x0=.4395, x1=.4625, half=.190)


def cluster_x(y):
    return CLUSTER['x0'] + (y - CLUSTER['y0']) * (CLUSTER['x1'] - CLUSTER['x0']) / (CLUSTER['y1'] - CLUSTER['y0'])


def cluster_shape(n=36):
    """Outline of the panel under its hood : pairs of points (z, low y, high y)."""
    out = []
    for t in np.linspace(-1, 1, n + 1):
        z = t * (CLUSTER['half'] + .010)
        q = min(1, abs(z) / .204)
        out.append((DZ + z, CLUSTER['y0'], min(.8175, .655 + .164 * (1 - q ** (2 / .55)) ** (.55 / 2))))
    return out


def build():
    o = []
    add = o.append
    green, grey = (140, 200, 40), (190, 190, 195)

    # Dashboard : top, face and lower part, lofted from door to door
    zs = np.linspace(-.755, .755, 45)
    top = [(.925, .785), (.80, .800), (.66, .808), (.56, .806), (.505, .800), (.466, .794)]
    # Sharp edges : the game gives the shine of the paint to the whole car, and round ones catch the sun
    face = [(.466, .794), (.472, .768), (.482, .742), (.484, .700), (.482, .652), (.470, .636), (.472, .622)]
    low = [(.472, .622), (.500, .590), (.535, .535), (.60, .465), (.68, .405), (.76, .365)]

    def loft(prof, n, mat, **k):
        c = smooth(prof, n)
        P = np.zeros((len(zs), len(c), 3))
        for i, z in enumerate(zs):
            x = np.where(c[:, 0] > .5, .5 + (c[:, 0] - .5) * (base_x(z) - .5) / .425, c[:, 0])
            P[i] = np.c_[x, c[:, 1], np.full(len(c), z)]
        return Patch(P, mat, toward=(0, .95, 0), **k)
    add(loft(top, 3, 'alcantara', density=520))
    add(loft(face, 2, 'cuir', density=560))
    add(loft(low, 2, 'plastique'))
    # Seam of the top
    for y, x in ((.780, .4672),):
        add(tube(np.c_[np.full(45, x), np.full(45, y), zs], .0012, 'fil', 4, 500))

    # Carbon trim, with the name on the passenger side
    P = np.zeros((25, 7, 3))
    for i, z in enumerate(np.linspace(.165, .735, 25)):
        yy = np.linspace(.668, .728, 7)
        P[i] = np.c_[.476 - .007 * np.sin(np.linspace(0, math.pi, 7)), yy, np.full(7, z)]
    add(Patch(P, 'carbone', density=900, decal=('BOXER RS', .74, green)))
    add(Patch(np.array(P) * [1, 1, 1] * np.array([1, 1, -1]) * [1, 1, .38] + [0, 0, -.452], 'carbone', density=700))

    # Air vents
    def vent(z, y, w, h, x=.470):
        add(rbox((x + .008, y, z), (.022, h + .014, w + .014), .006, 'metal_noir', density=600))
        add(quad((x - .0035, y - h / 2, z - w / 2), (x - .0035, y - h / 2, z + w / 2), (x - .0035, y + h / 2, z + w / 2), (x - .0035, y + h / 2, z - w / 2), 'noir', n=(1, 1)))
        for k in range(4):
            add(rbox((x - .005, y - h / 2 + h * (k + .5) / 4, z), (.012, .0028, w), .0012, 'plastique', tilt=-18, steps=1, density=500))
        add(rbox((x - .010, y, z), (.010, h * .5, .009), .002, 'metal', steps=1))
    vent(-.075, .604, .115, .036, .462)
    vent(.075, .604, .115, .036, .462)
    vent(-.655, .600, .11, .036, .466)
    vent(.655, .600, .11, .036, .466)

    # Central screen (switched off : the game cannot draw on it yet)
    add(rbox((.470, .706, 0), (.020, .118, .272), .008, 'metal_noir', tilt=-7, density=700))
    s = lambda y: .4580 + (y - .706) * .12
    add(quad((s(.654), .654, -.128), (s(.654), .654, .128), (s(.758), .758, .128), (s(.758), .758, -.128), 'ecran', density=1500, n=(6, 3),
             decal=('BOXER  RS', .22, (92, 98, 106))))

    # Instruments : a panel with its own picture (see dials), rings, and a hood above
    c = CLUSTER
    n = (-(c['y1'] - c['y0']), (c['x1'] - c['x0']), 0)
    for dz, R in ((0, .0665), (.121, .0485), (-.121, .0485)):
        y = .7275
        add(torus((cluster_x(y) - .003, y, DZ + dz), n, R, .0034, 'metal'))
    th = np.linspace(-.10, math.pi + .10, 27)
    arch = lambda a, b: np.c_[.655 + b * np.sign(np.sin(th)) * abs(np.sin(th)) ** .55, DZ + a * np.sign(np.cos(th)) * abs(np.cos(th)) ** .55]
    out, inn = arch(.217, .176), arch(.204, .164)
    mk = lambda ring, x: np.c_[np.full(len(ring), x), ring]
    add(Patch(np.stack([mk(out, .385), mk(out * [1, 1] + [.002, 0], .42), mk(out, .50), mk(out - [.018, 0], .60)]), 'alcantara', toward=(.45, 1.6, DZ), density=600))
    add(Patch(np.stack([mk(inn, .385), mk(inn, .42), mk(inn, .475)]), 'noir_mat', toward=(.43, .70, DZ), density=500))
    add(Patch(np.stack([mk(out, .385), mk(inn, .385)]), 'cuir', toward=(-1, .75, DZ), density=700))
    add(quad((.44, .636, DZ - .20), (.44, .636, DZ + .20), (.395, .632, DZ + .20), (.395, .632, DZ - .20), 'noir_mat', toward=(.42, 1, DZ)))

    # Steering column and its stalks
    add(tube([(.60, .585, DZ), (.53, .608, DZ), (.44, .632, DZ), (.405, .641, DZ)], [.046, .046, .040, .036], 'plastique', 16, 420, caps=True))
    add(tube([(.41, .640, DZ), (.375, .649, DZ)], .017, 'metal', 14, caps=True))
    for side in (-1, 1):
        add(tube([(.43, .640, DZ + side * .03), (.425, .648, DZ + side * .09), (.415, .655, DZ + side * .145)], [.006, .006, .0085], 'noir_mat', 8, caps=True))

    # Console : from the dashboard down to the tunnel
    prof = smooth([(.485, .585), (.452, .545), (.385, .475), (.28, .425), (.10, .400), (-.12, .392), (-.35, .400), (-.50, .425)], 4)
    hw = .112
    P = np.zeros((len(prof), 9, 3))
    for i, (x, y) in enumerate(prof):
        z = np.linspace(-hw, hw, 9)
        P[i] = np.c_[np.full(9, x), y - .010 * (abs(z) / hw) ** 6, z]
    add(Patch(P, 'carbone', density=640))
    for side in (-1, 1):
        S = np.zeros((len(prof), 4, 3))
        for i, (x, y) in enumerate(prof):
            yy = np.linspace(y - .010, .162, 4)
            S[i] = np.c_[np.full(4, x), yy, side * (hw + .035 * (1 - (yy - .162) / (y - .172)))]
        add(Patch(S, 'cuir', toward=(0, .5, side * .6)))
        add(tube(np.c_[prof[:, 0], prof[:, 1] - .008, np.full(len(prof), side * hw)], .004, 'metal_noir', 6))
    # Switches with red guards, turning knobs, gear selector
    on = lambda x: float(np.interp(-x, -prof[:, 0], prof[:, 1]))
    add(rbox((.375, on(.375) + .004, 0), (.075, .014, .19), .006, 'metal_noir', tilt=40, density=700))
    for k, z in enumerate((-.072, -.036, 0, .036, .072)):
        x = .373
        add(tube([(x, on(x) + .008, z), (x - .014, on(x) + .032, z)], [.0035, .0046], 'metal', 8, caps=True))
        if k in (0, 4):
            for q in (-1, 1):
                add(rbox((x - .006, on(x) + .021, z + q * .010), (.034, .022, .002), .001, 'rouge', tilt=40, steps=1))
    for z, col in ((-.055, 'metal_noir'), (.055, 'metal_noir')):
        add(tube([(.255, on(.255) - .002, z), (.250, on(.255) + .026, z)], [.021, .0185], col, 18, 600, caps=True))
        add(tube([(.2501, on(.255) + .0262, z), (.2495, on(.255) + .029, z)], .012, 'rouge' if z > 0 else 'metal', 14, caps=True))
    add(rbox((.15, on(.15) + .004, 0), (.10, .012, .085), .005, 'metal_noir', density=600))
    add(tube([(.15, on(.15), 0), (.135, on(.15) + .055, 0)], [.011, .009], 'metal', 10))
    add(rbox((.130, on(.15) + .078, 0), (.040, .058, .040), .017, 'alcantara', tilt=14, density=700, steps=4))
    add(rbox((-.17, on(-.17) + .012, 0), (.24, .05, .17), .02, 'alcantara', density=500))

    # Floor, foot boards, bulkhead
    for side in (-1, 1):
        z0, z1 = side * .14, side * .70
        add(quad((-.58, .163, z0), (.60, .163, z0), (.60, .163, z1), (-.58, .163, z1), 'moquette', n=(12, 6)))
        add(quad((.60, .163, z0), (.80, .42, z0), (.80, .42, z1), (.60, .163, z1), 'alu', n=(6, 6), density=380))
        add(quad((-.58, .163, z0), (-.62, .62, z0), (-.62, .62, z1), (-.58, .163, z1), 'moquette', n=(6, 6)))
    add(quad((-.62, .62, -.72), (-1.42, .84, -.62), (-1.42, .84, .62), (-.62, .62, .72), 'moquette', n=(10, 12), density=300))
    # Pedals and foot rest
    for z, w, h in ((DZ + .085, .055, .15), (DZ - .035, .085, .085)):
        add(rbox((.625, .315 if h > .1 else .335, z), (.012, h, w), .005, 'alu', tilt=-32, density=700))
        add(tube([(.635, .33, z), (.70, .44, z)], .008, 'metal_noir', 6))
    add(rbox((.655, .30, DZ - .16), (.014, .17, .075), .005, 'alu', tilt=-38, density=700))

    # Doors
    for side in (-1, 1):
        X = np.linspace(-.58, .655, 26)
        prof2 = smooth([(.655, .163), (.690, .26), (.722, .38), (.708, .47), (.722, .56), (.742, .66), (.748, .735), (.762, .770)], 2)
        D = np.zeros((len(X), len(prof2), 3))
        for i, x in enumerate(X):
            D[i] = np.c_[np.full(len(prof2), x), prof2[:, 1], side * (prof2[:, 0] - .02 * max(0, (x - .45) / .2) ** 2)]
        k = 9                                       # below and above the arm rest
        add(Patch(D[:, :k + 1], 'plastique', toward=(0, .5, 0)))
        add(Patch(D[:, k:], 'alcantara', toward=(0, .8, 0), density=520))
        P = np.stack([np.c_[np.full(5, x), np.linspace(.610, .672, 5), side * (np.interp(np.linspace(.610, .672, 5), prof2[:, 1], prof2[:, 0]) - .006)] for x in np.linspace(-.36, .44, 20)])
        add(Patch(P, 'carbone', toward=(0, .65, 0), density=640))
        add(rbox((.02, .520, side * .690), (.50, .045, .062), .020, 'cuir', density=560, steps=4))
        add(tube(smooth([(.30, .565, side * .705), (.27, .590, side * .672), (.18, .598, side * .664), (.09, .590, side * .672), (.06, .565, side * .705)], 5), .0095, 'rouge', 8, 500))
        add(rbox((.36, .585, side * .712), (.095, .024, .014), .006, 'metal', tilt=8, steps=2))
        add(disc((.38, .335, side * .697), (0, 0, -side), .080, 'grille', density=700, toward=None) if False else
            Patch(disc((.38, .335, side * .697), (0, .10, -side), .080, 'grille', r0=.002).P, 'grille', toward=(.38, .4, 0), density=700))
        add(torus((.38, .335, side * .697), (0, .10, -side), .082, .005, 'metal_noir'))

    # Roll cage behind the seats
    r = .0205
    hoop = smooth([(-.52, .165, -.60), (-.53, .60, -.645), (-.54, .86, -.62), (-.545, 1.035, -.535), (-.55, 1.095, -.40), (-.55, 1.103, 0),
                   (-.55, 1.095, .40), (-.545, 1.035, .535), (-.54, .86, .62), (-.53, .60, .645), (-.52, .165, .60)], 4)
    add(tube(hoop, r, 'arceau', 12))
    add(tube([(-.535, .665, -.635), (-.535, .665, .635)], r * .9, 'arceau', 10))
    add(tube([(-.548, 1.075, -.47), (-.535, .665, 0), (-.525, .30, .42)], r * .9, 'arceau', 10))
    add(tube([(-.548, 1.075, .47), (-.535, .70, .03)], r * .9, 'arceau', 10))
    for side in (-1, 1):
        add(tube([(-.548, 1.06, side * .50), (-1.10, .775, side * .53)], r * .9, 'arceau', 10))

    # Bucket seats
    for zc in (DZ, -DZ):
        path = smooth([(.17, .325), (.02, .300), (-.16, .278), (-.275, .300), (-.335, .39), (-.375, .55), (-.415, .70), (-.450, .835), (-.480, .95), (-.492, 1.015)], 3)
        t = np.gradient(path, axis=0)
        t /= np.linalg.norm(t, axis=1)[:, None]
        nrm = np.c_[-t[:, 1], t[:, 0]] * -1
        s = np.linspace(0, 1, len(path))
        half = np.interp(s, [0, .25, .45, .62, .75, .86, 1], [.215, .222, .215, .235, .245, .150, .125])
        wing = np.interp(s, [0, .2, .42, .62, .76, .86, 1], [.055, .105, .120, .100, .105, .060, .045])
        u = np.linspace(-1, 1, 15)

        def shell(off):
            G = np.zeros((len(path), 15, 3))
            for i in range(len(path)):
                f = wing[i] * abs(u) ** 3.2 + off
                G[i] = np.c_[path[i, 0] + nrm[i, 0] * f, path[i, 1] + nrm[i, 1] * f, zc + u * half[i] * (1 + .02 * abs(u))]
            return G
        A, B = shell(.012), shell(-.014)
        add(Patch(A[:, 0:5], 'alcantara', toward=(.3, 1.2, zc), density=360))
        add(Patch(A[:, 4:11], 'tissu', toward=(.3, 1.2, zc), density=420))
        add(Patch(A[:, 10:15], 'alcantara', toward=(.3, 1.2, zc), density=360))
        add(Patch(B, 'carbone', toward=(-1.2, .1, zc), density=300))
        for e in (0, -1):
            add(tube((A[:, e] + B[:, e]) / 2, .0135, 'cuir', 6, 300))
        add(tube((A[-1] + B[-1]) / 2, .0135, 'cuir', 6, 300))
        add(tube((A[0] + B[0]) / 2, .0135, 'cuir', 6, 300))
        for q in (-1, 1):                          # harness
            i0, i1 = 14, 24
            H = np.stack([np.c_[path[i, 0] + nrm[i, 0] * .022 + np.zeros(3), path[i, 1] + nrm[i, 1] * .022 + np.zeros(3),
                                zc + q * (.045 + .035 * (i - i0) / (i1 - i0)) + np.array([-.024, 0, .024])] for i in range(i0, i1 + 1)])
            add(Patch(H, 'rouge', toward=(.4, 1.0, zc), density=420))
            add(tube([(-.445, .845, zc + q * .08), (-.533, .690, zc + q * .10)], .013, 'rouge', 4, 300))

    # Inner mirror, sun visors, header above the windscreen
    add(rbox((.205, 1.062, 0), (.026, .062, .235), .012, 'noir_mat', density=600, steps=4))
    add(quad((.1908, 1.036, -.108), (.1908, 1.036, .108), (.1908, 1.088, .108), (.1908, 1.088, -.108), 'glace', density=500, n=(2, 2)))
    add(tube([(.215, 1.085, 0), (.225, 1.150, 0)], .010, 'noir_mat', 8))
    for side in (-1, 1):
        add(rbox((.070, 1.122, side * .30), (.13, .014, .30), .006, 'cuir', tilt=-9, density=420))
    # Fire extinguisher at the feet of the passenger
    add(tube([(.42, .235, .22), (.42, .235, .235), (.42, .235, .52), (.42, .235, .545)], [.022, .045, .045, .020], 'rouge_laque', 18, 420, caps=True))
    for z in (.29, .46):
        add(torus((.42, .235, z), (.001, 0, 1), .047, .004, 'metal'))
    return o

# ---------------------------------------------------------------- Materials


def noise(n, k):
    """Noise that repeats, soft over k pixels."""
    a = rng.standard_normal((n, n))
    f = np.fft.fft2(a)
    y, x = np.meshgrid(np.fft.fftfreq(n), np.fft.fftfreq(n), indexing='ij')
    b = np.real(np.fft.ifft2(f * np.exp(-(x * x + y * y) * (k * math.pi) ** 2 * 2)))
    return b / b.std()


N = 512                                    # pixels of a tile
yy, xx = np.mgrid[0:N, 0:N]


def flat(rgb, grain=0, k=1.0, cloud=0):
    v = 1 + grain * noise(N, k) + cloud * noise(N, 24)
    return np.asarray(rgb, float) * v[..., None]


def twill(rgb, cell):
    a, b = xx // cell, yy // cell
    warp = (a + b) % 4 < 2
    across = np.where(warp, (yy % cell) / cell, (xx % cell) / cell)
    v = np.where(warp, 1.35, .72) * (.72 + .56 * np.sin(across * math.pi))
    return np.asarray(rgb, float) * v[..., None]


def lines(rgb, step, dark, axis):
    q = (xx if axis else yy) % step
    return np.asarray(rgb, float) * np.where(q < step * .3, dark, 1)[..., None]


def holes(rgb, step):
    q = np.hypot(xx % step - step / 2, (yy + (xx // step % 2) * step // 2) % step - step / 2)
    return np.asarray(rgb, float) * np.where(q < step * .30, .15, 1)[..., None]


def materials():
    # name : tile, metres that it covers
    return {
        'alcantara': (flat((47, 47, 51), .13, 1.2, .07), .30), 'cuir': (flat((36, 36, 39), .09, 2.2, .02), .30),
        'plastique': (flat((33, 33, 36), .06, 1.5), .30), 'noir': (flat((6, 6, 7)), .3), 'noir_mat': (flat((20, 20, 22), .05), .3),
        'carbone': (twill((44, 45, 49), 8), .26), 'metal': (flat((150, 152, 158), .03, 1), .3), 'metal_noir': (flat((40, 41, 45), .04), .3),
        'alu': (holes((140, 142, 148), 32), .32), 'moquette': (flat((30, 30, 33), .22, 1.0, .06), .25), 'tissu': (lines((70, 18, 18), 32, .55, 1), .20),
        'rouge': (flat((168, 22, 20), .06, 1.2), .2), 'rouge_laque': (flat((176, 20, 18), .01), .3), 'fil': (flat((120, 176, 40), .1), .2),
        'grille': (holes((44, 45, 48), 16), .13), 'arceau': (flat((62, 64, 70), .02), .3), 'ecran': (flat((9, 11, 14)), .3), 'glace': (flat((120, 135, 150)), .3)}

# ---------------------------------------------------------------- Soft shadows


def triangles(patches, step=2):
    out = []
    for p in patches:
        P = p.P
        i = np.unique(np.r_[np.arange(0, P.shape[0], step if P.shape[0] > 6 else 1), P.shape[0] - 1])
        j = np.unique(np.r_[np.arange(0, P.shape[1], step if P.shape[1] > 6 else 1), P.shape[1] - 1])
        Q = P[np.ix_(i, j)]
        a, b, c, d = Q[:-1, :-1], Q[1:, :-1], Q[1:, 1:], Q[:-1, 1:]
        out += [np.stack([a, b, c], 2).reshape(-1, 3, 3), np.stack([a, c, d], 2).reshape(-1, 3, 3)]
    t = np.concatenate(out)
    return t[np.linalg.norm(np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]), axis=1) > 1e-7]


def sky(points, normals, tris, rays=72):
    """Part of the sky light that reaches each point : 1 in the open."""
    k = np.arange(rays) + .5
    r, th = np.sqrt(k / rays), math.pi * (1 + 5 ** .5) * k
    hemi = np.c_[r * np.cos(th), r * np.sin(th), np.sqrt(1 - r * r)].astype('f4')
    v0, e1, e2 = (x.astype('f4') for x in (tris[:, 0], tris[:, 1] - tris[:, 0], tris[:, 2] - tris[:, 0]))
    out = np.zeros(len(points))
    for s in range(0, len(points), 24):
        p, n = points[s:s + 24].astype('f4'), normals[s:s + 24].astype('f4')
        a = np.cross(n, np.where(abs(n[:, :1]) < .9, [[1, 0, 0]], [[0, 1, 0]])).astype('f4')
        a /= np.linalg.norm(a, axis=1)[:, None]
        b = np.cross(n, a)
        D = (hemi[None, :, :1] * a[:, None] + hemi[None, :, 1:2] * b[:, None] + hemi[None, :, 2:] * n[:, None]).reshape(-1, 3)
        O = np.repeat(p + n * .004, rays, 0)
        # Moller-Trumbore, all the rays against all the triangles
        h = np.stack([D[:, 1:2] * e2[None, :, 2] - D[:, 2:3] * e2[None, :, 1], D[:, 2:3] * e2[None, :, 0] - D[:, 0:1] * e2[None, :, 2],
                      D[:, 0:1] * e2[None, :, 1] - D[:, 1:2] * e2[None, :, 0]], -1)
        det = (h * e1[None]).sum(-1)
        det = np.where(abs(det) < 1e-9, 1e9, det)
        T = O[:, None] - v0[None]
        u = (T * h).sum(-1) / det
        q = np.cross(T, e1[None])
        v = (q * D[:, None]).sum(-1) / det
        t = (q * e2[None]).sum(-1) / det
        hit = ((u >= 0) & (v >= 0) & (u + v <= 1) & (t > 1e-4)).any(1)
        light = np.where(hit, .10, np.clip(.55 + .45 * D[:, 1], .15, 1))
        out[s:s + 24] = light.reshape(-1, rays).mean(1)
    return out


def bake(patches, roof):
    """Some minutes ; kept in the temporary folder as long as no shape changes."""
    tris = np.concatenate([triangles(patches), roof])
    rays = int(os.environ.get('RAYONS', 64))
    key = os.path.join(tempfile.gettempdir(), 'cockpit-%s-%d.npz' % (hashlib.md5(tris.astype('f4').tobytes()).hexdigest(), rays))
    if os.path.exists(key):
        z = np.load(key)
        for i, p in enumerate(patches):
            p.light = z[str(i)]
        return
    for p in patches:
        nu, nv = min(max(3, int(p.u[-1] / .028) + 1), 40), min(max(3, int(p.v[-1] / .028) + 1), 26)
        P = p.P
        su, sv = np.linspace(0, p.u[-1], nu), np.linspace(0, p.v[-1], nv)
        fi, fj = np.interp(su, p.u, np.arange(len(p.u))), np.interp(sv, p.v, np.arange(len(p.v)))
        # A little inside of the edges, where neighbours touch
        fi, fj = np.clip(fi, .12, P.shape[0] - 1.12), np.clip(fj, .12, P.shape[1] - 1.12)
        i, j = fi.astype(int), fj.astype(int)
        a, b = (fi - i)[:, None, None], (fj - j)[None, :, None]
        g = lambda di, dj: P[np.ix_(i + di, j + dj)]
        Q = (g(0, 0) * (1 - a) + g(1, 0) * a) * (1 - b) + (g(0, 1) * (1 - a) + g(1, 1) * a) * b
        n = np.cross((g(1, 0) + g(1, 1) - g(0, 0) - g(0, 1)), (g(0, 1) + g(1, 1) - g(0, 0) - g(1, 0)))
        l = np.linalg.norm(n, axis=2)
        n = np.where(l[..., None] > 1e-12, n / np.maximum(l, 1e-12)[..., None], [0, 1, 0])
        p.light = sky(Q.reshape(-1, 3), n.reshape(-1, 3), tris, rays).reshape(nu, nv)
    np.savez(key, **{str(i): p.light for i, p in enumerate(patches)})

# ---------------------------------------------------------------- Texture and output


def pack(patches, size):
    """Shelves, from the tallest to the smallest. Returns False when it does not fit."""
    x = y = shelf = 0
    for p in sorted(patches, key=lambda p: -min(p.w, p.h)):
        p.turn = p.h > p.w
        w, h = (p.h, p.w) if p.turn else (p.w, p.h)
        w, h = w + 6, h + 6
        if x + w > size:
            x, y, shelf = 0, y + shelf, 0
        if y + h > size or w > size:
            return False
        p.at = x + 3, y + 3
        x += w
        shelf = max(shelf, h)
    return True


def make(path_texture, texture_name, roof):
    patches = build()
    bake(patches, roof)
    k = 1.0
    while True:
        for p in patches:
            p.w, p.h = max(5, int(p.u[-1] * p.density * k)), max(5, int(p.v[-1] * p.density * k))
        if pack(patches, ATLAS):
            break
        k *= .97
    mats = materials()
    img = np.zeros((ATLAS, ATLAS, 3))
    for p in patches:
        tile, size = mats[p.mat]
        u, v = (np.arange(p.w) + .5) / p.w * p.u[-1], (np.arange(p.h) + .5) / p.h * p.v[-1]
        # Averaged when the tile is finer than the texture
        step = p.u[-1] / p.w / size * N
        t = tile
        if step > 1.3:
            w = int(step + .5)
            t = sum(np.roll(tile, (i, j), (0, 1)) for i in range(w) for j in range(w)) / w ** 2
        c = t[np.ix_((v / size * N).astype(int) % N, (u / size * N).astype(int) % N)]
        L = np.asarray(Image.fromarray(p.light.T.astype('f4')).resize((p.w, p.h), Image.BICUBIC))
        c = np.clip(c * np.clip(.30 + 1.55 * L, .3, 1.5)[..., None], 0, 255)
        if p.mat == 'glace':
            g = np.linspace(0, 1, p.h)[:, None, None]
            c = np.broadcast_to(np.where(g < .55, [88, 92, 96], [150, 172, 196]) * (.8 + .3 * g), c.shape)
        # Drawn as seen from the front : u grows along the first axis of the grid
        q = c[::-1]
        if p.decal:
            s, h, col = p.decal
            pic = Image.fromarray(q.astype('uint8'))
            d = ImageDraw.Draw(pic)
            f = ImageFont.truetype(FONT, int(h * p.h))
            d.text((p.w * (.5 if p.mat == 'ecran' else .62), p.h * .5), s, font=f, anchor='mm', fill=col)
            q = np.asarray(pic).astype(float)
            # Letters must run from the left to the right of the car
            if p.P[-1, 0, 2] < p.P[0, 0, 2]:
                q = q[:, ::-1]
        x, y = p.at
        q = q.transpose(1, 0, 2) if p.turn else q
        h, w = q.shape[:2]
        img[y - 3:y + h + 3, x - 3:x + w + 3] = np.pad(q, ((3, 3), (3, 3), (0, 0)), 'edge')
    Image.fromarray(np.clip(img, 0, 255).astype('uint8')).save(path_texture, optimize=True)

    # One object for each family of surfaces : bright or not
    shiny = {'carbone', 'metal', 'metal_noir', 'rouge_laque', 'ecran', 'glace', 'alu', 'arceau'}
    out = []
    for name, group, mat in (('HABITACLE_s_0', [p for p in patches if p.mat not in shiny], 1), ('HABITACLE_s_1', [p for p in patches if p.mat in shiny], 2)):
        V, F = [], []
        for p in group:
            n0 = len(V)
            nu, nv = p.P.shape[:2]
            V += p.P.reshape(-1, 3).tolist()
            x, y = p.at

            def uv(i, j):
                a, b = p.u[i] / p.u[-1] * p.w, (1 - p.v[j] / p.v[-1]) * p.h
                a, b = (b, a) if p.turn else (a, b)
                return (x + a) / ATLAS, 1 - (y + b) / ATLAS
            for i in range(nu - 1):
                for j in range(nv - 1):
                    c = [(i, j), (i + 1, j), (i + 1, j + 1), (i, j + 1)]
                    for t in ((0, 1, 2), (0, 2, 3)):
                        pts = [p.P[c[q]] for q in t]
                        if np.linalg.norm(np.cross(pts[1] - pts[0], pts[2] - pts[0])) < 1e-9:
                            continue
                        F.append([(n0 + c[q][0] * nv + c[q][1], uv(*c[q])) for q in t])
        N3 = np.zeros((len(V), 3))
        VV = np.array(V)
        for t in F:
            a, b, c = (VV[q[0]] for q in t)
            for q in t:
                N3[q[0]] += np.cross(b - a, c - a)
        N3 /= np.maximum(np.linalg.norm(N3, axis=1), 1e-12)[:, None]
        L = ['OBJECT poly', 'name "%s"' % name] + ['texture "%s" %s' % (texture_name, t) for t in ('base', 'tiled', 'skids', 'shad')]
        L.append('numvert %d' % len(V))
        L += ['%.5f %.5f %.5f %.3f %.3f %.3f' % (*a, *b) for a, b in zip(V, N3)]
        L.append('numsurf %d' % len(F))
        for t in F:
            L += ['SURF 0x14', 'mat %d' % mat, 'refs 3'] + ['%d ' % i + '%.5f %.5f' % q for i, q in t]
        out.append(L + ['kids 0'])
        print(name, len(V), 'sommets', len(F), 'triangles')
    return out


def lining(path):
    """Cloth of the roof and of the pillars."""
    Image.fromarray(np.clip(flat((50, 50, 54), .12, 1.2, .06), 0, 255).astype('uint8')).resize((256, 256), Image.LANCZOS).save(path, optimize=True)
