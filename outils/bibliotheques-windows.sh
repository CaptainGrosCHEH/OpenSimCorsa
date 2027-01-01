#!/bin/bash
# Compile les bibliotheques Windows 64 bits du jeu, a partir des sources des paquets Ubuntu 24.04.
# Usage : outils/bibliotheques-windows.sh        (30 a 60 minutes, a refaire seulement si une version change)
# Resultat : /tmp/bibliotheques-windows-64, et .travail/bibliotheques-64.tar.xz pour la branche bibliotheques-windows.
# Chaque bibliotheque finie laisse un fichier dans $S/fait : relancer le script reprend ou il s'est arrete.
set -eo pipefail
R=$(cd "$(dirname "$0")/.." && pwd); T=${TRAVAIL:-$R/.travail}; mkdir -p "$T"
export BIBLIOTHEQUES=/tmp/bibliotheques-windows-64 PKG_CONFIG_LIBDIR=/none
P=$BIBLIOTHEQUES; S=${SOURCES:-/tmp/src64}; H=x86_64-w64-mingw32; J=-j$(nproc)
mkdir -p "$P"/{bin,include,lib} "$S/fait"; cd "$S"

if ! command -v $H-g++-posix >/dev/null || ! command -v nasm >/dev/null || ! command -v ninja >/dev/null; then
    apt-get update -qq
    DEBIAN_FRONTEND=noninteractive apt-get install -y -qq --no-install-recommends cmake make ninja-build nasm patch dpkg-dev \
        g++-mingw-w64-x86-64-posix libz-mingw-w64-dev xz-utils >/dev/null
fi
if [ ! -f fait/sources ]; then
    sed 's/Types: deb$/Types: deb-src/' /etc/apt/sources.list.d/ubuntu.sources > /etc/apt/sources.list.d/src.sources
    apt-get update -qq
    apt-get source -qq openscenegraph libsdl2 libsdl2-mixer libsdl2-ttf openal-soft plib curl enet expat freetype glm \
        libjpeg-turbo libogg libvorbis libpng1.6 cjson rhash utf8proc zlib
    # Retour de force : voir le fichier
    (cd libsdl2-2.*/ && patch -p1 < "$R/ci/sdl2-dinput-haptic.patch")
    touch fait/sources
fi

Z="-DZLIB_LIBRARY=/usr/$H/lib/libz.a -DZLIB_INCLUDE_DIR=/usr/$H/include"
# bib nom dossier [options cmake]
bib() {
    local n=$1 d; d=$(echo $2); shift 2
    [ -f "fait/$n" ] && return
    echo "== $n"; rm -rf "b-$n"
    { cmake -G Ninja -S "$d" -B "b-$n" -DCMAKE_TOOLCHAIN_FILE="$R/outils/windows.cmake" -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX="$P" -DCMAKE_PREFIX_PATH="$P" -DCMAKE_INSTALL_LIBDIR=lib -DBUILD_SHARED_LIBS=OFF $Z "$@" \
      && cmake --build "b-$n" $J && cmake --install "b-$n"; } > "j-$n.txt" 2>&1 || { tail -40 "j-$n.txt"; exit 1; }
    touch "fait/$n"
}
# archive nom fichiers.o : bibliotheque statique
archive() { rm -f "$P/lib/lib$1.a"; $H-ar crs "$P/lib/lib$1.a" "${@:2}"; }

