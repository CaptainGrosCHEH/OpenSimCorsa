# Fabrique tout, lit le circuit avec l'outil du jeu, aligne le modele 3D sur la physique (shift.txt) et installe dans .travail/jeu
# « cale.sh vite » : sans refaire les images
set -e
cd "$(dirname "$0")"; R=$(cd ../../.. && pwd); N=lannes-champigny; C=$R/contenu/tracks/circuit/$N; D=$R/.travail/jeu/share/games/opensimracing/tracks/circuit
export HOME=$R/.travail/reglages-ia SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy
installe(){ mkdir -p "$D/$N"; cp -r "$C/." "$D/$N/"; }
if [ "$1" != vite ]; then python3 bois.py; python3 tex.py "$C"; fi
echo "0 0 0" > shift.txt; python3 build.py
if [ "$1" != vite ]; then python3 sol.py "$C"; python3 fond.py "$C"; cp ../../tracks/circuit/magny-cours/env.png "$C/"; fi
installe
(cd $R/.travail/jeu; ./games/opensimracing-trackgen -c circuit -n $N 2>&1 | grep -E "^length|^Delta|rror" || true)
python3 - "$D/$N/$N-trk.ac" <<'P'
import re,sys,numpy as np
from scipy.spatial import cKDTree
t=open(sys.argv[1]).read();V=[]
for m in re.finditer(r'name "tkMn\d+"\n(?:texture.*\n)*numvert \d+\n((?:[-\d.e ]+\n)+)',t): V+=[[float(v) for v in l.split()[:3]] for l in m[1].strip().split('\n')]
V=np.array(V);V=np.c_[V[:,0],-V[:,2],V[:,1]];B=np.load('../../../.travail/bords.npy');M=np.vstack([B[:,:3],B[:,3:]]);s=V.min(0)-M.min(0)
for _ in range(40): d,i=cKDTree(M+s).query(V);s=s+np.median(V-(M+s)[i],0)
d,i=cKDTree(M+s).query(V);e=np.abs(V-(M+s)[i]);print('sommets',len(V),len(M),'decalage',s,'ecart max',e.max(0),'moyen',e.mean(0));open('shift.txt','w').write(' '.join('%.4f'%v for v in s))
P
python3 build.py >/dev/null; installe
