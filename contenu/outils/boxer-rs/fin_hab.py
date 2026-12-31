import os
from habitacle import *
import cadran,cv2
bpy.ops.wm.open_mainfile(filepath=os.path.abspath('habitacle.blend')); h=bpy.data.objects['HABITACLE']
for v in h.data.vertices:          # le coin des pieds reste sous la carrosserie
    if (abs(v.co.x-.66)<1e-3 or abs(v.co.x-.90)<1e-3) and abs(v.co.y)>.59:
        v.co.z=min(v.co.z,.70); v.co.y-=math.copysign(.045,v.co.y); v.co.x=min(v.co.x,.84)
L=np.load('lum.npy'); c=np.load('coul.npy').astype('f4'); g=L[...,:3].copy(); a=(L[...,3]>0).astype('f4')
# lissage qui garde les bords, puis agrandissement
g=cv2.bilateralFilter(np.log(np.clip(g,1e-3,50)).astype('f4'),7,.35,2.2); g=np.exp(cv2.resize(g,(4096,4096),interpolation=cv2.INTER_CUBIC)); print('lumiere moyenne',np.median(g[g>.002]))
EXP=float(sys.argv[2]) if len(sys.argv)>2 else 2.0
v=c*g*EXP; v=v/(1+.35*v)                       # adoucit les hautes lumieres
im=(K.srgb(v)*255).astype('uint8'); Image.fromarray(im).save(OUT+'habitacle.png',optimize=True)
acc=K.Acc(); 
noms=[m.name[2:].split('.')[0] for m in h.data.materials]; vif={'carbone','metal','metal_noir','rouge_laque','arceau','jaune','diode','glace'}
acc.ajoute(h,'HABITACLE_s_0','habitacle.png',0,garde=[i for i,q in enumerate(noms) if q not in vif]); acc.ajoute(h,'HABITACLE_s_1','habitacle.png',1,garde=[i for i,q in enumerate(noms) if q in vif]); cadran.surfaces(acc)
cadran.dessin(OUT+'cadran.png'); cadran.aiguille(OUT+'aiguille.acc',.054); cadran.aiguille(OUT+'aiguille-vitesse.acc',.034); pickle.dump(acc.o,open('hab.pkl','wb')); print('triangles',acc.n)
K.alleger(h,.09,False); a2=K.Acc(); a2.ajoute(h,'HABITACLE_s_0','habitacle.png',0); print('loin',a2.n); pickle.dump(a2.o,open('hab_loin.pkl','wb'))
