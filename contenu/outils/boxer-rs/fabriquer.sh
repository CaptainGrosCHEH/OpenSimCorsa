#!/bin/bash
# Refait la Boxer RS (une demi-heure) : carrosserie, roues, cockpit, instruments. Demande Blender (pip install bpy), scipy, scikit-image, opencv.
# Usage, depuis la racine du depot : contenu/outils/boxer-rs/fabriquer.sh /tmp/boxer
set -e
export DEPOT=$PWD; mkdir -p "$1/src" "$1/sortie"; cp contenu/outils/boxer-rs/*.py "$1/"; cp contenu/outils/boxer-rs/depart.acc "$1/src/sc-boxer-rs.acc"; cp contenu/cars/models/sc-boxer-rs/sc-boxer-rs.xml "$1/src/"
cd "$1"
python3 roue.py sortie/; python3 freins.py sortie/; python3 volant.py sortie/   # roues, freins, volant
python3 corps.py; python3 final.py                          # caisse lissee, puis ouvertures, phares, feux, ombres
python3 habitacle.py sortie/; python3 cuire_hab.py sortie/ 96; python3 fin_hab.py sortie/   # cockpit et sa lumiere
python3 peindre.py sortie/; python3 matieres.py sortie/; python3 instruments.py sortie/cockpit.xml; python3 assemble.py sortie/ hab.pkl
python3 retouches.py sortie/; python3 equipement.py sortie/ "$DEPOT/contenu/outils/boxer-rs/equipement.json"   # corrections ; feux, glaces, balais, nuit
cp sortie/* "$DEPOT/contenu/cars/models/sc-boxer-rs/"
python3 alleger.py "$DEPOT/contenu/cars/models/sc-boxer-rs/"   # images a la taille utile
cd "$DEPOT"; python3 contenu/outils/voitures.py   # met les feux et les balais dans le fichier de la voiture
