#!/bin/bash
# Refait la Frelon WRC (une demi-heure) : carrosserie, peintures, roues, freins, volant, habitacle, feux, son. Demande Blender (pip install bpy), scipy, scikit-image, opencv, la police Inter.
# Usage, depuis la racine du depot : contenu/outils/frelon/fabriquer.sh /tmp/frelon      Carrosserie de depart : depart.acc, Xavier Bertaux, Speed Dreams.
set -e
export DEPOT=$PWD; F=$DEPOT/contenu/outils/frelon; V=$DEPOT/contenu/cars/models/wrc-frelon; mkdir -p "$1/sortie" "$V"; cd "$1"
python3 $F/corps.py; python3 $F/details.py; python3 $F/peinture.py sortie/; python3 $F/exterieur.py sortie/      # caisse aux cotes, ouvertures et pieces, peintures, vitres et feux
python3 $F/roue.py sortie/; python3 $F/freins_wrc.py sortie/; python3 $F/volant_wrc.py sortie/
python3 $F/equipement_wrc.py sortie/                                                                             # feux et essuie-glaces
python3 $F/habitacle_wrc.py sortie/; python3 $F/lumiere.py sortie/; python3 $F/fin_hab_wrc.py sortie/ 2; python3 $F/assemble.py sortie/
cd "$DEPOT"; python3 contenu/outils/wrc.py; python3 $F/son_wrc.py; python3 contenu/outils/banc/son.py wrc-frelon /tmp; python3 $F/equipage.py "$1/sortie/"
cp "$1"/sortie/* "$V/"; cp contenu/cars/models/sc-boxer-rs/shadow.png "$V/"; python3 $F/apercu.py "$V" "$V/" -p base bleu rouge    # images du launcher
# version terre : variante, seulement ce qui change
T=$DEPOT/contenu/variantes/wrc-frelon-terre; mkdir -p "$1/terre"; cd "$1"; python3 $F/roue.py terre/ terre; python3 $F/freins_wrc.py terre/ terre; python3 $F/peinture.py terre/ terre -o; cp terre/* "$T/"
M=$(mktemp -d); cp -r "$V" "$M/"; cmake -DVARIANTS_DIR="$DEPOT/contenu/variantes" -DMODELS_DIR="$M" -P "$DEPOT/contenu/variantes/installer.cmake" || true; python3 $F/apercu.py "$M/wrc-frelon-terre" "$T/" -p base bleu rouge
