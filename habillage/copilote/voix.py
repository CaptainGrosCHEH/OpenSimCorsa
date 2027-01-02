#!/usr/bin/env python3
# Fabrique la voix du copilote, mot par mot : habillage/data/data/sound/copilote/*.wav
# Voix : SVOX Pico, francais (licence Apache 2.0). Paquet : libttspico-utils. Puis un filtre d'intercom : 250 a 3600 Hz.
# Chaque morceau dit ce qu'annonce le jeu (copilot.cpp). Changer ici et relancer, jamais les .wav.
import os, subprocess, tempfile
import numpy as np, wave
ICI = os.path.dirname(os.path.abspath(__file__)); SORTIE = os.path.join(ICI, '..', 'data', 'data', 'sound', 'copilote')
MOTS = {'epingle-gauche': 'Épingle gauche.', 'epingle-droite': 'Épingle droite.', 'long': 'Long.', 'se-referme': 'Se referme !', 's-ouvre': "S'ouvre.",
        'sur-bosse': 'Sur bosse.', 'bosse': 'Bosse.', 'saut': 'Saut !', 'et': 'Et,', 'ligne-droite': 'Longue ligne droite.', 'arrivee': 'Arrivée.'}
for n, mot in enumerate(('un', 'deux', 'trois', 'quatre', 'cinq', 'six'), 1):
    for cote in ('gauche', 'droite'): MOTS['%s-%d' % (cote, n)] = '%s %s.' % (cote.capitalize(), mot)
for d in (30, 40, 50, 60, 80, 100, 120, 150, 200, 250, 300, 400, 500): MOTS['d%d' % d] = '%d.' % d
os.makedirs(SORTIE, exist_ok=True)
with tempfile.TemporaryDirectory() as t:
    for nom, texte in MOTS.items():
        brut = os.path.join(t, 'a.wav'); subprocess.run(['pico2wave', '-l', 'fr-FR', '-w', brut, '<speed level="88"><pitch level="88">%s</pitch></speed>' % texte], check=True)
        w = wave.open(brut); sr = w.getframerate(); x = np.frombuffer(w.readframes(w.getnframes()), '<i2') / 32768.
        F = np.fft.rfft(x, len(x) + sr // 4); f = np.fft.rfftfreq(len(x) + sr // 4, 1 / sr)
        F *= 1 / (1 + (250 / np.maximum(f, 1)) ** 6) / (1 + (f / 3600) ** 8); x = np.fft.irfft(F)
        x = np.tanh(3.5 * x / abs(x).max()); v = np.nonzero(abs(x) > 0.015)[0]; x = x[max(0, v[0] - 200):v[-1] + 900]
        r = np.linspace(0, 1, 100); x[:100] *= r; x[-100:] *= r[::-1]; x *= 0.27 / np.sqrt((x ** 2).mean()); x = np.clip(x, -0.98, 0.98)
        o = wave.open(os.path.join(SORTIE, nom + '.wav'), 'wb'); o.setnchannels(1); o.setsampwidth(2); o.setframerate(sr); o.writeframes((x * 32767).astype('<i2').tobytes()); o.close()
print(len(MOTS), 'morceaux')
