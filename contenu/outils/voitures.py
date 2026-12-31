#!/usr/bin/env python3
"""Generate, from the base Cavallo 360 :
 - the same car with ranges on its settings, so that it can be tuned in the garage ;
 - the GT2 variant, for races with several classes ;
 - the Boxer RS, a track car for the road with a flat six behind the rear axle (its model : boxer.py).
Usage, from the root of the repository : python3 contenu/outils/voitures.py"""
import re

BASE = 'speed-dreams-data/data/cars/models/sc-cavallo-360/sc-cavallo-360.xml'


class Car:
    def __init__(self, text):
        self.text = text

    def _attr(self, section, name, change):
        """Apply change() to the line of an attribute, given the path of its section."""
        out, path, done = [], [], 0
        for line in self.text.split('\n'):
            m = re.search(r'<section name="([^"]*)"', line)
            if m:
                path.append(m[1])
            if '/'.join(path) == section and 'name="%s"' % name in line and '<att' in line:
                line = change(line)
                done += 1
            if '</section>' in line:
                path.pop()
            out.append(line)
        assert done == 1, (section, name, done)
        self.text = '\n'.join(out)

    def set(self, section, name, value):
        self._attr(section, name, lambda l: re.sub(r'\bval="[^"]*"', 'val="%s"' % value, l))

    def scale(self, section, name, k):
        def change(line):
            v = float(re.search(r'\bval="([^"]*)"', line)[1])
            return re.sub(r'\bval="[^"]*"', 'val="%.5g"' % (v * k), line)
        self._attr(section, name, change)

    def range(self, section, name, lo, hi):
        def change(line):
            line = re.sub(r' (min|max)="[^"]*"', '', line)
            return re.sub(r' val="', ' min="%s" max="%s" val="' % (lo, hi), line)
        self._attr(section, name, change)

    def add(self, section, line):
        """Add an attribute at the beginning of a section without sub-section in its path."""
        tag = '<section name="%s">' % section
        assert self.text.count(tag) == 1, section
        self.text = self.text.replace(tag, tag + '\n\t\t' + line)


WHEELS = ['Front Right', 'Front Left', 'Rear Right', 'Rear Left']


def ranges(c, spring, bar, damper, ride):
    for i, lo, hi in ((1, 2.6, 4.2), (2, 1.8, 2.9), (3, 1.3, 2.2), (4, 1.0, 1.8), (5, 0.8, 1.5), (6, 0.65, 1.3)):
        c.range('Gearbox/gears/%d' % i, 'ratio', lo, hi)
    c.range('Rear Differential', 'ratio', 3.4, 5.4)
    c.range('Rear Differential', 'locking input torque', 5, 200)
    c.range('Rear Differential', 'max slip bias', 0.05, 0.8)
    for a in ('Front', 'Rear'):
        c.range(a + ' Anti-Roll Bar', 'spring', 0, bar)
    for w in WHEELS:
        c.range(w + ' Wheel', 'ride height', ride[0], ride[1])
        c.range(w + ' Wheel', 'toe', -1, 1)
        c.range(w + ' Wheel', 'camber', -4.5, 0.5)
        s = w + ' Suspension'
        c.range(s, 'spring', spring[0], spring[1])
        c.range(s, 'packers', 0, 40)
        for d in ('slow bump', 'slow rebound', 'fast bump', 'fast rebound'):
            c.range(s, d, 0.5, damper)


def write(car, path):
    open(path, 'w', encoding='utf-8', newline='\n').write(car.text)


base = open(BASE, encoding='utf-8').read().replace('\r\n', '\n')
# Engine braking: some 45 N.m at idle speed, 80 at the red line, as a 3.6 litre V8
engine = Car(base)
engine.set('Engine', 'brake coefficient', 0.12)
base = engine.text

road = Car(base)
ranges(road, (20, 120), 80, 14, (70, 140))
write(road, 'contenu/cars/models/sc-cavallo-360/sc-cavallo-360.xml')

gt = Car(base.replace('sc-cavallo-360', 'gt2-cavallo-360').replace('name="Cavallo 360"', 'name="Cavallo 360 GT2"'))
gt.set('Car', 'category', 'LS-GT2')
gt.set('Car', 'mass', 1180)
gt.set('Car', 'GC height', 0.40)
gt.set('Aerodynamics', 'Cx', 0.40)
gt.set('Aerodynamics', 'front Clift', 0.30)
gt.set('Aerodynamics', 'rear Clift', 0.42)
for i in range(1, 12):
    gt.scale('Engine/data points/%d' % i, 'Tq', 1.12)