bib jpeg 'libjpeg-turbo-2*' -DENABLE_SHARED=OFF -DWITH_JPEG8=ON -DCMAKE_INSTALL_LIBDIR="$P/lib"
bib ogg 'libogg-*' -DINSTALL_DOCS=OFF
bib vorbis 'libvorbis-*'
bib expat 'expat-2*/expat' -DEXPAT_SHARED_LIBS=OFF -DEXPAT_BUILD_TOOLS=OFF -DEXPAT_BUILD_EXAMPLES=OFF -DEXPAT_BUILD_TESTS=OFF
bib png 'libpng1.6-*' -DPNG_SHARED=OFF -DPNG_TESTS=OFF
bib freetype 'freetype-2*' -DFT_DISABLE_HARFBUZZ=ON -DFT_DISABLE_BROTLI=ON -DFT_DISABLE_PNG=ON -DFT_DISABLE_BZIP2=ON
bib cjson 'cjson-*' -DENABLE_CJSON_TEST=OFF -DENABLE_CJSON_UTILS=OFF -DBUILD_SHARED_LIBS=OFF
bib utf8proc 'utf8proc-*'
bib curl 'curl-8*' -DBUILD_CURL_EXE=OFF -DCURL_USE_SCHANNEL=ON -DCURL_USE_OPENSSL=OFF -DCURL_USE_LIBSSH2=OFF -DCURL_USE_LIBPSL=OFF -DCURL_ZLIB=OFF -DBUILD_TESTING=OFF
bib sdl2 'libsdl2-2.*' -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TEST=OFF
bib sdl2-ttf 'libsdl2-ttf-*' -DSDL2TTF_VENDORED=OFF -DSDL2TTF_SAMPLES=OFF -DSDL2TTF_HARFBUZZ=OFF
bib sdl2-mixer 'libsdl2-mixer-*' -DBUILD_SHARED_LIBS=ON -DSDL2MIXER_VENDORED=OFF -DSDL2MIXER_SAMPLES=OFF -DSDL2MIXER_DEPS_SHARED=OFF \
    -DSDL2MIXER_OPUS=OFF -DSDL2MIXER_MOD=OFF -DSDL2MIXER_MIDI=OFF -DSDL2MIXER_VORBIS=VORBISFILE -DSDL2MIXER_WAVPACK=OFF -DSDL2MIXER_MP3=OFF \
    "-DCMAKE_C_STANDARD_LIBRARIES=-L$P/lib -lvorbisfile -lvorbis -logg -lkernel32 -luser32"
bib openal 'openal-soft-*' -DLIBTYPE=SHARED -DALSOFT_UTILS=OFF -DALSOFT_EXAMPLES=OFF -DALSOFT_TESTS=OFF -DALSOFT_BACKEND_SDL2=OFF

