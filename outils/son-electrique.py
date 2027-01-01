#!/usr/bin/env python3
"""Fabrique habillage/data/data/sound/electrique.wav : le sifflement d'un moteur electrique de course, en boucle d'une seconde.
Un son de synthese, fait pour ce jeu (aucun enregistrement) : un sifflement a 1000 Hz et ses harmoniques, que le moteur de son monte
et descend avec le regime. Proportions estimees.
Usage : outils/son-electrique.py"""
import math, os, struct, wave
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); N = 44100
PART = ((1000, 1.0), (2000, .30), (3000, .22), (5000, .08), (500, .25), (1010, .18), (990, .18), (250, .12))
x = [sum(a * math.sin(2 * math.pi * f * i / N + f) for f, a in PART) for i in range(N)]
m = max(map(abs, x))
with wave.open(R + '/habillage/data/data/sound/electrique.wav', 'wb') as w:
    w.setnchannels(1); w.setsampwidth(2); w.setframerate(N)
    w.writeframes(b''.join(struct.pack('<h', int(v / m * 26000)) for v in x))
