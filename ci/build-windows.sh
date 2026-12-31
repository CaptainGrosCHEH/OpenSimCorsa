#!/bin/bash
# Compile le jeu pour Windows 32 bits, dans un conteneur ubuntu:22.04.
# /src : le depot avec ses sous-modules. Resultat : /src/dist/OpenSimRacing
set -eo pipefail
export DEBIAN_FRONTEND=noninteractive
apt-get update -qq
apt-get install -y -qq --no-install-recommends cmake make g++ git ca-certificates curl \
    mingw-w64 python3 file unzip bzip2 xz-utils patch pkg-config >/dev/null
# std::mutex demande le modele de threads POSIX.
for t in gcc g++; do
    update-alternatives --set i686-w64-mingw32-$t /usr/bin/i686-w64-mingw32-$t-posix
done
git config --global --add safe.directory '*'

deps=/src/deps/3rdParty
if [ ! -f $deps/complete ]; then
    echo "=== Bibliotheques tierces"
    # Un chemin court est exige par OpenSceneGraph.
    cmake -S /src/packaging/3rdParty-devel -B /b \
        -DCMAKE_TOOLCHAIN_FILE=/src/packaging/3rdParty-devel/i686-w64-mingw32.cmake
    # Pas de parallelisme entre projets, pour des erreurs lisibles.
    MAKEFLAGS=-j$(nproc) make -C /b
    mkdir -p /src/deps
    rm -rf $deps
    cp -a /b/3rdParty $deps
    touch $deps/complete
fi

echo "=== Jeu"
cmake -S /src -B /g -DCMAKE_BUILD_TYPE=Release -DOPTION_TRACKEDITOR=OFF \
    -DCMAKE_FIND_ROOT_PATH=$deps \
    -DCMAKE_TOOLCHAIN_FILE=/src/packaging/3rdParty-devel/i686-w64-mingw32.cmake
cmake --build /g -j$(nproc)

echo "=== Paquet"
out=/src/dist/OpenSimRacing
rm -rf /src/dist
cmake --install /g --prefix $out >/dev/null
rm -rf $out/include
# Requises par le greffon osgdb_ive, mais oubliees par l'installation.
cp $deps/bin/libosg{Sim,Terrain,Volume}.dll $out/bin/
find $out -name '*.dll.a' -delete
find $out \( -name '*.dll' -o -name '*.exe' \) -exec i686-w64-mingw32-strip --strip-unneeded {} + || true
cp /src/ci/LISEZMOI.txt /src/LICENSE $out/
cp /src/src/launcher/imgui/LICENSE.txt $out/LICENSE-imgui.txt
printf '@echo off\r\ncd /d "%%~dp0"\r\nstart "" "bin\\opensimracing.exe"\r\n' > "$out/Lancer OpenSimRacing.bat"
python3 /src/ci/check-dlls.py $out
