"""Affine une carrosserie sans changer sa ligne : chaque triangle devient une petite surface courbe qui passe par les memes
sommets. Les aretes vives et les bords restent, mais leurs polygones deviennent des courbes."""
import numpy as np,math
from collections import defaultdict
def souder(V,T,U,eps=6e-4):
    k=np.round(V/eps).astype(np.int64); u,i,inv=np.unique(k,axis=0,return_index=True,return_inverse=True); inv=inv.reshape(-1); T=inv[T]; ok=(T[:,0]!=T[:,1])&(T[:,1]!=T[:,2])&(T[:,0]!=T[:,2]); T,U=T[ok],U[ok]
    s=np.sort(T,1); _,j=np.unique(s,axis=0,return_index=True); j=np.sort(j); return V[i],T[j],U[j]
def raffiner(V,T,U,n=4,vif=34,lisse=60,ecart=.008):
    """V sommets, T triangles, U (nt,3,2). Renvoie V, T, U plus fins et les sommets vifs"""
    fn=np.cross(V[T[:,1]]-V[T[:,0]],V[T[:,2]]-V[T[:,0]]); ar=np.linalg.norm(fn,axis=1); fu=fn/np.maximum(ar,1e-12)[:,None]
    E=defaultdict(list)
    for f,t in enumerate(T):
        for a,b in((0,1),(1,2),(2,0)): E[tuple(sorted((int(t[a]),int(t[b]))))].append(f)
    cv=math.cos(math.radians(vif)); dur={e for e,l in E.items() if len(l)!=2 or fu[l[0]]@fu[l[1]]<cv}
    # normales par sommet et par groupe de faces non separees par une arete vive
    vf=defaultdict(list)
    for f,t in enumerate(T):
        for k in range(3): vf[int(t[k])].append((f,k))
    N=np.zeros((len(T),3,3))
    for v,l in vf.items():
        fs=[f for f,_ in l]; par={f:f for f in fs}
        def r(x):
            while par[x]!=x: x=par[x]
            return x
        for f in fs:
            for q in T[f]:
                if q!=v:
                    e=tuple(sorted((v,int(q))))
                    if e not in dur:
                        for g in E[e]:
                            if g in par: par[r(g)]=r(f)
        s=defaultdict(lambda:np.zeros(3))
        for f,k in l:
            a=V[T[f][(k+1)%3]]-V[v]; b=V[T[f][(k+2)%3]]-V[v]; an=math.acos(np.clip(a@b/max(np.linalg.norm(a)*np.linalg.norm(b),1e-12),-1,1)); s[r(f)]+=fu[f]*an
        for f,k in l: q=s[r(f)]; N[f,k]=q/max(np.linalg.norm(q),1e-12)
    # tangentes le long des aretes vives
    vd=defaultdict(list)
    for a,b in dur: vd[a].append(b); vd[b].append(a)
    tan={}
    for v,l in vd.items():
        if len(l)==2:
            a,b=V[l[0]]-V[v],V[l[1]]-V[v]; la,lb=np.linalg.norm(a),np.linalg.norm(b); c=a@b/(la*lb)
            if c<-.72: d=b/lb/ max(lb,1e-6)*1.-a/la/max(la,1e-6)*1.; tan[v]=(d/np.linalg.norm(d))
    def ctrl(a,b,Na):
        """point de controle pres de a, sur l'arete a->b"""
        e=tuple(sorted((a,b))); d=V[b]-V[a]
        if e in dur:
            if a in tan: t=tan[a]; t=t if t@d>0 else -t; return V[a]+t*np.linalg.norm(d)/3
            return V[a]+d/3
        return V[a]+(d-(d@Na)*Na)/3
    OV,OT,OU,fixe=[],[],[],[]; cle={}
    def pt(c,p,dure):
        if c not in cle: cle[c]=len(OV); OV.append(p); fixe.append(dure)
        elif dure: fixe[cle[c]]=True
        return cle[c]
    dursom=set(vd)
    for f,t in enumerate(T):
        a,b,c=(int(q) for q in t); P={(3,0,0):V[a],(0,3,0):V[b],(0,0,3):V[c],(2,1,0):ctrl(a,b,N[f,0]),(1,2,0):ctrl(b,a,N[f,1]),(0,2,1):ctrl(b,c,N[f,1]),(0,1,2):ctrl(c,b,N[f,2]),(1,0,2):ctrl(c,a,N[f,2]),(2,0,1):ctrl(a,c,N[f,0])}
        m=sum(P[k] for k in((2,1,0),(1,2,0),(0,2,1),(0,1,2),(1,0,2),(2,0,1)))/6; P[(1,1,1)]=m+(m-(V[a]+V[b]+V[c])/3)/2
        id_={}
        for i in range(n+1):
            for j in range(n+1-i):
                k=n-i-j; w=(i/n,j/n,k/n); p=sum(q*(6/(math.factorial(x)*math.factorial(y)*math.factorial(z)))*w[0]**x*w[1]**y*w[2]**z for (x,y,z),q in P.items())
                if i==n: ck,du=('v',a),a in dursom
                elif j==n: ck,du=('v',b),b in dursom
                elif k==n: ck,du=('v',c),c in dursom
                elif k==0: e=(a,b,j) if a<b else (b,a,i); ck,du=('e',)+e,(e[0],e[1]) in dur
                elif i==0: e=(b,c,k) if b<c else (c,b,j); ck,du=('e',)+e,(e[0],e[1]) in dur
                elif j==0: e=(a,c,k) if a<c else (c,a,i); ck,du=('e',)+e,(e[0],e[1]) in dur
                else: ck,du=('f',f,i,j),False
                id_[(i,j)]=(pt(ck,p,du),U[f,0]*w[0]+U[f,1]*w[1]+U[f,2]*w[2])
        for i in range(n):
            for j in range(n-i):
                q=[id_[(i+1,j)],id_[(i,j+1)],id_[(i,j)]]; OT.append([x[0] for x in q]); OU.append([x[1] for x in q])
                if i+j<n-1: q=[id_[(i+1,j)],id_[(i+1,j+1)],id_[(i,j+1)]]; OT.append([x[0] for x in q]); OU.append([x[1] for x in q])
    OV,OT,OU,fixe=np.array(OV),np.array(OT),np.array(OU),np.array(fixe)
    if lisse:       # les reflets : on efface les petites bosses, a quelques millimetres pres
        import scipy.sparse as sp
        e=np.concatenate([OT[:,[0,1]],OT[:,[1,2]],OT[:,[2,0]]]); e=np.concatenate([e,e[:,::-1]]); L=np.linalg.norm(OV[e[:,0]]-OV[e[:,1]],axis=1); A=sp.csr_matrix((1/np.maximum(L,1e-4),(e[:,0],e[:,1])),shape=(len(OV),)*2); d=np.asarray(A.sum(1)).ravel(); P=OV.copy()
        for _ in range(lisse):
            for lam in(.55,-.57):
                D=(A@P)/np.maximum(d,1e-9)[:,None]-P; D[fixe]=0; P=P+lam*D
        for _ in range(4): D=(A@P)/np.maximum(d,1e-9)[:,None]-P; D[fixe]=0; P=P+.5*D
        M=P-OV; q=np.linalg.norm(M,axis=1); P=OV+M*np.minimum(1,ecart/np.maximum(q,1e-9))[:,None]; OV=P
    return OV,OT,OU,fixe
