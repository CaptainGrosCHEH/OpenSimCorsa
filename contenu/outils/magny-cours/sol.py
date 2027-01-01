"""Teintes du sol, multipliees par nm-grass.png : nm-sol-pres.png (900 x 1260 m, depuis la photo aerienne de l'IGN)
   et nm-sol-loin.png (parcelles inventees). L'herbe de la photo (septembre 2023, tres seche) est reverdie."""
import sys,numpy as np
from PIL import Image
from scipy.ndimage import median_filter,distance_transform_edt as edt
from shapely import contains_xy
import pickle
from terres import *
O=sys.argv[1];CO=pickle.load(open('../../../.travail/corr.pkl','rb'))
B=np.array((186.,186.,162.))                                # teinte moyenne de nm-grass.png
def ecrire(c,f): Image.fromarray(np.clip(c/B*255,0,255).astype(np.uint8)).save(f'{O}/{f}',optimize=True)
def saisons(c,f):
    # seules les parties vertes ou seches changent
    from PIL import Image as I
    p=np.clip((c[...,1]-c[...,2]-14)/18,0,1)[...,None];L=c.mean(-1,keepdims=True)
    for s,t,k in (('hiver',(1.04,1.03,.80),.62),('automne',(1.05,1.10,.68),.5),('printemps',(.92,1.22,.58),.7)):
        q=c*(1-p*k)+L*np.array(t)*p*k;a=np.clip(q/B*255,0,255).astype(np.uint8);im=I.fromarray(a);im.resize((im.width//2,im.height//2),I.BOX).save(f'{O}/{f[:-4]}-{s}.png',optimize=True)
def herbe(x,y):
    a=1/(1+np.exp(-(bruit(x,y,1.6,2)*1.5+bruit(x,y,.9,1)*.9-.55)))[...,None]      # taches seches
    v=np.array((104,122,62.))*(1+.06*bruit(x,y,.5,0))[...,None];s=np.array((158,148,98.))*(1+.05*bruit(x,y,.6,0))[...,None]
    return v*(1-a*.8)+s*a*.8
# --- pres
W_,H_=1536,2150;X,Y=np.meshgrid(100+(np.arange(W_)+.5)/W_*900,1060-(np.arange(H_)+.5)/H_*1260)
im=np.asarray(Image.open('ortho.jpg').resize((W_,H_),Image.LANCZOS)).astype(float);r,g,b=im[...,0],im[...,1],im[...,2];L=im.mean(-1)
vide=edt(L>4)<1;vide=edt(~vide)<4
veg=(r>b+12)&(L<165)|((g>b+4)&(g>=r-6)&(L<110))
clair=(L>172)&~((abs(X-530)<0))                                                       # vehicules, tentes, toits
h=herbe(X,Y);grain=(L/np.clip(gf(L,9),30,None)).clip(.6,1.3)[...,None]
arbre=(veg&(L<78))[...,None]
c=im*(1.02,.97,.90)                                                                   # la photo tire un peu sur le bleu
v=gf(veg.astype(float),1.)[...,None];c=c*(1-v)+h*(.55+.45*grain)*v
c=np.where(arbre,np.array((62,78,44.))*grain,c)
dans=contains_xy(CO,X,Y);p,bord,_=parcelle(X,Y)
c=np.where((dans&~veg)[...,None],h,c);c=np.where((clair&~dans)[...,None],gf(c,(5,5,0))*.72+h*.25,c)
d=np.clip(edt(~vide)/25,0,1)[...,None];q=p*.5+h*.5;c=c*d+q*(1-d)
ecrire(c,'nm-sol-pres.png');saisons(c,'nm-sol-pres.png')
# --- loin
n=1024;X,Y=np.meshgrid(-1400+(np.arange(n)+.5)/n*3900,2500-(np.arange(n)+.5)/n*4300)
p,bord,_=parcelle(X,Y);c=p*(1+.05*bruit(X,Y,9.,1))[...,None];c=np.where((bord<4)[...,None],(70,88,48),c);c=np.where(bois(X,Y)[...,None],(66,82,46),c)
c=c*.9+c.mean(-1,keepdims=True)*.1;ecrire(c,'nm-sol-loin.png');saisons(c,'nm-sol-loin.png')
