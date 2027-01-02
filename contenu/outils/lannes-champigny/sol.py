"""Couleurs du sol, multipliees par lc-herbe.png : lc-sol-pres.png (photo de l'IGN, 3700 x 4000 m) et lc-sol-loin.png (champs inventes, vrai lac).
La photo est eclaircie et reverdie ; sous les arbres, sol de foret. Les saisons changent les parties vertes."""
import sys,numpy as np
from PIL import Image,ImageDraw
from scipy.ndimage import gaussian_filter as gf,binary_dilation
sys.path.insert(0,'../magny-cours')
from terres import parcelle,bruit,bois
O=sys.argv[1];B=np.array((186.,186.,162.))
def ecrire(c,f,t=None):
    im=Image.fromarray(np.clip(c/B*255,0,255).astype(np.uint8));im=im.resize(t,Image.LANCZOS) if t else im;im.save(f'{O}/{f}',optimize=True)
def saisons(c,f,fo=None):
    p=np.clip((c[...,1]-c[...,2]-14)/18,0,1)[...,None];L=c.mean(-1,keepdims=True)
    for s,t,k in (('hiver',(1.07,1.02,.74),.88),('automne',(1.05,1.10,.68),.5),('printemps',(.94,1.14,.66),.6)): q=c*(1-p*k)+L*np.array(t)*p*k;q=q if fo is None else q*(1-fo)+c*np.array({'hiver':(.98,.97,.97),'automne':(1.28,1.02,.78),'printemps':(.96,1.03,.95)}[s])*fo;ecrire(q,f'{f[:-4]}-{s}.png',(c.shape[1]//2,c.shape[0]//2))
# cadre : Lambert 93 x 872100-875800, y 6758200-6762200 ; la photo couvre 871900-875700, 6758300-6762300
im=Image.open('ortho.jpg').convert('RGB');g=Image.new('RGB',(2960,3200));g.paste(im,(-160,-80));W,H=1850,2000;a=np.asarray(g.resize((W,H),Image.LANCZOS),float)
X,Y=np.meshgrid(100+(np.arange(W)+.5)*2,4200-(np.arange(H)+.5)*2);vide=a.sum(-1)<12;vide=binary_dilation(vide&(gf(vide.astype(float),3)>.8),iterations=6)
b=np.load('bois.npz')['foret'];m=Image.fromarray((b*255).astype('uint8')).resize((3800,4000),Image.BILINEAR);q=Image.new('L',(3700,4000));q.paste(m,(-200,-100));fo=np.clip(gf(np.asarray(q.resize((W,H),Image.BOX),float)/255,1.2)*1.6-.2,0,1)[...,None]
# teintes de la photo de l'IGN, a peine eclaircies, voile bleu retire
c=a*np.array((1.14,1.10,.86));r,v,bl=a[...,0],a[...,1],a[...,2];ve=np.clip((v-r+3)/12,0,1)[...,None];L=a.mean(-1,keepdims=True)
c=c*(1-ve*.75)+(L*np.array((1.08,1.20,.72))+4)*ve*.75
c=np.minimum(c,188);sf=np.array((116,103,69.))*(1+.10*bruit(X,Y,3.,1)+.08*bruit(X,Y,1.3,0))[...,None];c=c*(1-fo)+sf*fo
p,bord,_=parcelle(X,Y);p=np.where(((bord<4)|bois(X,Y))[...,None],(72,88,50),p)*.78;k=gf(vide.astype(float),4)[...,None].clip(0,1);c=c*(1-k)+p*k
ecrire(c,'lc-sol-pres.png');saisons(c,'lc-sol-pres.png',fo)
# loin : x, y de -2600 a 6400
n=1024;X,Y=np.meshgrid(-2600+(np.arange(n)+.5)/n*9000,6400-(np.arange(n)+.5)/n*9000);p,bord,_=parcelle(X,Y);c=p*(1+.05*bruit(X,Y,9.,1))[...,None];c=np.where((bord<5)[...,None],(70,88,48),c);c=np.where(bois(X,Y)[...,None],(66,82,46),c)*.78
im=Image.fromarray(c.astype('uint8'));d=ImageDraw.Draw(im);e=lambda P:[((x-872000+2600)/9000*n,(6400-(y-6758000))/9000*n) for x,y in P]
d.polygon(e(((875880,6760140),(876350,6760000),(876560,6759820),(877000,6759760),(877500,6759900),(877500,6759650),(877050,6759560),(876800,6759400),(876500,6759420),(876150,6759560),(875870,6759780))),fill=(74,104,116))
c=np.asarray(im,float);ecrire(c,'lc-sol-loin.png');saisons(c,'lc-sol-loin.png')
