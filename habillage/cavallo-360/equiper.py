#!/usr/bin/env python3
"""Equipe la Cavallo 360 : retroviseurs, pare-brise pour les gouttes, balais d'essuie-glace qui bougent.

Lit le modele d'origine (speed-dreams-data, jamais modifie) et ecrit le resultat dans habillage/data.
Axes des .acc : x vers l'avant, y vers le haut, z vers la droite. Metres.

Sources : balais de 600 mm (conducteur) et 530 mm (passager), comme les Bosch d'origine de la Ferrari 360
(aldousvoice.com, cararac.com). Estimations : place des axes, angles balayes, retroviseur interieur.
"""
import math, os, struct, zlib
import numpy as np

ICI = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(os.path.dirname(ICI))
SRC = R + '/speed-dreams-data/data/cars/models/sc-cavallo-360/sc-cavallo-360.acc'
DST = R + '/habillage/data/cars/models/sc-cavallo-360/'
NOIR = (0.56, 0.28)      # un coin noir de sc-cavallo-360-int.png
unit = lambda v: np.asarray(v, float) / np.linalg.norm(v)


def lire(nom):
    """texte du fichier, et pour chaque objet : sommets et bandes de triangles"""
    L = open(nom, encoding='latin1').read().split('\n'); objets = {}; i = 0; c = None
    while i < len(L):
        t = L[i].split()
        if t and t[0] == 'name': c = objets[t[1].strip('"')] = dict(bandes=[], lignes=[], ligne=i)
        elif t and t[0] == 'numvert':
            n = int(t[1]); c['v'] = np.array([[float(x) for x in l.split()] for l in L[i + 1:i + 1 + n]]); i += n
        elif t and t[0] == 'refs':
            n = int(t[1]); c['lignes'].append((i - 2, i + 1 + n)); c['bandes'].append([int(l.split()[0]) for l in L[i + 1:i + 1 + n]]); i += n
        i += 1
    return L, objets


def triangles(bande):
    for k in range(len(bande) - 2):
        a, b, c = bande[k:k + 3]
        if len({a, b, c}) == 3: yield (a, b, c) if k % 2 == 0 else (b, a, c)


class Maille:
    def __init__(s): s.v = []; s.n = []; s.t = []; s.f = []
    def point(s, p, n, t): s.v.append(p); s.n.append(n); s.t.append(t); return len(s.v) - 1
    def quad(s, P, t=None, n=None):
        n = unit(np.cross(np.subtract(P[1], P[0]), np.subtract(P[2], P[0]))) if n is None else n
        i = [s.point(p, n, t[k] if t else NOIR) for k, p in enumerate(P)]; s.f += [(i[0], i[1], i[2]), (i[0], i[2], i[3])]
    def tube(s, axe, larg, haut, cotes):
        """section rectangulaire le long d'une ligne ; cotes : vecteur en travers et vecteur vers le haut, par point"""
        P = [[a + sx * l / 2 * u + sy * h / 2 * w for sx, sy in ((-1, -1), (1, -1), (1, 1), (-1, 1))] for a, l, h, (u, w) in zip(axe, larg, haut, cotes)]
        for a, b in zip(P, P[1:]):
            for k in range(4): s.quad([a[k], a[(k + 1) % 4], b[(k + 1) % 4], b[k]])
        s.quad(P[0][::-1]); s.quad(P[-1])
    def texte(s, nom, image, mat=1, genre='0x24'):
        o = ['OBJECT poly', f'name "{nom}"', f'texture "{image}" base', f'numvert {len(s.v)}']
        o += ['%.6f %.6f %.6f %.3f %.3f %.3f' % (*p, *n) for p, n in zip(s.v, s.n)] + [f'numsurf {len(s.f)}']
        for f in s.f: o += ['SURF ' + genre, f'mat {mat}', 'refs 3'] + ['%d %.5f %.5f' % (i, *s.t[i]) for i in f]
        return o + ['kids 0']


L, O = lire(SRC)

