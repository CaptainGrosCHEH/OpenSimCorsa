# Reduit les images de la Boxer a la taille qui suffit a l'ecran : elles sont decompressees dans la carte graphique (4096x4096 = 85 Mo, 2048 = 21 Mo).
# Usage : alleger.py dossier. Ne fait que reduire : on peut le relancer. Calcule : 543 Mo par voiture avant, 199 apres.
import sys, os, glob
from PIL import Image
D = sys.argv[1]
TAILLE = {
    # restent en 2048 : lues de pres (volant, cadran) ou carbone a trame fine (details)
    'sc-boxer-rs': 2048, 'sc-boxer-rs-orange': 2048, 'sc-boxer-rs-blanc': 2048, 'habitacle': 2048, 'habitacle-relief': 2048,
    'habitacle-brillance': 1024, 'plastiques': 1024, 'plastiques-relief': 512, 'plastiques-brillance': 512,
    'details-relief': 1024, 'details-brillance': 1024, 'frein': 1024,
    'roue-floue': 1024, 'roue-floue-orange': 1024, 'roue-floue-blanc': 1024, 'wheel3d': 1024, 'wheel3d-orange': 1024, 'wheel3d-blanc': 1024}
for n, t in TAILLE.items():
    f = os.path.join(D, n + '.png')
    if not os.path.exists(f): continue
    i = Image.open(f)
    if i.width <= t: continue
    # couche par couche : sinon la couleur sous les zones transparentes devient noire
    Image.merge(i.mode, [c.resize((t, t), Image.BOX) for c in i.split()]).save(f, optimize=True)
