#!/usr/bin/env python3
"""Fabrique les sons de la pluie et de l'eau sous les pneus, en boucle : habillage/data/data/sound/.
Tout est calcule (aucun enregistrement) : gouttes qui frappent une tole, et souffle de l'eau chassee par le pneu."""
import math, os, random, struct, wave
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

# Eau sous les pneus : souffle large, plus fort dans l'aigu, un peu irregulier
n = 2 * F; noise = [random.gauss(0, 1) for _ in range(n)]
hi = band(noise, 1800, 9000); lo = band(noise, 250, 1400)
x = [(h * 1.0 + 0.8 * l) * (1 + 0.16 * math.sin(2 * math.pi * 7 * k / n) + 0.10 * math.sin(2 * math.pi * 17 * k / n + 1))
     for k, (h, l) in enumerate(zip(hi, lo))]
save('pneu-eau.wav', x)
