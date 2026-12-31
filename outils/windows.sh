#!/bin/bash
# Compile le jeu pour Windows et fait l'archive a donner au joueur (Ubuntu 24.04, 10 a 20 minutes).
# Usage : outils/windows.sh        Resultat : .travail/OpenSimCorsa-Windows.zip
# Les bibliotheques deja compilees viennent de la branche "bibliotheques-windows" du depot.
set -e
R=$(cd "$(dirname "$0")/.." && pwd); T=${TRAVAIL:-$R/.travail}; mkdir -p "$T"; cd "$R"
[ -f speed-dreams-data/CMakeLists.txt ] || git submodule update --init --depth 1
if ! command -v i686-w64-mingw32-g++-posix >/dev/null || ! command -v cmake >/dev/null; then
    S=$([ "$(id -u)" = 0 ] || echo sudo)
    $S apt-get update -qq
    $S env DEBIAN_FRONTEND=noninteractive apt-get install -y -qq --no-install-recommends cmake make g++ pkg-config \
        g++-mingw-w64-i686-posix python3 zip unzip xz-utils >/dev/null
fi
export BIBLIOTHEQUES=/tmp/bibliotheques-windows PKG_CONFIG_LIBDIR=/none
if [ ! -f $BIBLIOTHEQUES/complet ]; then
    rm -rf "$T/bib" $BIBLIOTHEQUES
    git clone -q --depth 1 -b bibliotheques-windows "${DEPOT:-https://github.com/CaptainGrosCHEH/OpenSimCorsa}" "$T/bib"
    mkdir -p $BIBLIOTHEQUES; tar xJf "$T/bib/bibliotheques.tar.xz" -C $BIBLIOTHEQUES
    grep -rlI "@BIBLIOTHEQUES@" $BIBLIOTHEQUES/lib | xargs -r sed -i "s|@BIBLIOTHEQUES@|$BIBLIOTHEQUES|g"
    rm -rf "$T/bib"; touch $BIBLIOTHEQUES/complet
fi
B=$BIBLIOTHEQUES
[ -f "$T/windows/CMakeCache.txt" ] || cmake -S . -B "$T/windows" -DCMAKE_BUILD_TYPE=Release -DOPTION_TRACKEDITOR=OFF \
    -DOPTION_CUSTOM_3RDPARTY=ON -DCMAKE_PREFIX_PATH=$B -DCMAKE_TOOLCHAIN_FILE="$R/outils/windows.cmake" \
    "-DCMAKE_CXX_STANDARD_LIBRARIES=-L$B/lib -lfreetype -lws2_32 -lwldap32 -lcrypt32 -lbcrypt -liphlpapi -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32 -lplibul -lwinmm" \
    > "$T/cmake-windows.txt" 2>&1 || { tail -30 "$T/cmake-windows.txt"; exit 1; }
cmake --build "$T/windows" -j"$(nproc)" > "$T/compilation-windows.txt" 2>&1 \
    || { grep -E "error|undefined|\*\*\*" "$T/compilation-windows.txt" | head -30; exit 1; }

P=$T/paquet/OpenSimCorsa; rm -rf "$T/paquet"
cmake --install "$T/windows" --prefix "$P" > /dev/null
rm -rf "$P/include"; find "$P" -name '*.dll.a' -delete
cp $B/bin/libosg{Sim,Terrain,Volume}.dll $B/bin/SDL2.dll "$P/bin/"
find "$P" \( -name '*.dll' -o -name '*.exe' \) -exec i686-w64-mingw32-strip {} +
cp ci/LISEZMOI.txt LICENSE "$P/"
cp src/launcher/imgui/LICENSE.txt "$P/LICENSE-imgui.txt"
cp src/modules/sound/snddefault/firing-order/LICENSE "$P/LICENSE-firing-order.txt"
printf '@echo off\r\ncd /d "%%~dp0"\r\nstart "" "bin\\opensimcorsa.exe"\r\n' > "$P/Lancer OpenSimCorsa.bat"
python3 ci/check-dlls.py "$P" | tail -4
python3 outils/verifier-symboles.py "$P"
(cd "$T/paquet" && rm -f ../OpenSimCorsa-Windows.zip && zip -qr9 ../OpenSimCorsa-Windows.zip OpenSimCorsa)
ls -la "$T/OpenSimCorsa-Windows.zip"
