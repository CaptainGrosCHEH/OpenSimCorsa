#!/bin/bash
# Lance le paquet sous Wine : menu du jeu, puis une course sans affichage.
set -o pipefail
sudo dpkg --add-architecture i386
sudo apt-get update -qq
sudo apt-get install -y -qq --no-install-recommends wine wine32:i386 xvfb xauth imagemagick \
    libgl1-mesa-dri:i386 libgl1:i386 libglx-mesa0:i386 >/dev/null
export WINEARCH=win32 WINEPREFIX=/tmp/wine WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="
export DISPLAY=:9 LIBGL_ALWAYS_SOFTWARE=1
Xvfb :9 -screen 0 1280x800x24 >/dev/null 2>&1 &
sleep 2
timeout 180 wineboot -i >/dev/null 2>&1
cd dist/OpenSimRacing || exit 1

echo "=== Version"
timeout 120 wine bin/opensimracing-game.exe --version 2>&1 | tail -3

echo "=== Menu"
timeout 90 wine bin/opensimracing-game.exe > /tmp/menu.txt 2>&1 &
sleep 60
import -window root ../../logs/menu.png
if pgrep -f opensimracing-game.exe >/dev/null; then echo "Le jeu tourne toujours apres 60 s"; alive=1; fi
wait %2
tail -c 6000 /tmp/menu.txt
wineserver -k

echo "=== Course sans affichage"
timeout 300 wine bin/opensimracing-game.exe --startrace quickrace --textonly 2>&1 | tail -c 6000
[ -n "$alive" ] || { echo "ECHEC : le jeu s'est arrete"; exit 1; }
