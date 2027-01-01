#!/bin/bash
# Fabrique le banc d'essai : une copie du jeu, a part, avec un pilote qui suit un programme de mesure. 10 a 20 minutes la premiere fois.
# Usage, depuis la racine du depot : contenu/outils/banc/preparer.sh [dossier]     (/tmp/banc par defaut)
# Le jeu et le depot ne changent pas : le correctif banc.patch n'est applique qu'a la copie.
set -e
R=$(cd "$(dirname "$0")/../../.." && pwd); D=${1:-/tmp/banc}; mkdir -p "$D"
tar -C "$R" --exclude=./.git --exclude=./.travail -cf - . | tar -C "$D" -xf -
(cd "$D" && patch -p1 -s < contenu/outils/banc/banc.patch)
TRAVAIL=$D/.travail "$D/outils/preparer.sh"
P=$D/.travail/jeu/share/games/opensimracing/tracks/circuit/essai-long; mkdir -p "$P"; cp "$R/contenu/outils/banc/essai-long.xml" "$P/"
echo "Banc pret : $D"
