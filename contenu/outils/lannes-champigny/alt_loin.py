"""Altitudes loin de la route : maille de 480 m jusqu'a 3,5 km, puis l'horizon (20 directions, 1,5 a 15 km de plus)."""
import numpy as np
from pyproj import Transformer
T=Transformer.from_crs(2154,4326,always_xy=True);R=Transformer.from_crs(4326,2154,always_xy=True)
P=np.loadtxt('axe_ign.txt')[:,:2];C=np.array([873900.,6760200.])
gx,gy=np.meshgrid(np.arange(C[0]-3840,C[0]+3841,480.),np.arange(C[1]-3840,C[1]+3841,480.));G=np.c_[gx.ravel(),gy.ravel()]
D=np.array([np.hypot(*(P-g).T).min() for g in G]);G=G[(D>620)&(np.hypot(*(G-C).T)<4100)]
a=np.arange(20)*np.pi/10;H=np.array([C+d*np.array([np.sin(t),np.cos(t)]) for t in a for d in(4800,7000,10000,15000)])
Q=np.vstack([G,H]);lo,la=T.transform(*Q.T);lo=np.round(lo,4);la=np.round(la,4);np.save('loin.npy',np.c_[R.transform(lo,la)]);print(len(G),len(H))
for i in range(0,len(Q),150): print('resource=ign_rge_alti_wld&delimiter=,&zonly=true&lon='+','.join('%.4f'%v for v in lo[i:i+150])+'&lat='+','.join('%.4f'%v for v in la[i:i+150]))