# ---- pare-brise : les triangles de la vitre, un cheveu plus haut, avec des coordonnees d'image de 0 a 1
VITRE = []; RETIRE = []
for nom in ('WI_s_7', 'WI003_s_0'):     # la vitre claire, et sa bande foncee en haut
    o = O[nom]
    for b, lg in zip(o['bandes'], o['lignes']):
        if o['v'][b, 0].min() < .2 or abs(o['v'][b, 2]).min() > .3: continue
        RETIRE.append((nom, lg))
        for t in triangles(b):
            p = o['v'][list(t), :3]; n = np.cross(p[1] - p[0], p[2] - p[0]); a = np.linalg.norm(n)
            if a < 1e-7 or p[:, 0].min() < .2 or abs(p[:, 2]).max() > .77 or p[:, 1].min() < .59: continue
            n = n / a * (1 if n[1] > 0 else -1)
            if n[1] > .5 and n[0] > .1: VITRE.append((p, n))
pts = np.concatenate([p for p, _ in VITRE]); haut = unit([-1, .47, 0])
z0, z1 = pts[:, 2].min(), pts[:, 2].max(); d = pts @ haut; d0, d1 = d.min(), d.max()
print('vitre : %d triangles, z %.2f a %.2f, %.2f m de haut' % (len(VITRE), z0, z1, d1 - d0))
vitre = Maille()
for p, n in VITRE:
    if np.cross(p[1] - p[0], p[2] - p[0]) @ n < 0: p = p[::-1]
    vitre.f.append([vitre.point(q + n * .002, n, ((q[2] - z0) / (z1 - z0), (q @ haut - d0) / (d1 - d0))) for q in p])


def glace(x, z):
    """hauteur de la vitre a cet endroit, prolongee par le plan voisin hors de la vitre"""
    best = None
    for p, n in VITRE:
        y = p[0][1] - (n[0] * (x - p[0][0]) + n[2] * (z - p[0][2])) / n[1]
        A = np.array([[*(p[1] - p[0])[[0, 2]]], [*(p[2] - p[0])[[0, 2]]]]).T
        if abs(np.linalg.det(A)) < 1e-9: continue
        u, v = np.linalg.solve(A, [x - p[0][0], z - p[0][2]]); hors = max(-u, -v, u + v - 1, 0)
        if best is None or hors < best[0]: best = (hors, y, n)
    return best


# ---- retroviseurs exterieurs : le miroir du modele, dessine par le moteur
def miroir(contour, centre, droite, hautm, dec):
    m = Maille(); n = unit(np.cross(droite, hautm)); n = -n if n[0] > 0 else n
    q = [((p - centre) @ droite, (p - centre) @ hautm) for p in contour]; l = max(abs(a) for a, _ in q); h = max(abs(b) for _, b in q)
    c = m.point(centre + n * dec, n, (.5, .5)); k = [m.point(p + n * dec, n, (.5 + a / l / 2, .5 + b / h / 2)) for p, (a, b) in zip(contour, q)]
    m.f = [(c, k[i], k[(i + 1) % len(k)]) for i in range(len(k))]; return m

nouveaux = []
r = O['RVENT5_s_5']
for b in r['bandes']:
    p = r['v'][sorted(set(b)), :3]; p = p[abs(p[:, 2]) > .8]
    if len(p) < 6 or p[:, 1].min() < .69: continue
    c = p.mean(0); dr = p[p[:, 2].argmax()] - p[p[:, 2].argmin()]; dr[1] = 0; dr = unit(dr); ho = unit([0, 1, 0])
    a = np.argsort([math.atan2((q - c) @ ho, (q - c) @ dr) for q in p]); nom = 'retro-gauche' if c[2] < 0 else 'retro-droit'
    nouveaux.append(miroir(p[a], c, dr, ho, .003).texte(nom, 'retro.png')); print(nom, c.round(3), len(p))