gt.set('Brake System', 'max pressure', 16500)
gt.set('Steer', 'steer lock', 28)
gt.set('Steer', 'steering wheel rotation', 720)
gt.set('Rear Differential', 'locking input torque', 60)
gt.scale('Rear Differential', 'ratio', 1.06)
gt.set('Front Anti-Roll Bar', 'spring', 50)
gt.set('Rear Anti-Roll Bar', 'spring', 30)
for w in WHEELS:
    front = w.startswith('Front')
    gt.set(w + ' Wheel', 'mu', 1.16 if front else 1.21)
    gt.set(w + ' Wheel', 'tire width', 265 if front else 315)
    gt.set(w + ' Wheel', 'rim diameter', 18.0)
    gt.set(w + ' Wheel', 'stiffness', 26.0)
    gt.set(w + ' Wheel', 'ride height', 80)
    gt.set(w + ' Wheel', 'camber', -2.0 if front else -1.5)
    gt.set(w + ' Wheel', 'optimal temperature', 80.0)
    gt.set(w + ' Wheel', 'wear', 1.3)
    s = w + ' Suspension'
    gt.set(s, 'spring', 105 if front else 130)
    gt.set(s, 'suspension course', 0.12)
    for d in ('slow bump', 'slow rebound', 'fast bump', 'fast rebound'):
        gt.scale(s, d, 1.6)
ranges(gt, (60, 260), 160, 24, (60, 110))
write(gt, 'contenu/variantes/gt2-cavallo-360/gt2-cavallo-360.xml')


# Boxer RS. Aims at the published figures of a modern car of this kind : 1450 kg, 525 hp at 8500 rpm,
# 465 N.m at 6300 rpm, 7 gears, 0 to 100 km/h in 3.2 s, 0 to 200 in 10.6 s, 296 km/h, 860 kg of downforce at 285 km/h.
def section(text, name, new, indent='\t'):
    """Replace a whole section, given by its name and its indentation."""
    pattern = r'\n%s<section name="%s">.*?\n%s</section>' % (indent, name, indent)
    text, n = re.subn(pattern, lambda m: '\n' + new, text, flags=re.S)
    assert n == 1, (name, n)
    return text


def points(curve):
    out = ['\t\t<section name="data points">']
    for i, (rpm, tq) in enumerate(curve, 1):
        out += ['\t\t\t<section name="%d">' % i, '\t\t\t\t<attnum name="rpm" unit="rpm" val="%d"/>' % rpm,
                '\t\t\t\t<attnum name="Tq" unit="N.m" val="%.1f"/>' % tq, '\t\t\t</section>']
    return '\n'.join(out + ['\t\t</section>'])


def lights(places):
    out = ['\t\t<section name="Light">']
    for i, (kind, x, y, z, size) in enumerate([(k, x, s * y, z, l) for k, x, y, z, l in places for s in (1, -1)], 1):
        out += ['\t\t\t<section name="%d">' % i, '\t\t\t\t<attstr name="type" val="%s"/>' % kind]
        out += ['\t\t\t\t<attnum name="%s" val="%s"/>' % v for v in (('xpos', x), ('ypos', y), ('zpos', z), ('size', size))]
        out.append('\t\t\t</section>')
    return '\n'.join(out + ['\t\t</section>'])


text = base.replace('sc-cavallo-360', 'sc-boxer-rs').replace('name="Cavallo 360"', 'name="Boxer RS"')
text = section(text, 'data points', points([
    (0, 200), (1000, 270), (2000, 335), (3000, 385), (4000, 405), (5000, 435), (6300, 465), (7500, 452), (8500, 434),
    (9000, 405), (9500, 250)]), '\t\t')
text = section(text, 'Light', lights([
    ('head1', 1.82, 0.63, 0.60, 0.25), ('head2', 1.96, 0.52, 0.53, 0.18), ('rear', -2.17, 0.60, 0.59, 0.18),
    ('brake', -2.17, 0.66, 0.59, 0.20), ('brake', -1.66, 0.06, 0.87, 0.06)]), '\t\t')
sixth = re.search(r'\n\t\t\t<section name="6">\s*<attnum name="ratio" val="0.85"/>.*?</section>', text, re.S)[0]
text = text.replace(sixth, sixth + sixth.replace('name="6"', 'name="7"'))
# Place of the driver, of the steering wheel and of the needle in this cabin
a, b = text.index('<section name="Steer Wheel">'), text.index('<section name="Light">')
cabin = text[a:b].replace('name="xpos" val="0.20"', 'name="xpos" val="0.14"') \
    .replace('name="ypos" val="0.37"', 'name="ypos" val="0.2924"').replace('name="zpos" val="0.13"', 'name="zpos" val="0.155"')
