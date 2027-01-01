#!/usr/bin/env python3
"""Equipe Jarama : feux de depart, feu de sortie des stands, panneaux des commissaires, eclairage des stands.

Lit le circuit d'origine (speed-dreams-data, jamais modifie) et ecrit le resultat dans habillage/data. Formats : travaux/accords-circuit.md.
Estimations : nombre et place des panneaux, puissance des lampes. Les mats sont ceux du modele ; seuls ceux de la ligne droite des stands
sont allumes, faute de source sur un eclairage du reste de la piste. Limite de 60 km/h aux stands : le fichier d'origine disait 60 m/s.
"""
import math, os, re
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

ICI = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(os.path.dirname(ICI))
SRC = R + '/speed-dreams-data/data/tracks/circuit/jarama/'; DST = R + '/habillage/data/tracks/circuit/jarama/'
L = open(SRC + 'jarama.acc', encoding='latin1').read().split('\n'); O = []; i = 0
while i < len(L):
    t = L[i].split()
    if t and t[0] == 'name': nom = t[1].strip('"')
    elif t and t[0] == 'texture': tex = t[1]
    elif t and t[0] == 'numvert':
        n = int(t[1]); O.append((nom, tex, np.array([[float(x) for x in l.split()[:3]] for l in L[i + 1:i + 1 + n]]))); i += n
    i += 1

# ---- l'axe de la piste, d'apres ses bords ; x et z au sol, y vers le haut
G = []; D = []
for k, v in sorted((int(re.sub(r'\D.*', '', n[4:])), v) for n, _, v in O if n.startswith('TKMN')): G += list(v[0::2]); D += list(v[1::2])
G = np.array(G); D = np.array(D); C = (G + D) / 2; g = [0] + [i for i in range(1, len(C)) if np.hypot(*(C[i] - C[i - 1])[[0, 2]]) > .2]
G, D, C = G[g], D[g], C[g]; S = np.r_[0, np.cumsum(np.hypot(*np.diff(C, axis=0)[:, [0, 2]].T))]; LT = S[-1] + np.hypot(*(C[0] - C[-1])[[0, 2]])
def axe(s): s %= LT; return np.array([np.interp(s, S, C[:, k]) for k in range(3)])
def reperes(s):
    a, b = axe(s - 2), axe(s + 2); t = (b - a) * [1, 0, 1]; t /= np.linalg.norm(t); return t, np.array([-t[2], 0, t[0]])   # devant, a droite
RAILS = np.concatenate([v for n, x, v in O if n.startswith('B') and 'bar' in x or 'tirewall' in x])
def rail(s, cote):
    """la barriere a cet endroit : distance a l'axe et hauteur de son dessus"""
    t, d = reperes(s); q = RAILS - axe(s); a = q @ t; b = q @ d * cote; ok = (abs(a) < 7) & (b > 6) & (b < 60)
    return (b[ok].min(), RAILS[ok][b[ok] < b[ok].min() + .6][:, 1].max()) if ok.any() else None

