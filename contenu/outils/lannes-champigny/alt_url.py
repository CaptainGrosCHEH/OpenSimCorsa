"""Points d'altitude a demander a l'IGN : profil tous les 12 m (LiDAR HD), travers a 30 et 80 m, maille de 120 m autour.
Ecrit pts.npy (x y famille) et affiche les adresses ; les reponses sont recopiees dans z/NN.txt, dans le meme ordre."""
import numpy as np, sys
from pyproj import Transformer
T=Transformer.from_crs(2154,4326,always_xy=True);R=Transformer.from_crs(4326,2154,always_xy=True)
P=np.loadtxt('axe_ign.txt')
s=np.r_[0,np.cumsum(np.hypot(*np.diff(P[:,:2],axis=0).T))]
at=lambda t:np.c_[np.interp(t,s,P[:,0]),np.interp(t,s,P[:,1])]
t=np.arange(0,s[-1]+1,12.);prof=at(t)
t2=np.arange(0,s[-1]+1,50.);d=at(t2+12)-at(t2-12);d/=np.hypot(*d.T)[:,None];n=np.c_[-d[:,1],d[:,0]]
trav=np.concatenate([at(t2)+o*n for o in(30,-30)]+[(at(t2)+o*n)[::2] for o in(80,-80)])
gx,gy=np.meshgrid(np.arange(872100,875800,120.),np.arange(758300,762200,120.)+6e6);G=np.c_[gx.ravel(),gy.ravel()]
fine=at(np.arange(0,s[-1],15));D=np.array([np.hypot(*(fine-g).T).min() for g in G])
G=G[(D>85)&(D<650)]
g2=G.tolist()
Q=np.vstack([prof,trav,G]);fam=np.r_[np.zeros(len(prof)),np.ones(len(trav)),np.full(len(G),2)]
lo,la=T.transform(*Q.T);lo=np.round(lo,5);la=np.round(la,5)
x,y=R.transform(lo,la);np.save('pts.npy',np.c_[x,y,fam])
print(len(prof),len(trav),len(G),len(Q),file=sys.stderr)
for i in range(0,len(Q),150):
    print(i//150);print('https://data.geopf.fr/altimetrie/1.0/calcul/alti/rest/elevation.json?resource=ign_lidar_hd_mnt_mono_wld&delimiter=,&zonly=true&lon='+','.join('%.5f'%v for v in lo[i:i+150])+'&lat='+','.join('%.5f'%v for v in la[i:i+150]))
