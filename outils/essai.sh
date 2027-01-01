#!/bin/bash
# Lance une course avec un faux volant, sur un ecran virtuel de 1600x900.
# Usage : outils/essai.sh [reglage=valeur ...]   (reglages : config/launcher.xml, par ex. laps=3)
# Ensuite :
#   echo "-1 1 1 0 -1" > /tmp/axes      plein gaz. Accelerateur, frein, embrayage (relache 1, enfonce -1),
#                                       volant (-1 a 1), frein a main (repos -1, tire 1)
#   echo 5 > /tmp/btn                   bouton du volant enfonce ; -1 : aucun
#   DISPLAY=:61 xdotool key i           touche du clavier
#   DISPLAY=:61 import -window root vue.png
#   outils/telemetrie.py                ce que la voiture a fait
# Journal du jeu : .travail/jeu.txt
R=$(cd "$(dirname "$0")/.." && pwd); T=${TRAVAIL:-$R/.travail}
export LANG=fr_FR.UTF-8 HOME=$T/reglages DISPLAY=:61 LIBGL_ALWAYS_SOFTWARE=1 SDL_AUDIODRIVER=disk SDL_DISKAUDIOFILE=$T/son.raw
mkdir -p "$HOME"
xdotool getmouselocation >/dev/null 2>&1 || { rm -f /tmp/.X11-unix/X61 /tmp/.X61-lock; setsid Xvfb :61 -screen 0 1600x900x24 >/dev/null 2>&1 & sleep 2; }
pkill -f "startrace launche[r]"; sleep 1
echo "1 1 1 0 -1" > /tmp/axes; echo -1 > /tmp/btn
cd "$T/jeu"
C=$HOME/.opensimracing/config
[ -f $C/launcher.xml ] || ./games/opensimracing --prepare > "$T/launcher.txt" 2>&1
python3 "$R/outils/reglages.py" "$HOME/.opensimracing" --volant "$@" || exit 1
./games/opensimracing --prepare > "$T/launcher.txt" 2>&1 || { tail "$T/launcher.txt"; exit 1; }
LD_PRELOAD=$T/faux-volant.so setsid ./games/opensimracing-game --startrace launcher --oneshot > "$T/jeu.txt" 2>&1 &
for i in $(seq 90); do sleep 1; grep -q "PRE RACE PAUSE\|now in RACE state" "$T/jeu.txt" && break; done
sleep 4; xdotool key Return; sleep 3
