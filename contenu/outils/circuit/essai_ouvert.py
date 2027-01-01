#!/usr/bin/env python3
"""Petite speciale ouverte, de A a B, pour verifier le jeu : le debut et la fin ne se touchent pas.
Usage : essai_ouvert.py DOSSIER   (ecrit essai-ouvert.xml ; ensuite, opensimracing-trackgen -c circuit -n essai-ouvert -a)

Le jeu relie toujours la fin au debut et n'arrete une voiture que sur les cotes. Le mur en travers de la route vient donc
d'une queue cachee : apres la route, le trace continue, tourne de 270 degres et repasse en travers, avec un mur en bordure.
Ce mur arrete les voitures de la route. La meme chose, a l'envers, ferme le depart."""
import math, os, re, sys

W = float(os.environ.get('LARGEUR', 5))  # largeur de la route
RQ = 20.                     # rayon de la queue
MUR = 1.2                    # hauteur des murs de bout
TOUT = 2500.                 # longueur totale
S0, S1 = 325., 1825.         # depart (13 %) et arrivee (longueur 60 %)


def lg(s): return s[1] if s[0] == 'str' else math.radians(s[1]) * s[2]
def total(L): return sum(map(lg, L))


# (type, longueur en m ou angle en degres, rayon, montee en m, mur eventuel)
TETE = [('str', 50, 0, 0, 'g'), ('rgt', 270, RQ, 0), ('str', 30, 0, 0)]
QUEUE = [('str', 30, 0, 0), ('lft', 270, RQ, 0), ('str', 50, 0, 0, 'd')]
if os.environ.get('SANS_MURS'):    # bouts tout droits, pour comparer
    TETE = [('str', 50, 0, 0)]; QUEUE = [('str', 50, 0, 0)]
SPEC = [('str', 160, 0, 2), ('rgt', 50, 60, 1), ('str', 180, 0, 8), ('lft', 95, 35, 2), ('str', 120, 0, -3),
        ('rgt', 140, 18, 0), ('str', 90, 0, 4), ('lft', 60, 90, 3), ('str', 140, 0, -9), ('rgt', 40, 120, -4),
        ('str', 110, 0, -3), ('lft', 75, 45, 0)]
SPEC.append(('str', S1 - S0 - total(SPEC), 0, 1))
ATTENTE = [('str', S0 - total(TETE), 0, 0)]
SORTIE = [('str', 60, 0, 0), ('rgt', 45, 50, 1)]
SORTIE.append(('str', TOUT - S1 - total(QUEUE) - total(SORTIE), 0, 1))


def ecrire(d):
    o = []; z = 0.; n = 0; s = 0.; x = y = a = 0.
    at = lambda i, k, v: o.append(' ' * i + f'<attstr name="{k}" val="{v}" />')
    nu = lambda i, k, v, u='m': o.append(' ' * i + f'<attnum name="{k}" unit="{u}" val="{v:.6f}" />')
    for nom, L in (('tete', TETE), ('attente', ATTENTE), ('spec', SPEC), ('sortie', SORTIE), ('queue', QUEUE)):
        for e in L:
            t, v, r, dz = e[:4]; m = e[4] if len(e) > 4 else ''; n += 1
            o.append(f'      <section name="{nom}{n:02d}">'); at(8, 'type', t)
            if t == 'str': nu(8, 'lg', v)
            else: nu(8, 'arc', v, 'deg'); nu(8, 'radius', r)
            nu(8, 'z start', z); nu(8, 'z end', z + dz)
            nu(8, 'profil start tangent', 0, '%'); nu(8, 'profil end tangent', 0, '%'); nu(8, 'profil steps length', 4)
            z += dz
            for c, k in (('Left', 'g'), ('Right', 'd')):
                mur = m == k
                o.append(f'        <section name="{c} Side">'); nu(10, 'start width', 4); nu(10, 'end width', 4); at(10, 'surface', 'terre-bord-grass'); o.append('        </section>')
                o.append(f'        <section name="{c} Border">'); nu(10, 'width', .5); nu(10, 'height', MUR if mur else 0)
                at(10, 'surface', 'wall' if mur else 'terre-bord-grass'); at(10, 'style', 'wall' if mur else 'plan'); o.append('        </section>')
                o.append(f'        <section name="{c} Barrier">'); nu(10, 'width', .1); nu(10, 'height', 1); at(10, 'surface', 'barrier'); at(10, 'style', 'fence'); o.append('        </section>')
            o.append('      </section>')
            print(f'{nom}{n:02d} a {s:7.1f} m  x {x:7.1f}  y {y:7.1f}  z {z:5.1f}')
            if t == 'str': x += v * math.cos(a); y += v * math.sin(a)
            else:
                g = 1 if t == 'lft' else -1; b = math.radians(v)
                x += g * r * (math.sin(a + g * b) - math.sin(a)); y -= g * r * (math.cos(a + g * b) - math.cos(a)); a += g * b
            s += lg(e)
    R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../..')
    j = open(R + '/speed-dreams-data/data/tracks/circuit/jarama/jarama.xml', encoding='latin1').read()
    i = j.index('<section name="Main Track">'); tete = j[:i]
    tete = tete.replace('jarama.acc', 'essai-ouvert-trk.ac').replace('name="jarama"', 'name="essai-ouvert"')
    tete = re.sub(r'(<attstr name="name" val=")[^"]*', r'\1Essai ouvert', tete)
    tete = re.sub(r'<section name="Object Maps">.*?</section>\s*</section>', '', tete, flags=re.S)
    tete = re.sub(r'<attstr name="elevation map"[^>]*>', '', tete)
    # route en terre tassee : valeurs que le moteur donne lui-meme a un sol « terre » (surface.cpp, TR_STATE_DIRT)
    m = lambda n, im, mu, rr, ru, lo: f'''    <section name="{n}">
      <attstr name="texture name" val="{im}" />
      <attstr name="texture type" val="continuous" />
      <attnum name="texture size" unit="m" val="10" />
      <attnum name="friction" val="{mu}" />
      <attnum name="rolling resistance" val="{rr}" />
      <attnum name="roughness" unit="m" val="{ru}" />
      <attnum name="roughness wavelength" unit="m" val="{lo}" />
    </section>
'''
    k = tete.index('<section name="Surfaces">') + len('<section name="Surfaces">')
    tete = tete[:k] + '\n' + m('terre-dirt', 'tr-dirt.png', .80, .030, .008, 3.) + m('terre-bord-grass', 'ja-grass.png', .55, .08, .02, 3.) + tete[k:]
    open(d + '/essai-ouvert.xml', 'w', encoding='latin1').write(tete + f'''<section name="Main Track">
    <attnum name="width" unit="m" val="{W}" />
    <attnum name="profil steps length" unit="m" val="4.0" />
    <attstr name="surface" val="terre-dirt" />
    <section name="Track Segments">
''' + '\n'.join(o) + f'''
    </section>
  </section>
  <section name="Cameras">
    <section name="c1">
      <attstr name="segment" val="spec07" />
      <attnum name="to right" val="-8" />
      <attnum name="to start" val="0" />
      <attnum name="height" val="8" />
      <attstr name="fov start" val="tete01" />
      <attstr name="fov end" val="queue{n:02d}" />
    </section>
  </section>
</params>
''')
    print('longueur %.2f m, entre la fin et le debut : %.1f m, et %.1f m de haut' % (s, math.hypot(x, y), z))


if __name__ == '__main__':
    ecrire(sys.argv[1])