# ---- retroviseur interieur, tourne vers le pilote
C = np.array([.47, .858, 0.]); n = unit([-.92, .0, -.38]); ho = unit(np.array([0, 1, 0]) - n * n[1]); dr = unit(np.cross(n, ho)); dr = dr if dr[2] > 0 else -dr
ang = np.linspace(0, 2 * math.pi, 28, endpoint=False); pw = lambda t: math.copysign(abs(t) ** .5, t)
forme = lambda l, h, e: [C + dr * pw(math.cos(a)) * l / 2 + ho * pw(math.sin(a)) * h / 2 - n * e for a in ang]
coque = Maille(); A = forme(.262, .070, -.001); B = forme(.262, .070, .012); D = forme(.215, .050, .034); M = forme(.250, .058, 0)
for P, Q in ((A, B), (B, D)):
    for i in range(28):
        j = (i + 1) % 28; rad = unit((P[i] + P[j]) / 2 - C + n * .01); coque.quad([P[i], P[j], Q[j], Q[i]], n=rad)
for i in range(28): coque.quad([M[i], M[(i + 1) % 28], A[(i + 1) % 28], A[i]], n=n)
coque.v += [C - n * .034]; coque.n += [-n]; coque.t += [NOIR]; c = len(coque.v) - 1
for i in range(28): k = [coque.point(D[i], -n, NOIR), coque.point(D[(i + 1) % 28], -n, NOIR)]; coque.f.append((c, *k))
# le pied, colle en haut du pare-brise
bas = C - n * .03 + ho * .005; h_ = glace(.56, 0); tete = np.array([.56, h_[1] - .004, 0]); u = np.array([0, 0, 1.]); w = unit(np.cross(tete - bas, u))
coque.tube([bas, (bas + tete) / 2, tete], [.022, .018, .034], [.016, .012, .010], [(u, w)] * 3)
nouveaux.append(coque.texte('RETRO_s_0', 'sc-cavallo-360-int.png', 0)); nouveaux.append(miroir(M, C, dr, ho, .0005).texte('retro-centre', 'retro.png'))

# ---- balais : un bras et une lame, au repos en bas de la vitre, tournes vers la droite
xml = []
for k, (z, rep, lame, bras, angle) in enumerate(((-.36, 7, .600, .335, -98), (.10, 4, .530, .300, -92))):
    bord = max(p[:, 0].max() for p, _ in VITRE if p[:, 2].min() <= z <= p[:, 2].max())
    x = bord + .005; axe = unit(np.mean([glace(x - .3 * s, z + .15 * t)[2] for s in (.2, .6, 1) for t in (-.5, .5, 1.5)], 0)); piv = np.array([x, glace(x, z)[1], z]) + axe * .006
    d_ = unit(np.array([0, 0, 1.]) - axe * axe[2]); h2 = unit(np.cross(d_, axe)); h2 = h2 if h2[0] < 0 else -h2
    dirr = d_ * math.cos(math.radians(rep)) + h2 * math.sin(math.radians(rep)); trav = unit(np.cross(axe, dirr))
    S = np.linspace(bras - lame / 2, bras + lame / 2, 13)
    def jeu(a, s):
        e = d_ * math.cos(a) + h2 * math.sin(a); q = piv + e * s; g = glace(q[0], q[2]); return (q[1] - g[1]) * g[2][1], g[0]
    A_ = np.radians(rep + np.linspace(0, -angle, 15)); J = np.array([[jeu(a, s) for s in S] for a in A_])
    # une lame rigide : relevee juste assez pour ne jamais traverser la vitre
    creux = np.where(J[:, :, 1] < .05, J[:, :, 0], 9).min(0); H = .005 - np.minimum(creux, .03); H = np.convolve(np.pad(H, 1, 'edge'), [.25, .5, .25], 'valid')
    print('balai %d : axe %s, pivot %s, ecart a la vitre %.0f a %.0f mm' % (k + 1, axe.round(3), piv.round(3), 1e3 * (J[:, :, 0] + H)[J[:, :, 1] < .01].min(), 1e3 * (J[:, :, 0] + H)[J[:, :, 1] < .01].max()))
    m = Maille(); lig = [dirr * s + axe * (h + .006) for s, h in zip(S, H)]; n_ = len(S)
    m.tube(lig, [.005] * n_, [.012] * n_, [(trav, axe)] * n_)
    m.tube([p + axe * .011 for p in lig[1:-1]], np.interp(range(n_ - 2), [0, 5, 10], [.006, .013, .006]), [.008] * (n_ - 2), [(trav, axe)] * (n_ - 2))
    hm = H[6] + .026
    m.tube([dirr * -.02 + axe * .004, dirr * .03 + axe * .012, dirr * (bras * .6) + axe * (hm + .006), dirr * (bras + .01) + axe * hm], [.026, .024, .015, .011], [.018, .018, .010, .008], [(trav, axe)] * 4)
    nom = ('balai-g.acc', 'balai-d.acc')[k]
    open(DST + nom, 'w', encoding='latin1').write('\n'.join(['AC3Db', 'MATERIAL "" rgb 0.40 0.40 0.40 amb 0.80 0.80 0.80 emis 0.20 0.20 0.20 spec 0.05 0.05 0.05 shi 50 trans 0 ', 'OBJECT world', 'kids 1'] + m.texte('BALAI_s_0', 'sc-cavallo-360-int.png', 0)) + '\n')
    # dans la voiture : x vers l'avant, y vers la gauche, z vers le haut
    num = lambda a, v: f'\t\t\t\t<attnum name="{a}" val="{v:.5g}"/>'
    xml += [f'\t\t\t<section name="{k + 1}">', f'\t\t\t\t<attstr name="model" val="{nom}"/>', num('xpos', piv[0]), num('ypos', -piv[2]), num('zpos', piv[1]), num('xaxis', axe[0]), num('yaxis', -axe[2]), num('zaxis', axe[1]), num('angle', angle), '\t\t\t</section>']
