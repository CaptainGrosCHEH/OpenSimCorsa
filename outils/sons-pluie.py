#!/usr/bin/env python3
"""Fabrique les sons de la pluie et de l'eau sous les pneus, en boucle : habillage/data/data/sound/.
Tout est calcule (aucun enregistrement) : gouttes qui frappent une tole, eau chassee par le pneu,
entendue de dehors puis de l'habitacle, et roue dans une flaque."""
import math, os, random, struct, wave
import numpy as np
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../habillage/data/data/sound/')
F = 44100
random.seed(7)

def band(x, lo, hi):
    """Filtre passe-bande simple, sur deux tours pour que la boucle se referme."""
    n = len(x); a = 1 - math.exp(-2 * math.pi * hi / F); b = 1 - math.exp(-2 * math.pi * lo / F)
    l = h = 0.0; y = [0.0] * n
    for k in range(2 * n):
        l += a * (x[k % n] - l); h += b * (l - h); y[k % n] = l - h
    return y

def save(name, x):
    m = max(abs(v) for v in x); os.makedirs(R, exist_ok=True)
    w = wave.open(R + name, 'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(F)
    w.writeframes(b''.join(struct.pack('<h', int(29000 * v / m)) for v in x)); w.close()

# Pluie sur le toit : des chocs courts et resonnants, sur un fond de gouttes lointaines
n = 3 * F; x = [0.35 * v for v in band([random.gauss(0, 1) for _ in range(n)], 900, 7000)]
for _ in range(900):
    at = random.randrange(n); f = random.uniform(350, 2600); g = random.random() ** 3 * 1.6; d = random.uniform(0.003, 0.014)
    for k in range(int(5 * d * F)):
        x[(at + k) % n] += g * math.exp(-k / (d * F)) * math.sin(2 * math.pi * f * k / F)
save('pluie-toit.wav', x)

# Eau sous les pneus. De dehors : bruit large, au-dessus de 1 kHz surtout (Rathe, cite par le rapport LR601 du TRL), mais
# qui baisse vite dans l'aigu ; estimation de la pente. 13 s, et rien de regulier dedans : la boucle ne s'entend pas.
# De l'habitacle : la caisse arrete l'aigu (estimation : -12 dB par octave au-dessus de 500 Hz).
rng = np.random.default_rng(7); n = 13 * F; fr = np.fft.rfftfreq(n, 1 / F)

def souffle(pente):
    """bruit dont la hauteur de chaque frequence est donnee ; periodique, donc en boucle parfaite"""
    S = (rng.normal(size=len(fr)) + 1j * rng.normal(size=len(fr))) * pente(np.maximum(fr, 1.0))
    x = np.fft.irfft(S, n); return x / np.sqrt((x ** 2).mean())

def lent(lo, hi, force):
    """variation lente et irreguliere du volume, autour de 1"""
    return np.exp(force * souffle(lambda f: ((f > lo) & (f < hi)) / np.sqrt(f)))

def coupe(x, f0, ordre):
    return np.fft.irfft(np.fft.rfft(x) / np.sqrt(1 + (fr / f0) ** (2 * ordre)), n)

grave = lambda f: 1 / np.sqrt(1 + (110 / f) ** 4)
def eau():
    x = 0.9 * souffle(lambda f: grave(f) / (1 + (f / 420) ** 2)) * lent(.1, 2.5, .22)               # masse d'eau ecrasee
    x += 1.0 * souffle(lambda f: grave(f / 3) / (1 + (f / 1500) ** 2)) * lent(.2, 6, .20)           # nappe projetee
    return x + 0.30 * souffle(lambda f: grave(f / 8) / (1 + (f / 3200) ** 3)) * lent(.5, 11, .35)   # gouttelettes

x = eau()
save('pneu-eau.wav', x.tolist())
save('pneu-eau-dedans.wav', coupe(x, 500, 2).tolist())

# Une roue dans une flaque : un coup sourd, puis l'eau qui retombe contre le passage de roue
n = int(.55 * F); t = np.arange(n) / F; fr = np.fft.rfftfreq(n, 1 / F)
x = 1.0 * np.sin(2 * np.pi * (62 * t + 1.4 * (1 - np.exp(-t / .03)))) * np.exp(-t / .055)
x += .55 * souffle(lambda f: grave(f) / (1 + (f / 330) ** 2)) * np.exp(-t / .075)
x += .16 * souffle(lambda f: grave(f / 3) / (1 + (f / 900) ** 2)) * (1 - np.exp(-t / .03)) * np.exp(-t / .15)
save('choc-eau.wav', (x * np.minimum(1, t / .004) * np.minimum(1, (t[-1] - t) / .05)).tolist())
