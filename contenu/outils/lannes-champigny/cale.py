"""Cale l'axe de la BD TOPO sur la photo a 0,5 m : en travers, tous les 4 m, on cherche la bande claire du chemin."""
import numpy as np
from PIL import Image
from scipy.ndimage import map_coordinates,gaussian_filter1d,median_filter
from scipy.interpolate import splprep,splev
Image.MAX_IMAGE_PIXELS=None
I=np.asarray(Image.open('/tmp/proche.png').convert('RGB'),float);L=I.mean(2);S=I.max(2)-I.min(2)
P=np.loadtxt('axe_ign.txt')[:,:2]
def ech(P,pas):
    s=np.r_[0,np.cumsum(np.hypot(*np.diff(P,axis=0).T))];t=np.linspace(0,s[-1],int(s[-1]/pas)+1);return np.c_[np.interp(t,s,P[:,0]),np.interp(t,s,P[:,1])]
Q=ech(P,4.);Q=np.c_[gaussian_filter1d(Q[:,0],2,mode='nearest'),gaussian_filter1d(Q[:,1],2,mode='nearest')];Q[0]=P[0];Q[-1]=P[-1]
T=np.gradient(Q,axis=0);T/=np.hypot(*T.T)[:,None];N=np.c_[-T[:,1],T[:,0]]
o=np.arange(-10,10.01,.25);X=Q[:,None]+o[None,:,None]*N[:,None]
c=map_coordinates(L,[(6762300-X[...,1])*2-.5,(X[...,0]-871900)*2-.5],order=1);c=gaussian_filter1d(c,1.5,axis=0)
sat=map_coordinates(S,[(6762300-X[...,1])*2-.5,(X[...,0]-871900)*2-.5],order=1)
E=np.full(len(Q),np.nan);W=E.copy()
for i in range(len(Q)):
    b=np.median(c[i]);k=c[i]-b-6*0
    best=None
    for w in np.arange(2.5,6.1,.25):
        for e in np.arange(-5,5.01,.25):
            d=np.abs(o-e);a=c[i][d<=w/2].mean();h=c[i][(d>w/2+.3)&(d<w/2+2)];v=(a-max(h[o[(d>w/2+.3)&(d<w/2+2)]>e].mean(),h[o[(d>w/2+.3)&(d<w/2+2)]<e].mean()))*np.sqrt(w)
            if best is None or v>best[0]: best=(v,e,w,a)
    if best[0]>35: E[i]=best[1];W[i]=best[2]
ok=np.isfinite(E);m=median_filter(np.interp(np.arange(len(E)),np.where(ok)[0],E[ok]),9);ok&=np.abs(E-m)<1.
i=np.arange(len(E));e=np.interp(i,i[ok],E[ok]);e=gaussian_filter1d(e,3)
print('vu sur',ok.mean(),'ecart moyen',np.abs(E[ok]).mean(),'largeur mediane',np.median(W[ok]),np.percentile(W[ok],[10,90]))
for k in range(0,len(E),150): j=slice(k,k+150);print(k*4,ok[j].mean().round(2),np.nanmedian(np.where(ok,W,np.nan)[j]))
R=Q+e[:,None]*N;np.savetxt('axe.txt',R,fmt='%.2f')
s=np.hypot(*np.diff(R,axis=0).T).sum();print('longueur',s)