text = text[:a] + cabin + text[b:]
text = re.sub(r'\s*<section name="Speedometer Needle">.*?</section>', '', text, flags=re.S)

rs = Car(text)
rs.set('Bonnet', 'xpos', 0.95)
rs.set('Bonnet', 'zpos', 1.05)
rs.set('Driver', 'xpos', -0.02)
rs.set('Driver', 'ypos', 0.2924)
rs.set('Driver', 'zpos', 0.90)
rs.set('Graphic Objects/Steer Wheel', 'xpos', 0.70)
rs.set('Graphic Objects/Steer Wheel', 'zpos', 0.575)
rs.set('Graphic Objects/Tachometer Needle', 'xpos', 0.447)
rs.set('Graphic Objects/Tachometer Needle', 'ypos', 0.2924)
rs.set('Graphic Objects/Tachometer Needle', 'zpos', 0.7275)
rs.set('Sound', 'engine model', 'Air-cooled Flat-six')
rs.set('Sound', 'engine sample', 'boxer.wav')
rs.set('Car', 'category', 'Supercars-RS')
for k, v in (('body length', 4.58), ('overall length', 4.58), ('body width', 1.92), ('overall width', 1.98), ('body height', 1.32),
             ('mass', 1490), ('GC height', 0.44), ('front-rear weight repartition', 0.39), ('mass repartition coefficient', 0.85),
             ('fuel tank', 64)):
    rs.set('Car', k, v)
rs._attr('Car', 'initial fuel', lambda l: '\t\t<attnum name="initial fuel" unit="l" min="1.0" max="64.0" val="64.0"/>')
for i, y in ((1, -0.12), (2, 0.12)):
    rs.set('Exhaust/%d' % i, 'xpos', -2.28)
    rs.set('Exhaust/%d' % i, 'ypos', y)
    rs.set('Exhaust/%d' % i, 'zpos', 0.20)
rs.set('Aerodynamics', 'Cx', 0.405)
rs.set('Aerodynamics', 'front area', 2.15)
rs.set('Aerodynamics', 'front Clift', 0.25)
rs.set('Aerodynamics', 'rear Clift', 0.50)
for k, v in (('capacity', 4.0), ('cylinders', 6), ('shape', 'h'), ('position', 'rear'), ('inertia', 0.10),
             ('revs maxi', 9500), ('revs limiter', 9000)):
    rs.set('Engine', k, v)
rs.set('Clutch', 'inertia', 0.10)
rs.set('Gearbox', 'shift time', 0.1)
for i, r in enumerate((3.75, 2.38, 1.72, 1.34, 1.11, 0.96, 0.84), 1):
    rs.set('Gearbox/gears/%d' % i, 'ratio', r)
rs.set('Rear Differential', 'ratio', 4.10)
rs.set('Rear Differential', 'locking input torque', 50)
rs.set('Steer', 'steer lock', 34)
rs.set('Steer', 'steering wheel rotation', 900)
rs.set('Brake System', 'max pressure', 17000)
rs.set('Brake System', 'front-rear brake repartition', 0.52)
rs.set('Front Axle', 'xpos', 1.249)
rs.set('Rear Axle', 'xpos', -1.207)
rs.set('Front Anti-Roll Bar', 'spring', 45)
rs.set('Rear Anti-Roll Bar', 'spring', 20)
for w in WHEELS:
    front = w.startswith('Front')
    side = -1 if 'Right' in w else 1
    s = w + ' Wheel'
    for k, v in (('ypos', side * (0.785 if front else 0.79)), ('rim diameter', 20.0 if front else 21.0),
                 ('tire width', 275 if front else 335), ('tire height-width ratio', 0.29 if front else 0.235),
                 ('ride height', 90), ('camber', -2.0 if front else -1.7), ('mu', 1.15 if front else 1.24),
                 ('stiffness', 24.0), ('operating load', 3400 if front else 4600), ('optimal temperature', 75.0), ('wear', 1.2)):
        rs.set(s, k, v)
    s = w + ' Suspension'
    rs.set(s, 'spring', 85 if front else 125)
    rs.set(s, 'suspension course', 0.13)
    for k, v in zip(('slow bump', 'slow rebound', 'fast bump', 'fast rebound'), (3.6, 6.6, 2.3, 4.0) if front else (5.0, 9.4, 3.1, 5.6)):
        rs.set(s, k, v)
    rs.set(w + ' Brake', 'disk diameter', 408 if front else 390)
ranges(rs, (40, 220), 120, 20, (65, 120))
rs.range('Gearbox/gears/7', 'ratio', 0.55, 1.15)
write(rs, 'contenu/cars/models/sc-boxer-rs/sc-boxer-rs.xml')
