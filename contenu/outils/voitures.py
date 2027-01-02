#!/usr/bin/env python3
"""Generate, from the base Cavallo 360 :
 - the same car with ranges on its settings, so that it can be tuned in the garage ;
 - the GT2 variant, for races with several classes ;
 - the Boxer RS, a track car for the road with a flat six behind the rear axle (its model : boxer.py).
Usage, from the root of the repository : python3 contenu/outils/voitures.py"""
import json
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
# Height of the centre of gravity : the game adds the ride height, 0.37 + 0.10 = 0.47 m from the ground (it was 0.56). ESTIMATE, nothing published for
# a 360. Around it : Toyota MR2 1986, also mid-engined, 0.485 to 0.508 m measured (NHTSA, SAE 1999-01-1336) ; Ferrari 308, 16 to 19 inches (ferrarichat.com, 129173)
road.set('Car', 'GC height', 0.37)
# Less load goes to the front when braking : more pressure for the same distance as before, 100 to 0 in 38.6 m
road.set('Brake System', 'max pressure', 14800)
# The no-wheel view and the wipers are added to this file by habillage/cavallo-360/equiper.py : keep them
ROAD = 'contenu/cars/models/sc-cavallo-360/sc-cavallo-360.xml'
now = open(ROAD, encoding='utf-8').read()
for pat, before in ((r'(?:\t<!-- Vue sans volant[^\n]*\n)?\t<section name="Dashboard">\n.*?\n\t</section>\n\n?', '\t<section name="Sound">\n'),
                    (r'\t\t<section name="Wipers">\n.*?\n\t\t</section>\n\n?', '\t\t<section name="Steer Wheel">\n')):
    m = re.search(pat, now, re.S)
    if m: road.text = road.text.replace(before, m[0] + before, 1)
# Rear fog lamps : two, the lower half of the red ring of the inner round lights, as on a European 360 (ferrarichat.com, thread 478379 : an owner ;
# superformance.co.uk : inner lamp "Fog/Reverse", left and right). Steady. Place and size measured on the model.
LAMP = '''\t\t\t<section name="%d">
\t\t\t\t<attstr name="type" val="rain"/>
\t\t\t\t<attstr name="mode" val="steady"/>
\t\t\t\t<attnum name="xpos" val="-2.106"/>
\t\t\t\t<attnum name="ypos" val="%s"/>
\t\t\t\t<attnum name="zpos" val="0.589"/>
\t\t\t\t<attnum name="size" val="0.12"/>
\t\t\t\t<attnum name="width" val="0.13"/>
\t\t\t\t<attnum name="height" val="0.13"/>
\t\t\t\t<attstr name="texture" val="feu-brouillard.png"/>
\t\t\t</section>
'''
road.text, n = re.subn(r'(\t\t<section name="Light">\n.*?\n)(\t\t</section>)', lambda m: m[1] + LAMP % (12, '0.557') + LAMP % (13, '-0.557') + m[2], road.text, count=1, flags=re.S)
assert n == 1
write(road, ROAD)

gt = Car(base.replace('sc-cavallo-360', 'gt2-cavallo-360').replace('name="Cavallo 360"', 'name="Cavallo 360 GT2"'))
gt.set('Car', 'category', 'LS-GT2')
gt.set('Car', 'mass', 1180)
# 0.37 + 0.08 of ride height = 0.45 m from the ground : 2 cm under the road car, as its body. ESTIMATE, nothing published (it was 0.48)
gt.set('Car', 'GC height', 0.37)
gt.set('Aerodynamics', 'Cx', 0.40)
gt.set('Aerodynamics', 'front Clift', 0.30)
gt.set('Aerodynamics', 'rear Clift', 0.42)
for i in range(1, 12):
    gt.scale('Engine/data points/%d' % i, 'Tq', 1.12)
gt.set('Brake System', 'max pressure', 17100)     # 100 to 0 in 28.9 m, 29.0 before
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


FAR = 30              # pixels for a metre : below, some 20 metres away, the lighter model is shown
text = base.replace('sc-cavallo-360', 'sc-boxer-rs').replace('name="Cavallo 360"', 'name="Boxer RS"')
text = section(text, 'data points', points([
    (0, 200), (1000, 270), (2000, 335), (3000, 385), (4000, 405), (5000, 435), (6300, 465), (7500, 452), (8500, 434),
    (9000, 405), (9500, 250)]), '\t\t')
