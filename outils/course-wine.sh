#!/bin/bash
# Lance le vrai programme Windows 64 bits ici, avec Wine : course entre robots, sans affichage.
# Usage : outils/course-wine.sh [reglage=valeur ...]     (apres outils/windows.sh ; memes reglages que course-ia.sh)
# VUE=1 : avec l'image, sur l'ecran DISPLAY. PAQUET : dossier du jeu, si ce n'est pas celui de outils/windows.sh.
# Wine n'est pas Windows : pilote de la carte graphique, volant et retour de force ne s'essaient que chez Sebastien.
R=$(cd "$(dirname "$0")/.." && pwd); T=${TRAVAIL:-$R/.travail}; P=${PAQUET:-$T/paquet/OpenSimRacing}
command -v wine >/dev/null || { apt-get update -qq; DEBIAN_FRONTEND=noninteractive apt-get install -y -qq --no-install-recommends wine wine64 >/dev/null; }
export WINEPREFIX=$T/wine WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml=" LIBGL_ALWAYS_SOFTWARE=1
[ -n "$VUE" ] || export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy
cd "$P/bin" || exit 1
reglages() { find -L "$WINEPREFIX/drive_c/users" -maxdepth 4 -name OpenSimRacing.settings | head -1; }
[ -n "$(reglages)" ] || { wineboot -i >/dev/null 2>&1; wine ./opensimracing.exe --prepare > "$T/wine.txt" 2>&1; }
S=$(reglages); python3 "$R/outils/reglages.py" "$S" "$@" || exit 1
wine ./opensimracing.exe --prepare > "$T/wine.txt" 2>&1 || { tail -3 "$T/wine.txt"; exit 1; }
rm -rf "$S/results"
timeout "${DUREE:-300}" wine ./opensimracing-game.exe --startrace launcher $([ -n "$VUE" ] || echo --textonly) --oneshot > "$T/wine.txt" 2>&1
echo "code $? (0 : terminee, 124 : trop longue) ; journal : $T/wine.txt"
python3 "$R/outils/resultats.py" "$S"
