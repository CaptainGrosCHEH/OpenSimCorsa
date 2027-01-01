# lit le circuit avec l'outil du jeu, en deduit le decalage du repere, refait le modele et installe
set -e
cd "$(dirname "$0")"; R=$(cd ../../.. && pwd); C=$R/contenu/tracks/circuit/magny-cours; G=$R/.travail/jeu; D=$G/share/games/opensimracing/tracks/circuit
rm -f shift.txt; python3 build.py; python3 tex.py "$C" >/dev/null; python3 sol.py "$C"; python3 fond.py "$C"; rm -rf $D/magny-cours; cp -r "$C" $D/
(cd $G; export HOME=$R/.travail/reglages-ia SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy; ./games/opensimracing-trackgen -c circuit -n magny-cours 2>&1 | grep -E "^length|^Delta|rror")
python3 - <<'P'
import re,numpy as np
from scipy.spatial import cKDTree
t=open('../../../.travail/jeu/share/games/opensimracing/tracks/circuit/magny-cours/magny-cours-trk.ac').read()
V=[]
for m in re.finditer(r'name "tkMn\d+"\n(?:texture.*\n)*numvert \d+\n((?:[-\d.e ]+\n)+)',t):
    V+=[[float(v) for v in l.split()[:3]] for l in m[1].strip().split('\n')]
V=np.array(V);V=np.c_[V[:,0],-V[:,2],V[:,1]]
B=np.load('../../../.travail/bords.npy');M=np.vstack([B[:,:3],B[:,3:]])
s=V.min(0)-M.min(0)
for _ in range(30):
    d,i=cKDTree(M+s).query(V);s=s+np.median(V-(M+s)[i],0)
d,i=cKDTree(M+s).query(V);e=np.abs(V-(M+s)[i]);print('sommets',len(V),len(M),'decalage',s,'ecart max xyz',e.max(0),'moy',e.mean(0))
open('shift.txt','w').write(' '.join('%.4f'%v for v in s))
P
python3 build.py >/dev/null; rm -rf $D/magny-cours; cp -r "$C" $D/