# Measured on the model by outils/boxer-rs/equipement.py : the lit glass of each lamp, and the wipers
EQUIPMENT = json.load(open('contenu/outils/boxer-rs/equipement.json'))


def numbered(name, items):
    out = ['\t\t<section name="%s">' % name]
    for i, item in enumerate(items, 1):
        out.append('\t\t\t<section name="%d">' % i)
        out += ['\t\t\t\t<%s name="%s" val="%s"/>' % (('attstr', k, v) if isinstance(v, str) else ('attnum', k, '%.5g' % v)) for k, v in item.items()]
        out.append('\t\t\t</section>')
    return '\n'.join(out + ['\t\t</section>'])


text = section(text, 'Light', numbered('Light', EQUIPMENT['feux']) + '\n' + numbered('Wipers', EQUIPMENT['balais']), '\t\t')
text = section(text, 'Ranges', '''\t\t<section name="Ranges">
\t\t\t<section name="1">
\t\t\t\t<attnum name="threshold" val="%s"/>
\t\t\t\t<attstr name="car" val="sc-boxer-rs.acc"/>
\t\t\t\t<attstr name="wheels" val="yes"/>
\t\t\t</section>
\t\t\t<section name="2">
\t\t\t\t<attnum name="threshold" val="0"/>
\t\t\t\t<attstr name="car" val="sc-boxer-rs-loin.acc"/>
\t\t\t\t<attstr name="wheels" val="yes"/>
\t\t\t</section>
\t\t</section>''' % FAR, '\t\t')
sixth = re.search(r'\n\t\t\t<section name="6">\s*<attnum name="ratio" val="0.85"/>.*?</section>', text, re.S)[0]
text = text.replace(sixth, sixth + sixth.replace('name="6"', 'name="7"'))
# Place of the driver, of the steering wheel and of the needle in this cabin
a, b = text.index('<section name="Steer Wheel">'), text.index('<section name="Light">')
cabin = text[a:b].replace('name="xpos" val="0.20"', 'name="xpos" val="0.14"') \
    .replace('name="ypos" val="0.37"', 'name="ypos" val="0.2924"').replace('name="zpos" val="0.13"', 'name="zpos" val="0.155"')
text = text[:a] + cabin + text[b:]
text = re.sub(r'(<section name="Tachometer Needle">\s*<attstr name="model" val=")speedometer', r'\1aiguille', text)
text = re.sub(r'(<section name="Speedometer Needle">\s*<attstr name="model" val=")speedometer', r'\1aiguille-vitesse', text)

