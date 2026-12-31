#!/usr/bin/env python3
"""Dessine les pictogrammes des voyants du cockpit : data/img/voyants.png, 4 x 4 cases de 128 pixels.
L'ordre des cases est celui de `Icon` dans src/modules/graphic/osggraph/Car/OsgCockpit.cpp."""
import os, subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
S = 'fill="none" stroke="#fff" stroke-width="7" stroke-linecap="round" stroke-linejoin="round"'
F = 'fill="#fff"'


def text(t, size=34, y=76):
    return '<text x="64" y="%d" font-family="Liberation Sans" font-weight="bold" font-size="%d" text-anchor="middle" %s>%s</text>' % (y, size, F, t)


BRACKETS = '<path d="M24 30 A50 50 0 0 0 24 98 M104 30 A50 50 0 0 1 104 98" %s/>' % S
CAR = '<path d="M36 62 L44 40 H84 L92 62 V84 H36 Z" %s/><circle cx="48" cy="72" r="4" %s/><circle cx="80" cy="72" r="4" %s/>' % (S, F, F)
ICONS = [
    '<rect width="128" height="128" %s/>' % F,                                                          # plein
    '<circle cx="64" cy="64" r="37" %s/>' % S + BRACKETS.replace('M24 30', 'M18 34').replace('24 98', '18 94').replace('M104 30', 'M110 34').replace('104 98', '110 94') + text('ABS', 27, 74),
    CAR + '<path d="M44 92 q8 8 0 14 q-8 7 0 13 M84 92 q8 8 0 14 q-8 7 0 13" %s/>' % S.replace('7"', '6"') + text('T', 24, 30),   # antipatinage
    CAR + '<path d="M50 92 q12 7 0 14 q-14 7 0 13 M78 92 q12 7 0 14 q-14 7 0 13" %s/>' % S.replace('7"', '6"'),                # ESP
    '<circle cx="64" cy="64" r="35" %s/>' % S + BRACKETS + text('P', 48, 81),                          # frein a main
    '<path d="M34 52 H46 L54 42 H84 V52 H94 L100 60 V88 H72 L64 96 H42 V82 H34 Z M56 42 V32 M44 32 H72 M18 56 V82 M18 69 H34 M100 66 H112 M112 56 V86" %s/>' % S,  # moteur
    '<path d="M34 104 V34 a8 8 0 0 1 8 -8 H70 a8 8 0 0 1 8 8 V104 M26 104 H86 M46 40 H66 V58 H46 Z M78 66 h6 a8 8 0 0 1 8 8 v14 a7 7 0 0 0 14 0 V54 L92 40" %s/>' % S,  # essence
    '<path d="M58 74 V28 a7 7 0 0 1 14 0 V74 a15 15 0 1 1 -14 0 M72 34 h14 M72 48 h14 M72 62 h14 M18 96 q8 -9 16 0 M94 96 q8 -9 16 0 M18 112 q8 -9 16 0 q8 9 16 0 q8 -9 16 0 q8 9 16 0 q8 -9 16 0" %s/><circle cx="65" cy="87" r="8" %s/>' % (S.replace('7"', '6"'), F),  # eau
    '<path d="M20 58 L36 48 L46 60 H84 L112 46 L94 86 H46 V70 L30 66 Z M56 60 V48 M46 48 H68" %s/><path d="M112 66 q10 16 0 20 q-10 -4 0 -20" %s/>' % (S, F),   # huile
    '<path d="M62 34 a32 30 0 0 1 0 60 q-10 -30 0 -60 M44 42 L18 50 M42 58 L16 66 M42 74 L16 82 M46 90 L20 98" %s/>' % S,    # feux
    '<path d="M62 34 a32 30 0 0 1 0 60 q-10 -30 0 -60 M44 40 H16 M42 56 H14 M42 72 H14 M44 88 H16" %s/>' % S,                # pleins phares
    '<path d="M22 92 A46 46 0 1 1 106 92 M64 72 L92 44" %s/><circle cx="64" cy="72" r="8" %s/>' % (S, F) + text('!', 30, 112),   # limiteur
    '<path d="M18 50 Q60 28 110 46 Q66 48 18 58 Z M54 54 V96 M40 98 H88 M90 62 V84 M80 74 L90 86 L100 74" %s/>' % S,        # aileron
    '<circle cx="64" cy="64" r="60" %s/>' % F,                                                          # disque
    '<rect x="20" y="42" width="88" height="56" rx="5" %s/><path d="M34 42 V32 H48 V42 M80 42 V32 H94 V42 M32 66 H50 M78 66 H96 M87 57 V75" %s/>' % (S, S),   # batterie
    '<path d="M64 20 L112 104 H16 Z M64 50 V76" %s/><circle cx="64" cy="90" r="5" %s/>' % (S, F),       # alerte
]

if __name__ == '__main__':
    body = ''.join('<svg x="%d" y="%d" width="128" height="128" viewBox="0 0 128 128">%s</svg>'
                   % (i % 4 * 128, i // 4 * 128, ('<g transform="translate(64 64) scale(%s) translate(-64 -64)">%s</g>' % ('1' if i == 0 else '.92', c)))
                   for i, c in enumerate(ICONS))
    out = os.path.join(HERE, '..', 'data', 'data', 'img', 'voyants.png')
    subprocess.run(['rsvg-convert', '-o', out], input=('<svg xmlns="http://www.w3.org/2000/svg" width="512" height="512">%s</svg>' % body).encode(), check=True)
