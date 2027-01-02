"""Horizon : vue a 360 degres calculee depuis le relief de l'IGN (z/loin.txt : 20 directions, 4 distances).
   Les champs, haies et bois sont inventes, le relief est vrai. Ecrit background-sky.png et background-sky.ac."""
import sys,numpy as np
from PIL import Image
from scipy.interpolate import CubicSpline
sys.path.insert(0,'../magny-cours')
from terres import *
O=sys.argv[1];W,H=8192,512;R=3500.;ZB,ZT=-190.,130.        # bande du cylindre, en metres a 3500 m
OEIL=430.;ZJ=float(sys.argv[2]) if len(sys.argv)>2 else 0.  # altitude de l'oeil ; hauteur de l'horizon dans le jeu
z=np.array([float(v) for v in open('z/loin.txt').read().split(',')][194:]).reshape(20,4)
dist=np.array([0,3500,4800,7000,10000,15000.]);z=np.c_[np.full(20,350.),z[:,0]*.6+140,z]
az=(np.arange(W)+.5)/W*2*np.pi                              # cap, depuis le nord, dans le sens des aiguilles
Z=CubicSpline(np.arange(21)*np.pi/10,np.r_[z,z[:1]],bc_type='periodic')(az)
im=np.zeros((H,W,4),float);haut=np.full(W,H,float);ciel=np.array((196,210,224.))
cime=gf(rg.standard_normal(W),1.6,mode='wrap');cime/=cime.std();c2=gf(rg.standard_normal(W),6,mode='wrap');cime=cime*.6+c2/c2.std()*.8
fin=rg.standard_normal((H,W))*.5+gf(rg.standard_normal((H,W)),1.2)*1.6
for d in np.geomspace(3600,15000,700):
    j=np.searchsorted(dist,d)-1;t=(d-dist[j])/(dist[j+1]-dist[j]);t=t*t*(3-2*t)
    x=1900+d*np.sin(az);y=2200+d*np.cos(az);alt=Z[:,j]*(1-t)+Z[:,j+1]*t+bruit(x,y,90.,2)*4+bruit(x,y,30.,1)*1.2
    c,bord,_=parcelle(x,y);c=c*.82;b=bois(x,y)&(d>1750);haie=(bord<9)&(bruit(x,y,20.,0)>-.5)&(d>1650)
    c=np.where(b[:,None],(58,76,42),np.where(haie[:,None],(66,86,46),c*(1+.05*bruit(x,y,6.,0))[:,None]))
    dent=cime[(np.arange(W)*1+int(d*7))%W]*min(1.,2500/d)
    h=np.where(b,14+2.5*bruit(x,y,9.,0)+2.2*dent,np.where(haie,7+3*bruit(x,y,7.,0)+1.5*dent,0)).clip(0)
    c=c*.9+c.mean(1,keepdims=True)*.1+(4,2,2)
    e=(alt+h-OEIL-d*d/2/6.371e6)/d*R                       # hauteur vue sur le cylindre
    r=(ZT-e)/(ZT-ZB)*H
    v=1-np.exp(-d/11000.);c=c*(1-v)+ciel*v
    lo=np.minimum(haut,r);n=haut-lo;m=int(np.ceil(n.max())) if n.max()>0 else 0
    bas=np.ceil(haut).astype(int)
    for k in range(m+1):
        p=bas-1-k;ok=(p>=np.floor(r))&(p>=0)&(p<H)
        if not ok.any(): break
        i=np.nonzero(ok)[0];q=p[i];g=fin[q,i]*(5+4*(b|haie)[i])*(1-v)
        a=np.clip(q+1-r[i],0,1)[:,None]
        im[q,i,:3]=c[i]+g[:,None];im[q,i,3]=np.maximum(im[q,i,3],a[:,0]*255)
    haut=np.minimum(haut,np.maximum(np.ceil(r),0))
bas=im[...,3]<1
for i in range(H-2,-1,-1): im[i][bas[i]]=np.r_[ciel,0]
Image.fromarray(np.clip(im,0,255).astype(np.uint8),'RGBA').save(f'{O}/background-sky.png',optimize=True)
# saisons : memes teintes que celles du moteur (TrackCover.cpp), a mi-taille
L=(im[...,:3]@np.array((.3,.59,.11)))[...,None];ve=np.clip((im[...,1]-.5*(im[...,0]+im[...,2]))[...,None]/(.1*L+4),0,1)
for s_,c_,k_ in (('hiver',(1.08,1.,.80),.66),('automne',(1.22,1.0,.58),.5),('printemps',(.9,1.24,.56),.35)):
    q=im.copy();q[...,:3]+=(L*np.array(c_)-im[...,:3])*k_*ve
    Image.fromarray(np.clip(q,0,255).astype(np.uint8),'RGBA').resize((W//2,H//2),Image.BOX).save(f'{O}/background-sky-{s_}.png',optimize=True)
# cylindre : x est, y haut, z sud dans le repere du jeu, tourne comme la ligne de depart (repere.txt : cap de l'axe x)
h0=float(open('../../../.travail/cap.txt').read());N=96;o=['AC3Db','MATERIAL "sky" rgb 1 1 1  amb 0.2 0.2 0.2  emis 0 0 0  spec 0.2 0.2 0.2  shi 128  trans 0','OBJECT world','kids 1','OBJECT poly','name "horizon"','texture "background-sky.png"',f'numvert {2*N+2}']
for hh in (ZB+ZJ,ZT+ZJ):
    for i in range(N+1):
        a=np.pi/2-i/N*2*np.pi-h0;o.append(f'{R*np.cos(a):.3f} {hh:.3f} {-R*np.sin(a):.3f}')
o.append(f'numsurf {2*N}')
for i in range(N):
    a,b,c,d=i,i+1,N+2+i,N+1+i;u,v=i/N,(i+1)/N
    for t in (((a,u,0),(d,u,1),(c,v,1)),((a,u,0),(c,v,1),(b,v,0))): o.append('SURF 0x30\nmat 0\nrefs 3\n'+'\n'.join(f'{p} {s:.6f} {w}' for p,s,w in t))
o.append('kids 0');open(f'{O}/background-sky.ac','w').write('\n'.join(o)+'\n')
