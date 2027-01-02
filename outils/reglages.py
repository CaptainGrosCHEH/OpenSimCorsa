#!/usr/bin/env python3
"""Change les reglages du launcher pour les essais.
Usage : reglages.py <dossier de reglages> [--volant] [nom=valeur ...]"""
import os
import re
import shutil
import sys

root = sys.argv[1]
path = root + '/config/launcher.xml'
if not os.path.exists(path):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    shutil.copy(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'launcher.xml'), path)
text = open(path, encoding='utf-8').read()

for arg in sys.argv[2:]:
    if arg.startswith('--'):
        continue
    key, value = arg.split('=', 1)
    text, n = re.subn(r'(name="%s"[^>]*? val=")[^"]*' % re.escape(key), lambda m: m[1] + value, text)
    if not n:
        sys.exit('Reglage inconnu : %s. Il y a : %s' % (key, ', '.join(re.findall(r'name="([^"]+)"[^>]* val=', text))))
open(path, 'w', encoding='utf-8').write(text)

if '--volant' in sys.argv:
    # The fake wheel of faux-volant.c : pedals, wheel, handbrake. Paddles : buttons 5 (up) and 6 (down). Handbrake : button 3.
    controls = {
        'transmission': 'auto', 'auto reverse': 'no',
        'left steer': 'AXIS0-1', 'left steer min': 0, 'left steer max': 1, 'left steer power': -1,
        'right steer': 'AXIS0-1', 'right steer min': 0, 'right steer max': 1, 'right steer power': 1,
        'throttle': 'AXIS0-0', 'throttle min': 1, 'throttle max': -1, 'throttle power': 1,
        'brake': 'AXIS1-0', 'brake min': 1, 'brake max': -1, 'brake power': 1,
        'clutch': 'AXIS2-0', 'clutch min': 1, 'clutch max': -1, 'clutch power': 1,
        'up shift': 'BTN5-1', 'down shift': 'BTN6-1', 'ebrake cmd': 'ATOB0-2', 'ebrake min': -0.34, 'ebrake max': 1.01,
    }
    path = root + '/drivers/human/preferences.xml'
    if not os.path.exists(path):
        os.makedirs(os.path.dirname(path), exist_ok=True)
        shutil.copy(os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                 '../speed-dreams-data/data/drivers/human/preferences.xml'), path)
    text = open(path, encoding='utf-8').read()
    start = text.index('<section name="1">', text.index('<section name="Drivers">')) + len('<section name="1">')
    end = text.index('</section>', start)
    player = text[start:end]
    for key, value in controls.items():
        kind = 'attstr' if isinstance(value, str) else 'attnum'
        player = re.sub(r'\n[^\n]*name="%s"[^\n]*' % re.escape(key), '', player)
        player += '  <%s name="%s" val="%s"/>\n      ' % (kind, key, value)
    open(path, 'w', encoding='utf-8').write(text[:start] + player + text[end:])

    path = root + '/config/telemetry.xml'
    open(path, 'w', encoding='utf-8').write('<?xml version="1.0" encoding="UTF-8"?>\n<!DOCTYPE params SYSTEM "params.dtd">\n'
        '<params name="Telemetry">\n  <section name="Telemetry">\n    <attstr name="shown" val="yes"/>\n  </section>\n</params>\n')

    # The rules of the race (track limits, walls) only exist from this level
    path = root + '/drivers/human/human.xml'
    if not os.path.exists(path):
        shutil.copy(os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                 '../speed-dreams-data/data/drivers/human/human.xml'), path)
    text = open(path, encoding='utf-8').read()
    open(path, 'w', encoding='utf-8').write(re.sub(r'(name="skill level"[^>]*? val=")[^"]*', r'\1pro', text))
