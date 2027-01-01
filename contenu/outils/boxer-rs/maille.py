"""Outils de maillage : extraction, decoupe suivant une fonction, bords, contours."""
import numpy as np, forme as S
from skimage.measure import marching_cubes
from collections import defaultdict
def extract(f,lo,hi,step):
    ax=[np.arange(a,b+step*.5,step) for a,b in zip(lo,hi)]
    v=np.zeros([len(a) for a in ax],'f4')
    for i,x in enumerate(ax[0]):
        Y,Z=np.meshgrid(ax[1],ax[2],indexing='ij'); v[i]=f(np.stack([np.full_like(Y,x),Y,Z],-1))
    V,T,_,_=marching_cubes(v,0,spacing=(step,)*3); V=V+np.array(lo)
    return clean(V,T)
def clean(V,T,eps=1e-6):
    k=np.round(V/eps).astype(np.int64); _,i,inv=np.unique(k,axis=0,return_index=True,return_inverse=True); inv=inv.reshape(-1)
    T=inv[T]; T=T[(T[:,0]!=T[:,1])&(T[:,1]!=T[:,2])&(T[:,0]!=T[:,2])]; return compact(V[i],T)
def compact(V,T):
    u=np.unique(T); m=np.full(len(V),-1); m[u]=np.arange(len(u)); return V[u],m[T]
def bedges(T):
    e=np.concatenate([T[:,[0,1]],T[:,[1,2]],T[:,[2,0]]]); k=np.sort(e,1); _,i,c=np.unique(k,axis=0,return_index=True,return_counts=True); return e[i[c==1]]
def loops(T):
    nx=defaultdict(list)
    for a,b in bedges(T): nx[a].append(b)
    out=[]
    while nx:
        a=next(iter(nx)); l=[a]
        while nx.get(l[-1]):
            b=nx[l[-1]].pop(); 
            if not nx[l[-1]]: del nx[l[-1]]
            if b==l[0]: break
            l.append(b)
        out.append(l)
    return out
def relax(V,T,f,n=6,fixed=None,plane=None):
    """egalise les triangles en glissant sur la surface"""
    import scipy.sparse as sp
    E=np.concatenate([T[:,[0,1]],T[:,[1,2]],T[:,[2,0]]]); E=np.concatenate([E,E[:,::-1]]); A=sp.csr_matrix((np.ones(len(E)),(E[:,0],E[:,1])),shape=(len(V),)*2); A.data[:]=1; d=np.asarray(A.sum(1)).ravel()
    fx=np.zeros(len(V),bool); 
    if fixed is not None: fx|=fixed
    be=np.unique(bedges(T)); bd=np.zeros(len(V),bool); bd[be]=1
    sym=bd&(abs(V[:,2])<1e-5) if plane else np.zeros(len(V),bool)
    for _ in range(n):
        M=(A@V)/d[:,None]; N=S.grad(f,V); N/=np.linalg.norm(N,axis=1)[:,None]
        D=(M-V)*.6; D-=(D*N).sum(1)[:,None]*N; D[sym,2]=0; D[bd&~sym]=0; D[fx]=0
        V=V+D; q=~(bd&~sym)&~fx; P=S.project(V[q],f,2); 
        s=sym[q]; P[s,2]=0; V[q]=P
    return V
def clip(V,T,g,f=None,snap=.18):
    """separe la partie g<0 de la partie g>0 ; les points du bord sont communs. g : valeurs aux sommets, ou fonction"""
    fn=g if callable(g) else None; g=g(V).astype(float) if fn else np.array(g,float); V=V.copy()
    # attire vers la coupe les sommets tres proches, pour eviter les eclats
    e=np.concatenate([T[:,[0,1]],T[:,[1,2]],T[:,[2,0]]]); c=g[e[:,0]]*g[e[:,1]]<0; e=e[c]; bd=np.zeros(len(V),bool); bd[np.unique(bedges(T))]=1
    t=g[e[:,0]]/(g[e[:,0]]-g[e[:,1]])
    for (a,b),q in zip(e,t):
        for i,j,w in((a,b,q),(b,a,1-q)):
            if w<snap and g[i]!=0 and not bd[i]: V[i]=V[i]+(V[j]-V[i])*w; g[i]=0
    cache={}; add=[]; n0=len(V)
    def mid(a,b):
        k=(a,b) if a<b else (b,a)
        if k not in cache:
            q=g[a]/(g[a]-g[b]); p=V[a]+(V[b]-V[a])*q
            if f is not None and not(bd[a] and bd[b]): p=S.project(p[None],f,2)[0]
            cache[k]=n0+len(add); add.append(p)
        return cache[k]
    A,Bo=[],[]
    for t3 in T:
        s=np.sign(g[t3]); 
        if (s<=0).all(): A.append(t3); continue
        if (s>=0).all(): Bo.append(t3); continue
        if (s==0).any():
            k=int(np.argmax(s==0)); a,b,c=t3[k],t3[(k+1)%3],t3[(k+2)%3]; m=mid(b,c)
            (A if g[b]<0 else Bo).append((a,b,m)); (A if g[c]<0 else Bo).append((a,m,c)); continue
        k=next(k for k in range(3) if s[k]!=s[(k+1)%3] and s[k]!=s[(k+2)%3]); a,b,c=t3[k],t3[(k+1)%3],t3[(k+2)%3]; p,q=mid(a,b),mid(a,c)
        X,Y=(A,Bo) if g[a]<0 else (Bo,A); X.append((a,p,q)); Y+= [(p,b,c),(p,c,q)]
    V=np.vstack([V,np.array(add)]) if add else V
    r=[]
    for X in(A,Bo): r.append(compact(V,np.array(X,int).reshape(-1,3)) if len(X) else (np.zeros((0,3)),np.zeros((0,3),int)))
    return r
