"""Retouches du modele fini, vu de la vraie place du pilote. python3 retouches.py <dossier de la voiture>
 1. la garniture des montants passe devant la caisse et les joints, qui la traversaient de quelques millimetres ;
 2. la doublure noire ne depasse plus devant les vitres ;
 3. les retroviseurs perdent leurs faces noires ;
 4. bandeau lumineux entre les feux arriere, comme sur la 992 (piece "Center tail light (light strip)" du catalogue)."""
import bpy,sys,numpy as np
from mathutils import Vector as Ve
from mathutils.bvhtree import BVHTree
OEIL=np.array([-.17,.90,-.2924])
class Obj: pass
def lire(f):
    L=open(f,encoding='latin-1').read().split('\n'); k=next(i for i,l in enumerate(L) if l.startswith('OBJECT poly')); tete=L[:k]; O=[]
    idx=[i for i in range(k,len(L)) if L[i].startswith('OBJECT poly')]+[len(L)]
    for a,b in zip(idx,idx[1:]):
        o=Obj(); B=L[a:b]; o.nom=next(l for l in B if l.startswith('name')).split('"')[1]; i=next(i for i,l in enumerate(B) if l.startswith('numvert')); n=int(B[i].split()[1]); o.tete=B[:i]; o.v=[q.split() for q in B[i+1:i+1+n]]; o.P=np.array([[float(x) for x in q[:3]] for q in o.v])
        i+=1+n; o.ns=int(B[i].split()[1]); i+=1; o.S=[]
        for _ in range(o.ns):
            j=i
            while not B[j].startswith('refs'): j+=1
            m=int(B[j].split()[1]); o.S.append((B[i:j+1],B[j+1:j+1+m])); i=j+1+m
        o.fin=B[i:]; O.append(o)
    return tete,O
def tris(o):
    T=[]
    for e,r in o.S:
        q=[int(x.split()[0]) for x in r]; fl=int(next(l for l in e if l.startswith('SURF')).split()[1],16)&15
        T+=[(q[a],q[a+1],q[a+2]) for a in range(len(q)-2)] if fl==4 else [(q[0],q[a],q[a+1]) for a in range(1,len(q)-1)]
    return T
def arbre(L):
    V=[];T=[];C=[]
    for o in L: b=len(V); V+=o.P.tolist(); t=tris(o); T+=[tuple(x+b for x in q) for q in t]; C+=[o.nom]*len(t)
    return BVHTree.FromPolygons(V,T),C
def ecrire(f,tete,O):
    R=list(tete)
    for o in O:
        R+=o.tete+['numvert %d'%len(o.P)]+[' '.join(['%.6f'%x for x in p]+q[3:]) for p,q in zip(o.P,o.v)]+['numsurf %d'%len(o.S)]
        for e,r in o.S: R+=e+r
        R+=o.fin
    open(f,'w',encoding='latin-1',newline='\n').write('\n'.join(R))
def garniture(O):
    b,_=arbre([o for o in O if o.nom.startswith(('CARROSSERIE','JOINTS','DOUBLURE','LAQUE'))]); e=Ve(OEIL); n=0; mx=0
    for o in O:
        if not o.nom.startswith('HABITACLE_s_0'): continue
        o.bouge=np.zeros(len(o.P),bool)
        for _ in range(4):
            for i,p in enumerate(o.P):
                if not(.05<p[0]<.95 and p[1]>.765 and abs(p[2])>.38): continue
                d=Ve(p)-e; D=d.length; d/=D; h=b.ray_cast(e,d,D+.010)
                if h[0] is not None and D-h[3]<.060: o.P[i]=e+d*(h[3]-.010); o.bouge[i]=True; n+=1; mx=max(mx,D-h[3])
    print('garniture :',n,'sommets avances, au plus %.0f mm'%(mx*1000))
def ombre(O,png,sortie):
    """l'ombre du montant a ete calculee quand les pieces se traversaient : ces points noirs reprennent la teinte voisine"""
    import cv2
    im=cv2.imread(png); H,W=im.shape[:2]; m=np.zeros((H,W),'uint8'); o=next(o for o in O if o.nom.startswith('HABITACLE_s_0'))
    for e,r in o.S:
        q=[x.split() for x in r]; P=o.P[[int(x[0]) for x in q]]; c=P.mean(0)
        if .05<c[0]<.95 and .74<c[1]<1.16 and abs(c[2])>.38 and o.bouge[[int(x[0]) for x in q]].any():
            cv2.fillPoly(m,[np.array([[float(x[1])*W,(1-float(x[2]))*H] for x in q]).round().astype(int)],255)
    g=im.mean(2); ref=np.percentile(g[m>0],70); n=((m>0)&(g<ref*.62)).astype('uint8'); n=cv2.morphologyEx(n,cv2.MORPH_CLOSE,np.ones((9,9),'uint8'))&(m>0); n=cv2.dilate(n,np.ones((5,5),'uint8'))&cv2.dilate((m>0).astype('uint8'),np.ones((7,7),'uint8'))
    grain=(im[(m>0)&(n==0)]); rng=np.random.default_rng(3); base=np.median(grain,0)*.88; bruit=rng.normal(0,1,(H,W)).astype('f4'); bruit=cv2.GaussianBlur(bruit,(0,0),1.3); bruit/=bruit.std()
    new=np.clip(base*(1+.05*bruit[...,None]),0,255); a=cv2.GaussianBlur(n.astype('f4'),(0,0),4)[...,None]; a=np.maximum(a,n[...,None].astype('f4')); im=(im*(1-a)+new*a).astype('uint8')
    cv2.imwrite(sortie,im,[cv2.IMWRITE_PNG_COMPRESSION,9]); print('ombre : teinte',base.round(),'sur',int(n.sum()),'points')