# Fuel is added by the game : 1450 kg with 90 % of the 64 litres, less 43 kg of fuel, plus a driver of 75 kg
RS_MASS = 1482
# GC height : the game adds the ride height to it, 0.37 gives a centre of gravity at 0.46 m
RS_LIFT = 0.77        # measured on a test track : 398 kg of downforce at 200 km/h, 860 at 285 (Porsche, 08/2022 : 409 and 860)
# Share of the front wing. The drag and the thrust take load off the front wheels : 0.40 leaves them 31 % of the downforce at 227 km/h.
# Real cars, on the wheels at 200 km/h : 35 % for the 992 GT3 (50 and 94 kg), 32 % for the 991.2 GT3 RS (64 and 136), pff.de quoting Porsche.
# The 992 GT3 RS itself : not found, so an estimate. It was 0.30, which left 20 % : the front let go too early in fast corners
RS_FRONT = 0.40
RS_OPEN = 0.97        # drag with the wing open
# Measured here, on warm tyres : 1.35 g at 83 km/h, 1.46 at 149, 1.69 at 226, 100 to 0 in 27.5 m, 200 to 0 in 97.2.
# Real car on Cup 2 R : 1.16 to 1.18 g on the skidpad, but there it also brakes at 1.23 g only (Car and Driver, 70 mph to 0 in 133 ft), against
# 1.40 g on the ground of the German tests (100 to 0 in 28 m) : the same ratio gives 1.33 g. Peak above 200 km/h : 1.95 g (sport auto)
RS_MU = 1.28, 1.42
RS_LATERAL = 0.90     # lateral grip against braking grip
# The game looks for this feature with an s ; without it, the downforce is applied too far back
text = text.replace('<attstr name="shifting aero coordinate" in="yes" val="yes"/>', '<attstr name="shifting aero coordinates" in="yes" val="yes"/>')
rs = Car(text)
rs.set('Bonnet', 'xpos', 0.95)
rs.set('Bonnet', 'zpos', 1.05)
# The eyes, behind the visor of the driver : 0.43 m from the wheel : a little closer than a real driver (about 0.49), asked for by Sebastien
rs.set('Driver', 'xpos', -0.11)
rs.set('Driver', 'ypos', 0.2924)
rs.set('Driver', 'zpos', 0.90)
# No unit on the angles : the game would turn them into radians. The view of the dials, without the wheel : high, 57 cm from the dials, the warning lamps just above the bottom of the screen
rs.text = rs.text.replace('\t<section name="Driver">\n', '''\t<section name="Dashboard">
\t\t<attnum name="xpos" unit="m" val="-0.12"/>
\t\t<attnum name="ypos" unit="m" val="0.2924"/>
\t\t<attnum name="zpos" unit="m" val="0.955"/>
\t\t<attnum name="pitch" val="-1.7"/>
		<attnum name="fov" val="55"/>
\t</section>

\t<section name="Driver">\n''', 1)
rs.set('Graphic Objects/Steer Wheel', 'xpos', 0.70)
rs.set('Graphic Objects/Steer Wheel', 'zpos', 0.597)
rs.set('Graphic Objects/Speedometer Needle', 'xpos', 0.4495)
rs.set('Graphic Objects/Speedometer Needle', 'ypos', 0.1519)
rs.set('Graphic Objects/Speedometer Needle', 'zpos', 0.7275)
rs.set('Graphic Objects', 'speedometer max value', 350)
rs.set('Graphic Objects/Tachometer Needle', 'xpos', 0.4495)
rs.set('Graphic Objects/Tachometer Needle', 'ypos', 0.2924)
rs.set('Graphic Objects/Tachometer Needle', 'zpos', 0.7275)
rs.set('Sound', 'engine model', 'Air-cooled Flat-six')
rs.set('Sound', 'engine sample', 'boxer.wav')
rs.set('Car', 'category', 'Supercars-RS')
for k, v in (('body length', 4.572), ('overall length', 4.572), ('body width', 1.90), ('overall width', 1.98), ('body height', 1.322),
             ('mass', RS_MASS), ('GC height', 0.37), ('front-rear weight repartition', 0.388), ('mass repartition coefficient', 0.85),
             ('fuel tank', 64)):
    rs.set('Car', k, v)
rs._attr('Car', 'initial fuel', lambda l: '\t\t<attnum name="initial fuel" unit="l" min="1.0" max="64.0" val="64.0"/>')
# One pipe on each side, as on the model
for i, y in ((1, -0.485), (2, 0.485)):
    rs.set('Exhaust/%d' % i, 'xpos', -2.31)
    rs.set('Exhaust/%d' % i, 'ypos', y)
    rs.set('Exhaust/%d' % i, 'zpos', 0.135)
# Its own wheels, and a lighter model for the cars that are far
rs.add('Graphic Objects', '<attstr name="3d wheel" val="roue-rs"/>')
for end, name in (('front', 'av'), ('rear', 'ar')):
    rs.add('Graphic Objects', '<attstr name="%s brake disc 3d" val="disque-%s.acc"/>' % (end, name))
    rs.add('Graphic Objects', '<attstr name="%s brake caliper 3d" val="etrier-%s.acc"/>' % (end, name))
# Published : 0.39. A little more here, for the losses that the game does not count, to stop at 296 km/h
rs.set('Aerodynamics', 'Cx', 0.41)
rs.set('Aerodynamics', 'front area', 2.21)
rs.set('Aerodynamics', 'front Clift', RS_LIFT * RS_FRONT)
rs.set('Aerodynamics', 'rear Clift', RS_LIFT * (1 - RS_FRONT))
for k, v in (('capacity', 4.0), ('cylinders', 6), ('shape', 'h'), ('position', 'rear'), ('inertia', 0.13),
             ('revs maxi', 9500), ('revs limiter', 9000)):
    rs.set('Engine', k, v)
# With less inertia, the engine nearly stalls when the automatic clutch bites
rs.set('Clutch', 'inertia', 0.11)
rs.set('Gearbox', 'shift time', 0.05)
for i, r in enumerate((3.75, 2.38, 1.72, 1.34, 1.11, 0.96, 0.84), 1):
    rs.set('Gearbox/gears/%d' % i, 'ratio', r)
