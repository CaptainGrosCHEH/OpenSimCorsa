import numpy as np
from axe import load,resample
from shapely.geometry import LinearRing,LineString,Point
from scipy.ndimage import gaussian_filter1d as g
A,B=load()
a=LinearRing(A);b=LinearRing(B)
# direction de course = sens de B
m,l=resample(B,2)
tr=np.roll(m,-1,0)-np.roll(m,1,0)
def nrm(P):
    t=np.roll(P,-2,0)-np.roll(P,2,0);t/=np.hypot(*t.T)[:,None];return t,np.c_[-t[:,1],t[:,0]]
from scipy.spatial import cKDTree
a1,_=resample(A,.5)
d,i=cKDTree(a1).query(m); m=(m+a1[i])/2
m,l=resample(m,2)
for it in range(8):
    s=6 if it<4 else 3
    m=np.c_[g(m[:,0],s/2,mode='wrap'),g(m[:,1],s/2,mode='wrap')];m,l=resample(m,2)
    t,n=nrm(m);out=[];W=[]
    for p,q in zip(m,n):
        ln=LineString([p-q*16,p+q*16]);v=[]
        for r in (a,b):
            x=ln.intersection(r);pts=[x] if x.geom_type=='Point' else list(getattr(x,'geoms',[]))
            v.append([np.dot(np.array([z.x,z.y])-p,q) for z in pts if z.geom_type=='Point'])
        if v[0] and v[1]:
            u=min(v[0],key=abs);w=min(v[1],key=abs)
            out.append(p+q*np.clip((u+w)/2,-4,4));W.append(abs(u-w))
        else: out.append(p);W.append(np.nan)
    m=np.array(out)
print('longueur',l,'largeur med',np.nanmedian(W),np.nanpercentile(W,[2,10,50,90,98]),np.isnan(W).sum())
np.save('axe.npy',m);np.save('larg.npy',np.array(W))