print('\n'.join(['\t\t<section name="Wipers">'] + xml + ['\t\t</section>']))

# ---- le modele : les objets en plus, et l'ancien balai fixe, que le moteur cache quand les autres sont la
L[O['THING1_s_1']['ligne']] = 'name "essuie-glace"'
enleves = 0
for nom, (a, b) in sorted(RETIRE, key=lambda r: -r[1][0]):     # remplacee par "pare-brise", sinon elle serait dessinee deux fois
    if len(O[nom]['bandes']) == 1:
        a = O[nom]['ligne'] - 1; b = next(i for i in range(b, len(L)) if L[i].startswith('kids')) + 1; enleves += 1
    else:
        k = next(i for i in range(O[nom]['ligne'], a) if L[i].startswith('numsurf')); L[k] = 'numsurf %d' % (int(L[k].split()[1]) - 1)
    del L[a:b]
print('surfaces remplacees :', [n for n, _ in RETIRE])
k = next(i for i, l in enumerate(L) if l.startswith('kids')); L[k] = 'kids %d' % (int(L[k].split()[1]) + len(nouveaux) + 1 - enleves)
while not L[-1].strip(): L.pop()
for o in nouveaux: L += o
L += vitre.texte('pare-brise', 'pare-brise.png', 1, '0x14')     # vue de dehors seulement : de l'interieur, le verre est clair
open(DST + 'sc-cavallo-360.acc', 'w', encoding='latin1').write('\n'.join(L) + '\n')
# legerement teinte, et la bande foncee en haut ; l'image commence par le haut
H_ = 64; ligne = lambda v: bytes((14, 26, 24, int(26 + 110 * min(1, max(0, (v - .86) / .10))))) * 8
bloc = lambda t, d: struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
donnees = b''.join(b'\0' + ligne(1 - (j + .5) / H_) for j in range(H_))
def image(nom, donnees, h): open(DST + nom, 'wb').write(b'\x89PNG\r\n\x1a\n' + bloc(b'IHDR', struct.pack('>IIBBBBB', 8, h, 8, 6, 0, 0, 0)) + bloc(b'IDAT', zlib.compress(donnees)) + bloc(b'IEND', b''))
image('pare-brise.png', donnees, H_)
image('retro.png', (b'\0' + bytes((96, 104, 112, 255)) * 8) * 8, 8)     # un miroir au repos : voitures des autres, vues de loin