rs.set('Rear Differential', 'ratio', 4.27)
rs.set('Rear Differential', 'efficiency', 0.98)
for i in range(1, 8):
    rs.set('Gearbox/gears/%d' % i, 'efficiency', 0.98)
rs.set('Gearbox/gears/r', 'ratio', -3.42)
rs.set('Rear Differential', 'locking input torque', 50)
# 14.1 : 1, and a turning circle of 10.5 m
rs.set('Steer', 'steer lock', 28.5)
rs.set('Steer', 'steering wheel rotation', 804)
# Road tests on the same tyres (Cup 2 R) : 200 to 0 in 96-97 m, 100 to 0 in 28 m. Here : 97.2 and 27.5
rs.set('Brake System', 'max pressure', 18500)
# With the size of the discs, 68 % of the braking is in front. At 0.52, braking into a corner spun the car
rs.set('Brake System', 'front-rear brake repartition', 0.58)
rs.set('Front Axle', 'xpos', 1.249)
rs.set('Rear Axle', 'xpos', -1.208)
# The downforce of each end is applied at the place of its wing : over the axles, to get the real balance
rs.set('Front Wing', 'xpos', 1.249)
rs.set('Rear Wing', 'xpos', -1.208)
# A stiffer front bar lifts the inner front wheel out of slow corners, and the car runs wide.
# Below 8 in front, or above 14 behind, lifting the throttle at 90 km/h makes it slide.
rs.set('Front Anti-Roll Bar', 'spring', 11)
rs.set('Rear Anti-Roll Bar', 'spring', 14)
for w in WHEELS:
    front = w.startswith('Front')
    side = -1 if 'Right' in w else 1
    s = w + ' Wheel'
    for k, v in (('ypos', side * (0.815 if front else 0.791)), ('rim diameter', 20.0 if front else 21.0),
                 ('tire width', 275 if front else 335), ('tire height-width ratio', 0.35 if front else 0.30),
                 ('ride height', 90), ('camber', -2.0 if front else -1.7),
                 ('toe', -side * (0.05 if front else 0.2)), ('mu', RS_MU[0] if front else RS_MU[1]),
                 ('stiffness', 24.0), ('operating load', 4500 if front else 6000),
                 ('inertia', 1.35 if front else 1.95), ('mass', 23 if front else 29), ('optimal temperature', 75.0), ('wear', 1.2),
                 # In the videos of the first drives, the rear tyres stayed at 95-100 degrees, 15 too many,
                 # then the front left one at 105-115
                 ('hysteresis', 0.85 if front else 0.82)):
        rs.set(s, k, v)
    # Wide tyres loose less grip under load than the default ones of the game
    rs.add(s, '<attnum name="lateral mu factor" val="%s"/>\n\t\t<attnum name="load factor min" val="0.85"/>\n\t\t<attnum name="load factor max" val="1.25"/>' % RS_LATERAL)
    # Rate at the wheel : springs of 140-160 and 180-215 N/mm, less the leverage of the arms (estimated)
    s = w + ' Suspension'
    # Free enough in rebound, and at high speed, for the wheels to follow the kerbs
    rs.set(s, 'spring', 85 if front else 125)
    rs.set(s, 'suspension course', 0.13)
    for k, v in zip(('slow bump', 'slow rebound', 'fast bump', 'fast rebound'), (3.6, 5.2, 1.9, 3.0) if front else (5.0, 7.6, 2.6, 4.2)):
        rs.set(s, k, v)
    rs.set(w + ' Brake', 'disk diameter', 408 if front else 380)
# The wing lies down on the straights and stands up to help the brakes ; the rear wheels steer by 2 degrees
rs.text = rs.text.replace('\t<section name="Aerodynamics">', '''\t<section name="Active Aerodynamics">
\t\t<attnum name="open drag factor" val="%s"/>
\t\t<attnum name="open front lift factor" val="0.7"/>
\t\t<attnum name="open rear lift factor" val="0.7"/>
\t\t<attnum name="brake drag factor" val="1.15"/>
\t</section>

\t<section name="Aerodynamics">''' % RS_OPEN, 1)
rs.add('Steer', '<attnum name="rear steer lock" unit="deg" val="2.0"/>')
ranges(rs, (40, 220), 120, 20, (65, 120))
rs.range('Gearbox/gears/7', 'ratio', 0.55, 1.15)
write(rs, 'contenu/cars/models/sc-boxer-rs/sc-boxer-rs.xml')
