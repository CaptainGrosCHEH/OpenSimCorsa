#!/bin/bash
# Donne a une voiture son propre fichier de son, a partir d'un moteur de la bibliotheque.
# Usage : outils/son-voiture.sh                                      liste des moteurs
#         outils/son-voiture.sh "Challenge V8" "Cavallo 360" > contenu/cars/models/<voiture>/son.xml
# Le fichier est ensuite independant : le changer ne touche aucune autre voiture.
R=$(cd "$(dirname "$0")/.." && pwd); T=${TRAVAIL:-$R/.travail}; mkdir -p "$T"
S=$R/src/modules/sound/snddefault
if [ ! -x "$T/son-voiture" ] || [ -n "$(find "$S/EngineFile.h" "$S/firing-order" "$R/outils/son-voiture.cpp" -newer "$T/son-voiture")" ]; then
    g++ -std=c++17 -O1 -w -I"$S" "$R/outils/son-voiture.cpp" -o "$T/son-voiture" -lpthread || exit 1
fi
"$T/son-voiture" "$@"