def smoothpoly(P,n=10,r=1):
    """contour ferme lisse par des points"""
    from scipy.interpolate import splprep,splev
    P=np.asarray(P,float); q=np.vstack([P,P[:1]]); t,_=splprep(q.T,s=0,per=1); return np.array(splev(np.linspace(0,1,len(P)*n,endpoint=False),t)).T
def rounded(P,r,n=6):
    """polygone aux coins arrondis de rayon r (nombre ou liste)"""
    P=np.asarray(P,float); m=len(P); r=np.broadcast_to(r,(m,)); out=[]
    for i in range(m):
        a,b,c=P[i-1],P[i],P[(i+1)%m]; u,v=(a-b),(c-b); lu,lv=np.linalg.norm(u),np.linalg.norm(v); u,v=u/lu,v/lv
        th=np.arccos(np.clip(u@v,-1,1)); d=min(r[i]/np.tan(th/2),lu*.48,lv*.48)
        for t in np.linspace(0,1,n+1): out.append((1-t)**2*(b+u*d)+2*t*(1-t)*b+t*t*(b+v*d))
    return np.array(out)
def psdf(poly,p):
    """distance signee a un polygone, negative dedans ; p (...,2)"""
    P=np.asarray(poly,float); Q=np.roll(P,-1,0); sh=p.shape[:-1]; p=p.reshape(-1,2); out=np.zeros(len(p))
    for s in range(0,len(p),20000):
        q=p[s:s+20000][:,None]; e=(Q-P)[None]; w=q-P[None]; t=np.clip((w*e).sum(-1)/np.maximum((e*e).sum(-1),1e-12),0,1); d=np.linalg.norm(w-e*t[...,None],axis=-1).min(1)
        y,x=q[...,1],q[...,0]; c=((P[None,:,1]>y)!=(Q[None,:,1]>y))&(x<(Q-P)[None,:,0]*(y-P[None,:,1])/np.where((Q-P)[:,1]==0,1e-12,(Q-P)[:,1])[None]+P[None,:,0])
        out[s:s+20000]=np.where(c.sum(1)%2==1,-d,d)
    return out.reshape(sh)
def normals(V,T):
    n=np.cross(V[T[:,1]]-V[T[:,0]],V[T[:,2]]-V[T[:,0]]); N=np.zeros_like(V)
    for i in range(3): np.add.at(N,T[:,i],n)
    return N/np.maximum(np.linalg.norm(N,axis=1),1e-12)[:,None]
def wall(V,T,offset,keep=None):
    """bande qui prolonge le bord de (V,T) : chaque point du bord avance de offset(points, normales) (liste d'etapes)"""
    N=normals(V,T); OV,OT=[],[]
    for l in loops(T):
        l=np.array(l)
        if keep is not None and not keep(V[l]).any(): continue
        m=keep(V[l]) if keep is not None else np.ones(len(l),bool)
        rings=[V[l]]+[np.asarray(o(V[l],N[l])) for o in offset]; n=len(l); b=sum(len(x) for x in OV); OV+=rings
        for k in range(len(rings)-1):
            for i in range(n):
                j=(i+1)%n
                if not(m[i] and m[j]): continue
                a,bb=b+k*n+i,b+k*n+j; OT+=[(a,a+n,bb),(bb,a+n,bb+n)]
    return (np.vstack(OV),np.array(OT)) if OV else (np.zeros((0,3)),np.zeros((0,3),int))
def join(*ms):
    V,T,n=[],[],0
    for v,t in ms:
        if len(v): V.append(v); T.append(np.asarray(t)+n); n+=len(v)
    return np.vstack(V),np.vstack(T)
def mirror(V,T): return V*[1,1,-1],np.asarray(T)[:,::-1]
