# Champs, prairies et bois autour du circuit : memes couleurs pour le terrain proche et pour l'horizon.
import numpy as np
from scipy.ndimage import gaussian_filter as gf
from scipy.spatial import cKDTree
rg=np.random.default_rng(1961)
_N=[gf(rg.standard_normal((512,512)),s,mode='wrap') for s in (2,5,11)];_N=[a/a.std() for a in _N]
def bruit(x,y,ech,k=0):
    """bruit doux qui se repete tous les ech*512 m"""
    u,v=(x/ech)%512,(y/ech)%512;i,j=u.astype(int),v.astype(int);a,b=u-i,v-j;i2,j2=(i+1)%512,(j+1)%512;N=_N[k]
    return (N[j,i]*(1-a)+N[j,i2]*a)*(1-b)+(N[j2,i]*(1-a)+N[j2,i2]*a)*b
# parcelles : cellules irregulieres de 250 m environ (Nievre : elevage et cereales, haies, bois)
_g=np.arange(-17000,17001,290.);_X,_Y=np.meshgrid(_g,_g);_C=np.c_[_X.ravel(),_Y.ravel()]+rg.uniform(-120,120,(_X.size,2))+(530,400);_T=cKDTree(_C)
PAL=np.array([(104,124,60),(112,130,66),(96,118,58),(122,134,74),(108,122,70),(168,152,104),(178,164,116),(138,126,88),(84,104,52)],float)
_K=rg.choice(len(PAL),len(_C),p=(.17,.15,.14,.13,.11,.1,.07,.05,.08));_V=rg.uniform(.92,1.07,len(_C))
def parcelle(x,y):
    d,i=_T.query(np.c_[x.ravel(),y.ravel()],k=2);c=PAL[_K[i[:,0]]]*_V[i[:,0]][:,None]
    return c.reshape(x.shape+(3,)),((d[:,1]-d[:,0])/2).reshape(x.shape),i[:,0].reshape(x.shape)
def bois(x,y): return bruit(x,y,60.,2)+.35*bruit(x,y,25.,1)>.95
