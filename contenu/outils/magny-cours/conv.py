import numpy as np,os,importlib
import alt_url as A
q,P,H=A.axis(1.0);L0=A.L.sum()
f=np.load('fit2.npz');A.k,A.L=f['k'],f['L'];A.x,A.y,A.a=f['x0'];q2,P2,H2=A.axis(1.0);L2=A.L.sum()
from scipy.spatial import cKDTree
d,i=cKDTree(P).query(P2);so=q[i].astype(float);so=np.where((q2<50)&(so>4000),so-L0,so);so=np.where((q2>4300)&(so<100),so+L0,so)
# affine : projection
t=np.c_[np.cos(H[i]),np.sin(H[i])];so=so+np.sum((P2-P[i])*t,1);so=np.maximum.accumulate(so)
lat=np.sum((P2-P[i])*np.c_[-np.sin(H[i]),np.cos(H[i])],1);so=so-so[0]*(1-q2/q2[-1]);sn=q2
u=np.r_[True,np.diff(so)>1e-3];np.save('conv.npy',np.c_[np.r_[so[u],L0],np.r_[sn[u],L2],np.r_[lat[u],lat[0]]]);print('ancien',L0,'nouveau',L2,'decalage max',np.abs(so-sn).max(),d.max())
