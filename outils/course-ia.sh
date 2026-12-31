#!/bin/bash
# Course entre robots, sans affichage : verifie une voiture, un circuit ou la physique.
# Usage : outils/course-ia.sh [reglage=valeur ...]
#   ex.  : outils/course-ia.sh laps=3 track=jarama car=sc-cavallo-360
# Duree maximale : DUREE (300 s par defaut).
R=$(cd "$(dirname "$0")/.." && pwd); T=${TRAVAIL:-$R/.travail}
export HOME=$T/reglages-ia SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy
mkdir -p "$HOME"; cd "$T/jeu"
[ -f "$HOME/.opensimracing/config/launcher.xml" ] || ./games/opensimracing --prepare > "$T/launcher.txt" 2>&1
python3 "$R/outils/reglages.py" "$HOME/.opensimracing" "$@" || exit 1
./games/opensimracing --prepare > "$T/launcher.txt" 2>&1 || { tail "$T/launcher.txt"; exit 1; }
rm -rf "$HOME/.opensimracing/results"
timeout "${DUREE:-300}" ./games/opensimracing-game --startrace launcher --textonly --oneshot > "$T/course.txt" 2>&1
echo "code $? (0 : terminee, 124 : trop longue) ; journal : $T/course.txt"
python3 "$R/outils/resultats.py" "$HOME/.opensimracing"