if [ ! -f fait/petites ]; then
    echo "== enet, rhash, minizip, glm, plib"
    for n in enet:'enet-*' rhash:'rhash-*/librhash' minizip:'zlib-*/contrib/minizip'; do
        d=$(echo ${n#*:}); n=${n%%:*}; rm -rf "b-$n"; mkdir "b-$n"
        case $n in
            enet) F="callbacks compress host list packet peer protocol win32"; I="-I$d/include"; cp -r $d/include/enet "$P/include/" ;;
            rhash) F=$(cd $d; ls *.c | grep -v '^test_\|^plug_openssl' | sed 's/\.c//'); I="-DRHASH_XVERSION=0x01040300"; cp $d/rhash.h "$P/include/" ;;
            minizip) F="ioapi iowin32 mztools unzip zip"; I="-Izlib-1"; mkdir -p "$P/include/minizip"; cp $d/*.h "$P/include/minizip/" ;;
        esac
        for f in $F; do $H-gcc-posix -O2 -DNDEBUG $I -c $d/$f.c -o "b-$n/$f.o" 2>> "j-$n.txt"; done
        archive $n b-$n/*.o
    done
    cp -r glm-*/glm "$P/include/"
    # PLIB n'a pas de CMake : les bibliotheques dont le jeu se sert.
    # Son code pour Windows passait des adresses dans des DWORD, trop petits en 64 bits.
    sed -i 's/DWORD dwInstance, DWORD dwParam1, DWORD dwParam2/DWORD_PTR dwInstance, DWORD_PTR dwParam1, DWORD_PTR dwParam2/' plib-1.8.5/src/sl/{sl.h,slDSP.cxx}
    sed -i 's/(DWORD)waveOutProc/(DWORD_PTR)waveOutProc/; s/(DWORD)this/(DWORD_PTR)this/' plib-1.8.5/src/sl/slDSP.cxx
    mkdir -p "$P/include/plib"
    for n in util:ul js:js sg:sg sl:sl sm:sl ssg:ssg ssgaux:ssgAux; do
        d=plib-1.8.5/src/${n#*:}; n=${n%%:*}; [ $n = util ] && { n=ul; d=plib-1.8.5/src/util; }
        case $n in sm) F=$(ls $d/sm*.cxx) ;; sl) F=$(ls $d/sl*.cxx) ;; *) F=$(ls $d/*.cxx) ;; esac
        cp $d/*.h "$P/include/plib/"; rm -rf "b-plib$n"; mkdir "b-plib$n"
        for f in $F; do
            $H-g++-posix -O2 -DNDEBUG -w -Iplib-1.8.5/src/{util,js,sg,sl,ssg} -c $f -o "b-plib$n/$(basename $f .cxx).o"
        done
        archive plib$n b-plib$n/*.o
    done
    touch fait/petites
fi

# OpenThreads : compteurs atomiques du processeur, plutot qu'un verrou a chaque objet partage.
bib osg 'openscenegraph-*' -DBUILD_SHARED_LIBS=ON -DDYNAMIC_OPENSCENEGRAPH=ON -DDYNAMIC_OPENTHREADS=ON \
    -DBUILD_OSG_PLUGINS_BY_DEFAULT=OFF -DBUILD_OSG_PLUGIN_{OSG,OSGA,IVE,AC,DDS,RGB,GLSL,SHADOW,OSGTGZ,PNG,JPEG,FREETYPE}=ON \
    -DBUILD_OSG_APPLICATIONS=OFF -DBUILD_OSG_EXAMPLES=OFF -DBUILD_DOCUMENTATION=OFF -DOSG_USE_LOCAL_LUA_SOURCE=OFF -DOSG_WINDOWING_SYSTEM=Win32 \
    -D_OPENTHREADS_ATOMIC_USE_GCC_BUILTINS_EXITCODE=0 -D_OPENTHREADS_ATOMIC_USE_GCC_BUILTINS=1 -D_OPENTHREADS_ATOMIC_USE_WIN32_INTERLOCKED=0 -D_OPENTHREADS_ATOMIC_USE_WIN32_INTERLOCKED_EXITCODE=1 \
    -DOSG_TEXT_USE_FONTCONFIG=OFF -DJPEG_LIBRARY=$P/lib/libjpeg.a -DJPEG_INCLUDE_DIR=$P/include \
    -DCMAKE_DISABLE_FIND_PACKAGE_{SDL,SDL2,CURL,Lua,Lua52,Lua51,V8,Collada,FBX,GDAL,GTA,OpenEXR,TIFF,GIFLIB,Jasper,Inventor,FFmpeg,GStreamer,GLIB,LibVNCServer,OurDCMTK,DirectShow,DirectInput,QuickTime,NVTT,Asio,ZeroConf,ILMBase,Poppler-glib,RSVG,GtkGl,LIBLAS,ITK}=ON \
    "-DCMAKE_CXX_FLAGS=-std=gnu++11 -fpermissive -w"

(cd "$P" && find . -name '*.dll' -exec $H-strip {} + ; rm -rf bin/*.exe share/man)
grep -rlI "$P" "$P/lib" | xargs -r sed -i "s|$P|@BIBLIOTHEQUES@|g"
rm -f "$P/complet"; tar cJf "$T/bibliotheques-64.tar.xz" -C "$P" .
grep -rlI "@BIBLIOTHEQUES@" "$P/lib" | xargs -r sed -i "s|@BIBLIOTHEQUES@|$P|g"; touch "$P/complet"
ls -la "$T/bibliotheques-64.tar.xz"
