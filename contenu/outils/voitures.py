#!/usr/bin/env python3
"""Generate, from the base Cavallo 360 :
 - the same car with ranges on its settings, so that it can be tuned in the garage ;
 - the GT2 variant, for races with several classes.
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