def doublure(O):
    b,C=arbre([o for o in O if not o.nom.startswith(('FEUX','DASH'))])
    for o in O:
        if not o.nom.startswith('DOUBLURE_s_0'): continue
        def dehors(r):          # vue depuis l'un des sieges, a travers une vitre
            P=o.P[[int(x.split()[0]) for x in r]]; c=P.mean(0)
            for q in [c]+[c+(p-c)*.9 for p in P]+[c+((p+r_)/2-c)*.9 for p,r_ in zip(P,np.roll(P,1,0))]:
                for s in(1,-1):
                    e=Ve(OEIL*[1,1,s]); d=(Ve(q)-e); D=d.length; d/=D; x=e; v=False
                    for _ in range(4):
                        h=b.ray_cast(x,d)
                        if h[0] is None: break
                        if C[h[2]].startswith('WI'): v=True; x=h[0]+d*1e-4; continue
                        if v and C[h[2]].startswith('DOUBLURE_s_0') and abs((h[0]-e).length-D)<.002: return True
                        break
            return False
        a=len(o.S); o.S=[q for q in o.S if not dehors(q[1])]; print('doublure :',a-len(o.S),'faces retirees sur',a)
DEHORS=[(3,2,1.5),(3,2,-1.5),(0,3,2.5),(0,3,-2.5),(.3,5,0),(.8,5,.7),(.8,5,-.7),(-3,2.5,1.5),(-3,2.5,-1.5),(4,1.3,0),(-4,1.3,0),(-1,1.2,4),(-1,1.2,-4),(1.5,1.4,3),(1.5,1.4,-3)]
def depasse(O):
    """la planche de bord ne se voit plus de l'exterieur, a travers la tole (la doublure, elle, n'est dessinee que vue de dedans)"""
    for tour in range(4):
        b,C=arbre([o for o in O if not o.nom.startswith('DOUBLURE')]); m=0
        def vu(o,r):
            P=o.P[[int(x.split()[0]) for x in r]]; c=P.mean(0)
            for q in [c]+[c+(p-c)*.85 for p in P]+[c+((p+k)/2-c)*.85 for p,k in zip(P,np.roll(P,1,0))]:
                for e in DEHORS:
                    e=Ve(e); d=Ve(q)-e; D=d.length; h=b.ray_cast(e,d/D)
                    if h[0] is not None and abs(h[3]-D)<.0015 and C[h[2]]==o.nom: return True
            return False
        for o in O:
            if o.nom.startswith('HABITACLE_s_0'):
                bas=set()
                for e,r in o.S:
                    I=[int(x.split()[0]) for x in r]; c=o.P[I].mean(0)
                    if .55<c[0]<.95 and c[1]>.74 and vu(o,r): bas|=set(I)
                # les sommets doubles descendent ensemble
                cle={tuple(o.P[i].round(4)) for i in bas}; J=[i for i in range(len(o.P)) if o.P[i,0]>.55 and tuple(o.P[i].round(4)) in cle]; o.P[J,1]-=.014; m+=len(J)
        print('depasse : %d sommets abaisses'%m)
        if not m: break
