#!/bin/bash
# Compile et installe le jeu pour les essais, sur Ubuntu 24.04 (la premiere fois : 10 a 20 minutes).
# Usage : outils/preparer.sh
# Resultat : .travail/jeu (jeu installe). A relancer apres chaque modification, contenu compris.
set -e
R=$(cd "$(dirname "$0")/.." && pwd); T=${TRAVAIL:-$R/.travail}; mkdir -p "$T"; cd "$R"
[ -f speed-dreams-data/CMakeLists.txt ] || git submodule update --init --depth 1
if ! dpkg -s libopenscenegraph-dev libplib-dev xdotool xvfb >/dev/null 2>&1; then
    S=$([ "$(id -u)" = 0 ] || echo sudo)
    $S apt-get update -qq
    $S env DEBIAN_FRONTEND=noninteractive apt-get install -y -qq --no-install-recommends cmake make g++ pkg-config \
        libopenscenegraph-dev libsdl2-dev libsdl2-mixer-dev libsdl2-ttf-dev libopenal-dev libplib-dev \
        libenet-dev libexpat1-dev libcurl4-gnutls-dev libcjson-dev libminizip-dev librhash-dev libutf8proc-dev \
        libjpeg-dev libpng-dev libvorbis-dev libglm-dev zlib1g-dev \
        xvfb xdotool imagemagick libgl1-mesa-dri python3 python3-pil zip xz-utils >/dev/null
fi
# The game changed its name: a former configuration is not valid any more.
grep -qs "speed-dreams-2" "$T/linux/CMakeCache.txt" && rm -rf "$T/linux" "$T/jeu"
[ -f "$T/linux/CMakeCache.txt" ] || cmake -S . -B "$T/linux" -DCMAKE_BUILD_TYPE=RelWithDebInfo \
    -DCMAKE_INSTALL_PREFIX="$T/jeu" -DOPTION_TRACKEDITOR=OFF > "$T/cmake.txt" 2>&1 || { tail -30 "$T/cmake.txt"; rm -f "$T/linux/CMakeCache.txt"; exit 1; }
cmake --build "$T/linux" -j"$(nproc)" > "$T/compilation.txt" 2>&1 || { grep -E "error|\*\*\*" "$T/compilation.txt" | head -30; exit 1; }
cmake --install "$T/linux" > /dev/null
gcc -shared -fPIC -o "$T/faux-volant.so" outils/faux-volant.c
echo "Pret : $T/jeu"
