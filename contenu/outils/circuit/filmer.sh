#!/bin/bash
# Filme le jeu pendant un essai : la voiture suivie est un robot. Il faut ffmpeg et imagemagick.
# Usage : filmer.sh SORTIE SECONDES TOUCHE [reglages de outils/essai.sh ...]   ; TOUCHE : F2 (pilote), F3 (poursuite), F9 (television), F10 (vue du ciel)
# Exemple : contenu/outils/circuit/filmer.sh /tmp/nuit 60 F10 track=magny-cours time=5 number=4
# Ecrit SORTIE.mp4 et SORTIE.png (une image toutes les deux secondes, en planche).
R=$(cd "$(dirname "$0")/../../.." && pwd); S=$1; D=$2; K=$3; shift 3; export DISPLAY=${ECRAN:-:61}
"$R/outils/essai.sh" laps=3 "$@" 2>&1 | tail -2; sleep 3
xdotool key i; xdotool key Prior; sleep .5; xdotool key "$K"; sleep .5; xdotool key 8    # sans telemetrie ; voiture precedente ; vue ; sans affichages
ffmpeg -v error -y -f x11grab -framerate 4 -video_size 1024x600 -i "$DISPLAY+288,150" -t "$D" -q:v 2 "$S.mp4"
T=$(mktemp -d); ffmpeg -v error -i "$S.mp4" -vf fps=1/2 "$T/%04d.png"; montage "$T"/*.png -tile 5x -geometry 410x240+2+2 "$S.png"; rm -rf "$T"
