"""Axe de la piste (axis) et adresses a ouvrir pour lire les altitudes de l'IGN. FIT=fit-v1.npz pour le premier axe."""
import numpy as np
from pyproj import Transformer
T=Transformer.from_crs(2154,4326,always_xy=True)
z=np.load(__import__('os').environ.get('FIT','fit.npz'));k,L=z['k'],z['L'];x,y,a=z['x0']
def axis(ds=1.0):
    P=[];H=[];px,py,pa=x,y,a
    s=0;S=np.r_[0,np.cumsum(L)];q=np.arange(0,S[-1],ds)
    for i in range(len(L)):
        for u in q[(q>=S[i])&(q<S[i+1])]-S[i]:
            m=pa+k[i]*u/2;c=u*np.sinc(k[i]*u/2/np.pi);P.append((px+c*np.cos(m),py+c*np.sin(m)));H.append(pa+k[i]*u)
        m=pa+k[i]*L[i]/2;c=L[i]*np.sinc(k[i]*L[i]/2/np.pi);px+=c*np.cos(m);py+=c*np.sin(m);pa+=k[i]*L[i]
    return q,np.array(P),np.array(H)
def url(P):
    lo,la=T.transform(P[:,0]+712000,P[:,1]+6640000)
    return 'https://data.geopf.fr/altimetrie/1.0/calcul/alti/rest/elevation.json?resource=ign_rge_alti_wld&delimiter=,&zonly=true&lon='+','.join('%.5f'%v for v in lo)+'&lat='+','.join('%.5f'%v for v in la)
if __name__=='__main__':
    q,P,H=axis(S:=L.sum()/150)
    print(len(P));print(url(P[:150]))
    gx,gy=np.meshgrid(np.arange(-100,1201,100),np.arange(-400,1201,100))
    print(gx.shape);print(url(np.c_[gx.ravel(),gy.ravel()]))