def retroviseurs(O):
    """une partie des retroviseurs avait pris le noir des faces tournees vers l'habitacle : elle reprend l'image des faces voisines"""
    pl=next(o for o in O if o.nom=='PLASTIQUES_s_0'); ca=next(o for o in O if o.nom=='CARROSSERIE_s_0')
    b,_=arbre([o for o in O if not o.nom.startswith(('WI','DOUBLURE'))])
    def dessus(o,i,c):          # vue du ciel, au pied du pare-brise
        h=b.ray_cast(Ve((c[0],1.6,c[2])),Ve((0,-1,0))); return h[0] is not None and abs(h[0].y-c[1])<.002
    def info(o):
        R_=[]
        for k,(e,r) in enumerate(o.S):
            i=[int(x.split()[0]) for x in r]; c=o.P[i].mean(0)
            if (.20<c[0]<.52 and c[1]>.825 and .75<abs(c[2])<1.15) or (.50<c[0]<1.05 and c[1]>.70 and .45<abs(c[2])<.98 and dessus(o,i,c)): R_.append((k,i,c,np.array([float(q) for q in r[0].split()[1:3]])))
        return R_
    A=info(pl); noir=[q for q in A if abs(q[3]-(.047,.985)).max()<.006]; bon=[(pl,q) for q in A if abs(q[3]-(.047,.985)).max()>=.006]+[(ca,q) for q in info(ca)]
    K_=np.array([q[2] for _,q in bon]); N_=[]
    nrm=lambda o,i: np.cross(o.P[i[1]]-o.P[i[0]],o.P[i[2]]-o.P[i[0]])
    B_=np.array([nrm(o,q[1]) for o,q in bon]); B_/=np.linalg.norm(B_,axis=1)[:,None]+1e-12
    from PIL import Image; import os; f_=D+'sc-boxer-rs.png'; im=np.asarray(Image.open(f_ if os.path.exists(f_) else 'sortie/sc-boxer-rs.png').convert('L')).astype(float); H,W=im.shape; cl=np.array([im[min(H-1,int((1-q[3][1])*H)),min(W-1,int(q[3][0]*W))] if o is ca else -999 for o,q in bon])
    def pied(d):          # la teinte moyenne des 60 faces peintes voisines
        v=[i for i in np.argsort(d)[:400] if cl[i]>0][:60]; return v[int(np.argsort(cl[v])[len(v)//2])]
    ote=set(); nc=0
    for k,i,c,_ in noir:
        n=nrm(pl,i); n=n/(np.linalg.norm(n)+1e-12); q_=np.linalg.norm(K_-c,axis=1)+.06*(1-np.abs(B_@n)); j=int(np.argmin(q_)) if c[0]<.52 else pied(q_); o,q=bon[j]; uv=' '.join(o.S[q[0]][1][0].split()[1:3]); e=o.S[q[0]][0]
        if o is pl: pl.S[k]=(e,['%d %s'%(a,uv) for a in i])
        else:
            b=len(ca.P); ca.P=np.vstack([ca.P,pl.P[i]]); ca.v+=[list(pl.v[a]) for a in i]; ca.S.append((e,['%d %s'%(b+a,uv) for a in range(3)])); ote.add(k); nc+=1
    pl.S=[x for k,x in enumerate(pl.S) if k not in ote]; print('retroviseurs :',len(noir),'faces noires reprises, dont',nc,'peintes')
def bandeau(O,pas):
    O[:]=[o for o in O if not o.nom.startswith('BANDEAU')]; b,_=arbre([o for o in O if o.nom.startswith(('CARROSSERIE','LAQUE'))]); f=next(o for o in O if o.nom=='FEUX_s_0')
    Z=np.linspace(-.434,.434,pas); PR=((-.0135,.003,.852),(-.0115,-.0045,.857),(.0115,-.0045,.895),(.0135,.003,.900)); o=Obj(); o.nom='BANDEAU_s_0'; o.tete=[l.replace('FEUX_s_0',o.nom) for l in f.tete]; o.fin=['kids 0']; P=[];N=[];U=[];X={}
    for dy,_,_ in PR:          # un rayon peut passer par un joint : on l'ignore
        q=[(z,h[0].x) for z in np.linspace(-.45,.45,121) for h in[b.ray_cast(Ve((-3,.605+dy,z)),Ve((1,0,0)))] if h[0] and h[0].x<-2]; X[dy]=np.array(q).T
    for z in Z:
        for dy,dx,v in PR:
            P.append((np.interp(z,*X[dy])+dx,.605+dy,z)); N.append((-.8,.6*np.sign(dy) if dx>0 else 0,0)); U.append((.02+.74*abs(z)/.434,v))
    o.P=np.array(P); o.v=[['0']*3+['%.3f'%q for q in n] for n in N]; e=[l if not l.startswith('refs') else 'refs 3' for l in f.S[0][0]]; o.S=[]; n=len(PR)
    for i in range(len(Z)-1):
        for k in range(n-1):
            q=[i*n+k,i*n+k+1,(i+1)*n+k+1,(i+1)*n+k]; x=o.P[q]; 
            if np.cross(x[1]-x[0],x[2]-x[0])[0]>0: q=q[::-1]
            for t in((q[0],q[1],q[2]),(q[0],q[2],q[3])): o.S.append((e,['%d %.5f %.5f'%(j,*U[j]) for j in t]))
    print('bandeau :',len(o.S),'faces'); O.insert([q.nom for q in O].index('FEUX_s_0')+1,o)
if __name__=='__main__':
    D=sys.argv[1].rstrip('/')+'/'
    for f,n in(('sc-boxer-rs.acc',61),('sc-boxer-rs-loin.acc',11)):
        t,O=lire(D+f); garniture(O); doublure(O); import os; os.path.exists(D+'habitacle.png') and n==61 and ombre(O,D+'habitacle.png',D+'habitacle.png'); bandeau(O,n); retroviseurs(O); depasse(O); t=[('kids %d'%len(O) if l.startswith('kids') else l) for l in t]; ecrire(D+f,t,O)
