#!/usr/bin/env python3
"""Dessine le logo et l'icone d'OpenSimRacing. Dessin original, fait pour ce jeu.
Demande : rsvg-convert, ImageMagick, la police Montserrat (licence OFL).
Usage : habillage/logo/dessiner.py      (reecrit les images de habillage/)"""
import math
import os
import subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, '..', 'data', 'data')
TRACK = os.path.join(HERE, '..', 'data', 'tracks', 'circuit', 'jarama')
RED, WHITE, BLACK = '#e10b1f', '#f4f5f7', '#0d0f12'


def point(r, a, cx=256, cy=256):
    return cx + r * math.cos(math.radians(a)), cy - r * math.sin(math.radians(a))


def arc(r, a0, a1):
    """From a0 to a1 (degrees), clockwise."""
    (x0, y0), (x1, y1) = point(r, a0), point(r, a1)
    return 'M%.1f %.1f A%d %d 0 %d 1 %.1f %.1f' % (x0, y0, r, r, (a0 - a1) % 360 > 180, x1, y1)


def mark(back=BLACK):
    """The O : a ring of track with its kerb, cut by the racing line that leaves it."""
    s = '<circle cx="256" cy="256" r="164" fill="none" stroke="%s" stroke-width="84"/>' % WHITE
    # Kerb along the inside
    n, a0, a1 = 9, 232, 70
    for i in range(n):
        b0, b1 = a0 + (a1 - a0) * i / n, a0 + (a1 - a0) * (i + 1) / n
        s += '<path d="%s" fill="none" stroke="%s" stroke-width="30"/>' % (arc(121, b0, b1), RED if i % 2 == 0 else WHITE)
    line = 'M92 452 C 176 318, 300 226, 512 176 L 484 262 C 344 288, 246 344, 176 452 Z'
    s += '<path d="%s" fill="%s" stroke="%s" stroke-width="34" stroke-linejoin="miter"/>' % (line, back, back)
    s += '<path d="%s" fill="%s"/>' % (line, RED)
    return '<g transform="translate(54 0) skewX(-12)">%s</g>' % s


def svg(w, h, body):
    return '<svg xmlns="http://www.w3.org/2000/svg" width="%g" height="%g" viewBox="0 0 %g %g">%s</svg>' % (w, h, w, h, body)


def icon():
    return svg(512, 512, '<rect x="8" y="8" width="496" height="496" rx="104" fill="%s"/>'
               '<rect x="14" y="14" width="484" height="484" rx="98" fill="none" stroke="#2a2e35" stroke-width="6"/>'
               '<g transform="translate(256 256) scale(.80) translate(-268 -262)">%s</g>' % (BLACK, mark()))


def LOCKUP():
    """The mark, OPENSIM and RACING one above the other : stays readable in small sizes. 800x215."""
    style = 'font-family="Montserrat" font-weight="900" font-style="italic" letter-spacing="-2" font-size="104"'
    s = '<g transform="translate(18 -10) scale(.46)">%s</g>' % mark()
    for stroke in (18, 0):
        for text, y, color in (('OPENSIM', 102, WHITE), ('RACING', 194, RED)):
            s += '<text x="272" y="%d" %s fill="%s"%s>%s</text>' % (
                y, style, BLACK if stroke else color,
                ' stroke="%s" stroke-width="%d" stroke-linejoin="round"' % (BLACK, stroke) if stroke else '', text)
    return s


def logo(w=800, h=215, fill=1.0):
    k = w / 800 * fill
    return svg(w, h, '<g transform="translate(%g %g) scale(%g)">%s</g>' % (w * (1 - fill) * .9, (h - 215 * k) / 2, k, LOCKUP()))


def banner():
    """One side of the gantry of a track, 512x256."""
    return svg(512, 256, '<rect width="512" height="256" fill="%s"/><rect width="512" height="12" fill="%s"/>'
               '<rect y="244" width="512" height="12" fill="%s"/><g transform="translate(4 36) scale(.63)">%s</g>'
               % (BLACK, RED, RED, LOCKUP()))


def render(source, path, w=None):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    args = ['rsvg-convert'] + (['-w', str(w)] if w else []) + ['-o', path]
    subprocess.run(args, input=source.encode(), check=True)


def magick(*args):
    subprocess.run(['convert'] + [str(a) for a in args], check=True)


if __name__ == '__main__':
    open(os.path.join(HERE, 'icone.svg'), 'w').write(icon())
    open(os.path.join(HERE, 'logo.svg'), 'w').write(logo())
    render(logo(), os.path.join(HERE, 'logo.png'), 1600)
    render(icon(), os.path.join(HERE, 'icone.png'), 512)

    # Menus : same shapes as the pictures they replace, twice as fine
    render(logo(380, 240), os.path.join(OUT, 'img', 'logo-big.png'), 760)
    # The menus push this one over the border of the screen
    render(logo(512, 256, .80), os.path.join(OUT, 'img', 'logo.png'), 1024)

    big = os.path.join(HERE, 'icone.png')
    icons = os.path.join(OUT, 'icons')
    os.makedirs(icons, exist_ok=True)
    render(icon(), os.path.join(icons, 'icon.png'), 256)
    open(os.path.join(icons, 'icon.svg'), 'w').write(icon())
    magick(big, '-define', 'icon:auto-resize=256,128,64,48,32,24,16', os.path.join(icons, 'icon.ico'))
    magick(big, '-background', 'black', '-alpha', 'remove', '-resize', '96x96', 'BMP3:' + os.path.join(icons, 'icon.bmp'))

    # Gantry of Jarama : four panels, the upper ones upside down
    panel = '/tmp/panneau.png'
    render(banner(), panel)
    os.makedirs(TRACK, exist_ok=True)
    base = os.path.join(HERE, '..', '..', 'speed-dreams-data', 'data', 'tracks', 'circuit', 'jarama', 'pylon3.png')
    magick(base, panel, '-geometry', '+0+256', '-composite', '(', panel, '-rotate', '180', ')',
           '-geometry', '+512+0', '-composite', '-strip', os.path.join(TRACK, 'pylon3.png'))
