#!/bin/bash
# Archive Linux a decompresser et lancer.
# Usage : ci/paquet-linux.sh <dossier de compilation, deja installe> <prefixe de cette installation> <sortie>
set -e
O=$3/OpenSimRacing; rm -rf $O; mkdir -p $O
cmake --install $1 --prefix $O >/dev/null
rm -rf $O/include $O/lib/cmake
mkdir -p $O/lib; cp $2/lib/lib*.so $O/lib/
S=$(dirname "$(readlink -f "$0")")/..
mkdir $O/lib/externes
P=$(dirname $(find /usr/lib -name "osgdb_ac.so" | head -1)); mkdir -p $O/lib/externes/$(basename $P)
for p in ac dds freetype glsl ive jpeg osg osga osgshadow osgtgz png rgb serializers_osg serializers_osgshadow; do cp $P/osgdb_$p.so $O/lib/externes/$(basename $P)/ 2>/dev/null || echo "sans $p"; done
export LD_LIBRARY_PATH=$O/lib:$O/lib/games/opensimracing/lib
# Libraries of the system which must stay those of the player's computer.
python3 - "$O" <<'Y'
import re,subprocess,sys,shutil,pathlib
O=pathlib.Path(sys.argv[1]); ext=O/'lib/externes'
keep=re.compile(r'^(ld-linux|libc\.|libm\.|libdl|libpthread|librt|libresolv|libstdc|libgcc_s|libGL|libOpenGL|libEGL|libX|libxcb|libxkb|libdrm|libgbm|libwayland|libasound|libpulse|libdbus|libsystemd|libudev|libjack|libpipewire|libdecor|libfontconfig|libfreetype|libz\.|libexpat|libcrypto|libssl|libcurl|libglib|libgobject|libgmodule|libgthread|libreadline|libtinfo|libgomp|liblzma|libbz2)')
own={p.name for p in O.rglob('*.so*')}
def needed(f): return re.findall(r'NEEDED.*\[(.*)\]',subprocess.run(['readelf','-d',f],capture_output=True,text=True).stdout)
cache={m[0]:m[1] for m in re.findall(r'^\s+(\S+) \(libc6,x86-64.*?=> (\S+)',subprocess.run(['ldconfig','-p'],capture_output=True,text=True).stdout,re.M)}
todo=[p for p in O.rglob('*') if p.is_file() and ('.so' in p.name or p.parent.name=='games')]; seen=set(); system=set()
while todo:
    for n in needed(todo.pop()):
        if n in seen or n in own: continue
        seen.add(n)
        if keep.match(n): system.add(n); continue
        shutil.copy(cache[n],ext/n); todo.append(ext/n)
print('embarquees :',' '.join(sorted(p.name for p in ext.iterdir()))); print('du systeme :',' '.join(sorted(system)))
Y
find $O -type f \( -name "*.so*" -o -path "*/bin/*" -o -path "*/games/*" \) -not -path "*/share/*" -exec strip --strip-unneeded {} + 2>/dev/null || true
cat > "$O/lancer-opensimracing.sh" <<'X'
#!/bin/sh
# Lance OpenSimRacing depuis ce dossier, sans installation.
cd "$(dirname "$(readlink -f "$0")")" || exit 1
D=$PWD
export LD_LIBRARY_PATH="$D/lib:$D/lib/games/opensimracing/lib:$D/lib/externes${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export OSG_LIBRARY_PATH="$D/lib/externes"
exec ./games/opensimracing "$@"
X
chmod +x "$O/lancer-opensimracing.sh"
sed 's/2. Ouvre "Lancer OpenSimRacing.bat"./2. Ouvre "lancer-opensimracing.sh" (ou ".\/lancer-opensimracing.sh" dans un terminal)./; /^Windows peut afficher/d' $S/ci/LISEZMOI.txt > $O/LISEZMOI.txt
cp $S/LICENSE $O/; cp $S/src/launcher/imgui/LICENSE.txt $O/LICENSE-imgui.txt; cp $S/src/modules/sound/snddefault/firing-order/LICENSE $O/LICENSE-firing-order.txt