objets = []; lampes = []; H = np.array([0, 1., 0])
def boite(nom, c, r, l, h, p, av):
    """c : milieu de la face avant ; r : vers la droite de celui qui regarde ; av : vers le fond"""
    V = [c + r * sx * l / 2 + H * sy * h / 2 + av * z for z in (0, p) for sx, sy in ((-1, -1), (1, -1), (1, 1), (-1, 1))]; v = []; f = []
    for q, n in (((0, 1, 2, 3), -av), ((5, 4, 7, 6), av), ((4, 0, 3, 7), -r), ((1, 5, 6, 2), r), ((3, 2, 6, 7), H), ((4, 5, 1, 0), -H)):
        k = len(v); v += [(V[j], n) for j in q]; f += [(k, k + 1, k + 2), (k, k + 2, k + 3)]
    o = ['OBJECT poly', f'name "{nom}"', 'texture "ja-noir.png"', f'numvert {len(v)}'] + ['%f %f %f %f %f %f' % (*a, *b) for a, b in v] + [f'numsurf {len(f)}']
    for t in f: o += ['SURF 0x34', 'mat 0', 'refs 3'] + ['%d %.1f %.1f' % (j, j % 2, j // 2 % 2) for j in t]
    objets.append(o + ['kids 0'])
def lampe(role, rang, c, r, l, h, on, off):
    lampes.append((role, rang, c - r * l / 2 + H * h / 2, c + r * l / 2 - H * h / 2, on, off))

# ---- ligne de depart et places de grille, peintes sur le bitume aux places ou le jeu pose les voitures (section Starting Grid)
v = []; f = []
def bande(s0, s1, d0, d1):     # d : depuis l'axe, vers la droite
    k = len(v)
    for s, d in ((s0, d0), (s1, d0), (s1, d1), (s0, d1)):
        g, r = [np.array([np.interp(s % LT, S, B[:, k_]) for k_ in range(3)]) for B in (G, D)]; v.append((g + (r - g) * (.5 + d / 12) + H * .012, H, d / 2, s / 2))
    f.extend([(k, k + 1, k + 2), (k, k + 2, k + 3)])
bande(.05, .35, -5.85, 5.85)
for i in range(20):
    s = -(10 + i // 2 * 15 + i % 2 * 7) + 2.45; d = 2 if i % 2 == 0 else -2
    bande(s, s + .15, d - 1.25, d + 1.25); bande(s - .9, s, d - 1.25, d - 1.13); bande(s - .9, s, d + 1.13, d + 1.25)
objets.append(['OBJECT poly', 'name "GRILLE"', 'texture "ja-ligne.png"', f'numvert {len(v)}'] + ['%f %f %f %f %f %f' % (*a, *b) for a, b, _, _ in v] + [f'numsurf {len(f)}']
    + [l for t in f for l in ['SURF 0x34', 'mat 0', 'refs 3'] + ['%d %.4f %.4f' % (j, v[j][2], v[j][3]) for j in t]] + ['kids 0'])

# ---- portique de depart : dix feux sous la poutre, au milieu de la piste. Deuxieme rangee (vert et jaune) supposee
pout = np.concatenate([v for n, _, v in O if re.match(r'S\dBG', n)]); x0 = pout[:, 0].min(); t, r = reperes(0); m = axe(0)
bas = pout[:, 1].max() - 2; c = np.array([x0 - .30, bas - .62, m[2]])
boite('FEUX_DEPART', c, r, 3.5, 1.24, .3, t)
for k in range(5):
    q = c - t * .03 + r * (k - 2) * .66
    lampe('st_red', 50 - 10 * k, q + H * .29, r, .5, .5, 'ja-feu-rouge.png', 'ja-feu-eteint.png')
    jaune = k in (0, 4); lampe('st_yellow' if jaune else 'st_green', k // 4, q - H * .29, r, .5, .5, 'ja-feu-jaune.png' if jaune else 'ja-feu-vert.png', 'ja-feu-eteint.png')
# ---- sortie des stands : a droite de la voie, avant qu'elle rejoigne la piste
s = 62; t, r = reperes(s); q = axe(s) + r * 21.2; sol = axe(s)[1]
boite('FEU_STANDS', q + H * 2.1, r, .5, 1.5, .2, t); boite('FEU_STANDS_PIED', q + H * .5 + t * .05, r, .1, 1.9, .1, t)
for role, dy, im in (('pit_red', .46, 'rouge'), ('pit_green', 0, 'vert'), ('pit_blue', -.46, 'bleu')): lampe(role, 0, q + H * (2.1 + dy) - t * .03, r, .4, .4, f'ja-feu-{im}.png', 'ja-feu-eteint.png')

# ---- panneaux lumineux : avant chaque virage, du cote exterieur, et dans les longues lignes droites
np_ = 0
for s, cote in ((120, -1), (240, -1), (545, -1), (745, 1), (935, -1), (1150, 1), (1390, -1), (1530, -1), (1690, 1), (1790, -1), (2080, -1), (2290, 1), (2490, 1), (2825, -1), (3105, -1), (3330, -1), (3560, -1)):
    b = rail(s, cote)
    if not b: print('pas de barriere', s); continue
    _, d = reperes(s); p = axe(s) + d * cote * (b[0] + .8); p[1] = b[1] + 1.15
    av = (p - axe(s - 75)) * [1, 0, 1]; av /= np.linalg.norm(av); r = np.array([-av[2], 0, av[0]]); np_ += 1
    boite(f'PANNEAU{np_}', p, r, 1.30, .98, .16, av); boite(f'PANNEAU{np_}_PIED', p - H * 1.7 + av * .05, r, .12, 2.6, .12, av)
    for im, role in (('jaune', 'yellow'), ('bleu', 'blue'), ('vert', 'green'), ('blanc', 'white'), ('rouge', 'red')): lampe('post_' + role, np_, p - av * .03, r, 1.2, .88, f'ja-panneau-{im}.png', 'ja-panneau-eteint.png')
print('panneaux', np_)

# ---- lampadaires du modele, le long des stands : deux tetes par mat
mats = []; groupes = {}
for n, x, v in O:
    if 'chm-metal' in x: groupes.setdefault(n.split('_')[0], []).append(v)
for v in groupes.values():
    a = np.concatenate(v); haut = a[:, 1].max()
    if not 10 < haut - a[:, 1].min() < 13: continue
    s = S[np.hypot(C[:, 0] - a[:, 0].mean(), C[:, 2] - a[:, 2].mean()).argmin()]
    if s > LT - 560 or s < 260:
        for w in v:
            if w[:, 1].min() > haut - .6: mats.append((w.mean(0), haut - a[:, 1].min()))
print('tetes de lampadaires', len(mats))

# ---- images
os.makedirs(DST, exist_ok=True); Image.new('RGB', (8, 8), (20, 21, 23)).save(DST + 'ja-noir.png')
has = np.random.default_rng(3); g_ = Image.fromarray(has.integers(190, 232, (64, 64), dtype=np.uint8)).filter(ImageFilter.GaussianBlur(1)); g_.convert('RGB').save(DST + 'ja-ligne.png')
COUL = dict(rouge=(255, 30, 20), vert=(40, 255, 90), jaune=(255, 190, 20), bleu=(50, 110, 255), blanc=(245, 245, 255), eteint=(38, 38, 40))
for n, k in COUL.items():
    if n != 'blanc':    # un feu rond, avec sa visiere
        im = Image.new('RGBA', (256, 256), (14, 14, 15, 255)); d = ImageDraw.Draw(im); d.ellipse((6, 6, 250, 250), fill=(14, 14, 15, 255)); d.ellipse((22, 22, 234, 234), fill=(*k, 255))
        if n != 'eteint': h = Image.new('RGBA', im.size, (0, 0, 0, 0)); ImageDraw.Draw(h).ellipse((66, 66, 190, 190), fill=(255, 255, 255, 130)); im = Image.alpha_composite(im, h.filter(ImageFilter.GaussianBlur(22)))
        im.resize((64, 64), Image.LANCZOS).save(DST + f'ja-feu-{n}.png')
    im = Image.new('RGBA', (384, 288), (*(int(c * (.5 if n != 'eteint' else .4)) for c in k), 255)); d = ImageDraw.Draw(im)
    for y in range(18):
        for x in range(24): d.ellipse((x * 16 + 1, y * 16 + 1, x * 16 + 14, y * 16 + 14), fill=(*k, 255))
    im.resize((192, 144), Image.LANCZOS).save(DST + f'ja-panneau-{n}.png')

# ---- modele et fichier du circuit
while not L[-1].strip(): L.pop()
k = next(i for i, l in enumerate(L) if l.startswith('kids')); L[k] = 'kids %d' % (int(L[k].split()[1]) + len(objets))
open(DST + 'jarama.acc', 'w', encoding='latin1').write('\n'.join(L + [l for o in objets for l in o]) + '\n')
s = open(SRC + 'jarama.xml', encoding='latin1', newline='').read(); nl = '\r\n' if '\r\n' in s else '\n'
num = lambda n, v: f'<attnum name="{n}" val="{v:.3f}"/>'; st = lambda n, v: f'<attstr name="{n}" val="{v}"/>'
pt = lambda n, p: f'<section name="{n}">' + num('x', p[0]) + num('y', -p[2]) + num('z', p[1]) + '</section>'
T = ['  <section name="Track Lights">'] + [f'    <section name="{i + 1}">' + st('role', a[0]) + f'<attnum name="index" val="{a[1]}"/>' + st('texture on', a[4]) + st('texture off', a[5])
     + ''.join(f'<attnum name="{c}" val="1"/>' for c in ('red', 'green', 'blue')) + pt('topleft', a[2]) + pt('bottomright', a[3]) + '</section>' for i, a in enumerate(lampes)] + ['  </section>']
T += ['  <section name="Track Lamps">'] + [f'    <section name="{i + 1}">' + num('x', p[0]) + num('y', -p[2]) + num('z', p[1]) + num('height', h) + num('intensity', 5000) + num('range', 50)
     + num('red', 1) + num('green', .90) + num('blue', .74) + '</section>' for i, (p, h) in enumerate(mats)] + ['  </section>']
a = '  <section name="Track Lights" />'; assert s.count(a) == 1; s = s.replace(a, nl.join(T))
a = '<attnum name="speed limit" unit="m" val="60.0" />'; assert s.count(a) == 1; s = s.replace(a, '<attnum name="speed limit" unit="km/h" val="60.0" />')
open(DST + 'jarama.xml', 'w', encoding='latin1', newline='').write(s)
