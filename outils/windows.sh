#!/bin/bash
# Compile le jeu pour Windows et fait l'archive a donner au joueur (Ubuntu 24.04, 10 a 20 minutes).
# Usage : outils/windows.sh        Resultat : .travail/OpenSimRacing-Windows.zip
# Les bibliotheques deja compilees viennent de la branche "bibliotheques-windows" du depot.
set -e
R=$(cd "$(dirname "$0")/.." && pwd); T=${TRAVAIL:-$R/.travail}; mkdir -p "$T"; cd "$R"
[ -f speed-dreams-data/CMakeLists.txt ] || git submodule update --init --depth 1
if ! command -v i686-w64-mingw32-g++-posix >/dev/null || [ ! -f /usr/i686-w64-mingw32/lib/libz.a ] || ! command -v cmake >/dev/null; then
    S=$([ "$(id -u)" = 0 ] || echo sudo)
    $S apt-get update -qq
    $S env DEBIAN_FRONTEND=noninteractive apt-get install -y -qq --no-install-recommends cmake make g++ pkg-config \
        g++-mingw-w64-i686-posix libz-mingw-w64-dev python3 zip unzip xz-utils >/dev/null
fi
export BIBLIOTHEQUES=/tmp/bibliotheques-windows PKG_CONFIG_LIBDIR=/none
if [ ! -f $BIBLIOTHEQUES/complet ]; then
    rm -rf "$T/bib" $BIBLIOTHEQUES
    git clone -q --depth 1 -b bibliotheques-windows "${DEPOT:-https://github.com/CaptainGrosCHEH/OpenSimRacing}" "$T/bib"
    mkdir -p $BIBLIOTHEQUES; tar xJf "$T/bib/bibliotheques.tar.xz" -C $BIBLIOTHEQUES
    grep -rlI "@BIBLIOTHEQUES@" $BIBLIOTHEQUES/lib | xargs -r sed -i "s|@BIBLIOTHEQUES@|$BIBLIOTHEQUES|g"
    rm -rf "$T/bib"; touch $BIBLIOTHEQUES/complet
fi
B=$BIBLIOTHEQUES
G=$(dirname "$(i686-w64-mingw32-g++-posix -print-file-name=libstdc++-6.dll)")
# The game changed its name: a former configuration is not valid any more.
grep -qs "speed-dreams-2" "$T/windows/CMakeCache.txt" && rm -rf "$T/windows" "$T/paquet"
[ -f "$T/windows/CMakeCache.txt" ] || cmake -S . -B "$T/windows" -DCMAKE_BUILD_TYPE=Release -DOPTION_TRACKEDITOR=OFF \
    -Dlibstdcxx_path="$G/libstdc++-6.dll" -Dlibgcc_path="$G/libgcc_s_dw2-1.dll" \
    -Dlibwinpthread_path=/usr/i686-w64-mingw32/lib/libwinpthread-1.dll \
    -DCMAKE_CXX_FLAGS=-DUTF8PROC_STATIC -DZLIB_LIBRARY=/usr/i686-w64-mingw32/lib/libz.a \
    "-Dminizip_LIBRARIES=$B/lib/libminizip.a;/usr/i686-w64-mingw32/lib/libz.a" \
    -DOPTION_CUSTOM_3RDPARTY=ON -DCMAKE_PREFIX_PATH=$B -DCMAKE_TOOLCHAIN_FILE="$R/outils/windows.cmake" \
    "-DCMAKE_CXX_STANDARD_LIBRARIES=-L$B/lib -lfreetype -lws2_32 -lwldap32 -lcrypt32 -lbcrypt -liphlpapi -lkernel32 -luser32 -lgdi32 -lwinspool -lshell32 -lole32 -loleaut32 -luuid -lcomdlg32 -ladvapi32 -lplibul -lwinmm" \
    > "$T/cmake-windows.txt" 2>&1 || { tail -30 "$T/cmake-windows.txt"; rm -f "$T/windows/CMakeCache.txt"; exit 1; }
cmake --build "$T/windows" -j"$(nproc)" > "$T/compilation-windows.txt" 2>&1 \
    || { grep -E "error|undefined|\*\*\*" "$T/compilation-windows.txt" | head -30; exit 1; }

P=$T/paquet/OpenSimRacing; rm -rf "$T/paquet"
cmake --install "$T/windows" --prefix "$P" > /dev/null
rm -rf "$P/include" "$P/lib/cmake"; find "$P" -name '*.dll.a' -delete
cp $B/bin/libosg{Sim,Terrain,Volume}.dll $B/bin/SDL2.dll "$P/bin/"
find "$P" \( -name '*.dll' -o -name '*.exe' \) -exec i686-w64-mingw32-strip {} +
cp ci/LISEZMOI.txt LICENSE "$P/"
cp src/launcher/imgui/LICENSE.txt "$P/LICENSE-imgui.txt"
cp src/modules/sound/snddefault/firing-order/LICENSE "$P/LICENSE-firing-order.txt"
printf '@echo off\r\ncd /d "%%~dp0"\r\nstart "" "bin\\opensimracing.exe"\r\n' > "$P/Lancer OpenSimRacing.bat"
python3 ci/check-dlls.py "$P" | tail -4
python3 outils/verifier-symboles.py "$P"
(cd "$T/paquet" && rm -f ../OpenSimRacing-Windows.zip && zip -qr9 ../OpenSimRacing-Windows.zip OpenSimRacing)
ls -la "$T/OpenSimRacing-Windows.zip"
