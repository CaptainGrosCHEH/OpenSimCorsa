#!/bin/bash
# Les 6 vues de la touche E (pilote, sans volant, capot, pare-chocs, derriere, plus loin) en 1920x1080, a l'arret, sur une planche.
# Usage : contenu/outils/banc/vues.sh voiture categorie image.png [reglages...]     time=1 jour, 5 nuit ; rain=0 a 3
# La premiere vue est celle du dernier essai : l'ordre change, pas le contenu. Pour voir le feu de brouillard : rain=2.
R=$(cd "$(dirname "$0")/../../.." && pwd); T=${TRAVAIL:-$R/.travail}; C=$1; K=$2; O=$3; shift 3; export DISPLAY=:61
E=$T/reglages/.opensimracing/config/screen.xml; D=$(mktemp -d); cp "$E" "$D/screen.xml"
pkill Xvfb; sleep 1; rm -f /tmp/.X11-unix/X61 /tmp/.X61-lock; setsid Xvfb :61 -screen 0 1920x1080x24 >/dev/null 2>&1 & sleep 2
sed -i 's/\(name="window width" val="\)[0-9]*/\11920/;s/\(name="window height" val="\)[0-9]*/\11080/' "$E"
"$R/outils/essai.sh" car="$C" number=0 laps=5 practice=0 qualif=0 track=jarama "classes=$K=50;" start=0 "$@"
for i in 1 2 3 4 5 6; do xdotool key e; sleep 4; import -window root "$D/$i.png"; done
pkill -f "startrace launche[r]"; cp "$D/screen.xml" "$E"; pkill Xvfb
montage "$D"/[1-6].png -tile 2x -resize 960x -geometry +3+3 "$O"; echo "$O ; images entieres : $D"
