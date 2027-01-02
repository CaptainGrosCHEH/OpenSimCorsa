"""Images de la speciale (lc-*.png). Usage : tex.py DOSSIER"""
import sys,os,numpy as np
from PIL import Image,ImageDraw,ImageFont
from scipy.ndimage import gaussian_filter as gf,gaussian_filter1d as g1
O=sys.argv[1];NM='../../tracks/circuit/magny-cours';rg=np.random.default_rng(7);os.makedirs(O,exist_ok=True)
def n(h,w,s): a=gf(rg.standard_normal((h,w)),s,mode='wrap');return a/a.std()
def save(a,f): Image.fromarray(np.clip(a,0,255).astype(np.uint8)).save(f'{O}/lc-{f}.png',optimize=True)
def relief(h,f,force):
    gx=(np.roll(h,-1,1)-np.roll(h,1,1))*force;gy=(np.roll(h,-1,0)-np.roll(h,1,0))*force;m=np.stack([-gx,gy,np.ones_like(h)],-1);m/=np.linalg.norm(m,axis=-1,keepdims=True);save(m*127.5+128,f+'-relief')
# --- route : calcaire blanc casse, deux traces de roues, cailloux au milieu et sur les bords. Largeur de l'image : 5,7 m ; longueur : 12 m
H,Wd=1024,2048;y=((np.arange(H)+.5)/H-.5)*5.7;Y=np.repeat(y[:,None],Wd,1)+g1(rg.standard_normal(Wd),90,mode='wrap')[None]*.6
roue=np.exp(-((np.abs(Y)-.78)/.42)**2);cord=np.exp(-((np.abs(Y)-1.75)/.42)**2)   # traces balayees et gravier pousse : comme looseAtStart() dans surface.cpp du moteur
mil=np.exp(-(Y/.34)**2);b=np.clip((np.abs(Y)-1.95)/.9,0,1)
def cailloux(s,seuil): a=n(H,Wd,s);return np.clip((a-seuil)*1.6,0,1)
c1=cailloux(2.2,1.0)*(1-roue*.85);c2=cailloux(4.,1.5)*(.7*mil+cord*1.15+b*.8+.05)*(1-roue*.8);fin=n(H,Wd,.8);moy=n(H,Wd,9.)
h=c1*1.0+c2*2.0+fin*.22-roue*1.1+moy*.25
base=np.array((203,192,170.));col=base+(fin*6+moy*4)[...,None]+(c1*17+c2*20)[...,None]*np.array((1,1,1.02))+((cord+mil*.6)*n(H,Wd,2.6)*9)[...,None]-(roue*(34+n(H,Wd,30)*5))[...,None]*np.array((.85,1,1.15))+((cord+mil)*7)[...,None]
omb=np.clip(gf(h,3)-h,0,None);col-=(omb*26)[...,None]
t=np.clip(b*2.3+n(H,Wd,14)*.42+n(H,Wd,4)*.2-1.05,0,1)[...,None];col=col*(1-t*.9)+(np.array((112,118,66.))+(n(H,Wd,1.3)*15)[...,None])*t*.9   # herbe qui gagne les bords
t=np.clip(mil*1.1+n(H,Wd,22)*.45-1.05,0,1)[...,None];col=col*(1-t*.5)+(np.array((138,132,90.))+(n(H,Wd,1.3)*13)[...,None])*t*.5
save(col,'terre');relief(h,'terre',.55);save(np.clip(26+roue*10+n(H,Wd,20)*4,0,255),'terre-brillance');save(col[700:,:324],'bord')
# grandes nuances, multipliees : passages plus bruns, plus humides
a=.93+n(128,2048,26)*.045+n(128,2048,7)*.02;save((np.clip(a,.72,1)[...,None]*np.array((1,.985,.955))*255),'nuance')
# --- herbe de base (celle de Magny-Cours)
Image.open(f'{NM}/nm-grass.png').save(f'{O}/lc-herbe.png')
# --- arbres : ceux de Magny-Cours (circuit Jarama, L. Vergara), recolores
def teinte(src,dst,f):
    for s in ('','-hiver','-automne','-printemps'):
        im=np.asarray(Image.open(f'{NM}/nm-tree-{src}_n{s}.png').convert('RGBA'),float).copy();im[...,:3]=f(im[...,:3],s);Image.fromarray(np.clip(im,0,255).astype(np.uint8)).save(f'{O}/lc-{dst}_n{s}.png',optimize=True)
g_=lambda c:c.mean(-1,keepdims=True)
teinte('a','arbre-a',lambda c,s:c*(.95,1.02,.85) if s in('','-printemps') else c)
teinte('b','arbre-b',lambda c,s:(c*.55+g_(c)*.45)*(.74,.80,.70) if s in('','-printemps') else c)
im=np.asarray(Image.open(f'{NM}/nm-tree-c_n.png').convert('RGBA'),float).copy();im[...,:3]=g_(im[...,:3])*(.86,1.12,.78)*1.15+(2,6,4);Image.fromarray(np.clip(im,0,255).astype(np.uint8)).save(f'{O}/lc-pin_n.png',optimize=True)
for s in ('','-hiver','-automne','-printemps'):
    im=Image.open(f'{O}/lc-arbre-a_n{s}.png');w,h_=im.size;im.crop((0,int(h_*.02),w,int(h_*.78))).resize((256,256),Image.LANCZOS).save(f'{O}/lc-buisson_n{s}.png',optimize=True)
# --- herbes hautes
S=4;im=Image.new('RGBA',(512*S,128*S),(150,142,92,0));d=ImageDraw.Draw(im)
for i in range(620):
    x=rg.uniform(0,512)*S;l=rg.uniform(28,118)*S*(1 if rg.random()<.3 else .62);q=rg.uniform(-.35,.35)*l;c=np.array((rg.uniform(112,176),rg.uniform(118,160),rg.uniform(58,98)))*rg.uniform(.75,1.05);P=[(x+q*t*t+k,128*S-l*t) for t,k in ((0,0),(.35,0),(.7,0),(1,0))]
    for dx in (-512*S,0,512*S): d.line([(u+dx,v) for u,v in P],fill=(*map(int,c),255),width=int(rg.uniform(1.3,2.4)*S))
im.resize((512,128),Image.LANCZOS).save(f'{O}/lc-hautes_n.png',optimize=True)
# --- cloture : deux poteaux par image, trois fils
im=Image.new('RGBA',(512,256),(120,112,98,0));d=ImageDraw.Draw(im)
for v in (38,104,170): d.line([(0,v),(512,v+2)],fill=(122,118,110,255),width=4)
for u in (8,264): d.rectangle((u,8,u+15,256),fill=(118,104,84,255));d.rectangle((u,8,u+5,256),fill=(140,126,104,255))
im.save(f'{O}/lc-cloture_n.png',optimize=True)
# --- panneaux
F=lambda t:ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',t)
def texte(d,x,y,t,f,c): b=d.textbbox((0,0),t,font=f);d.text((x-(b[2]+b[0])/2,y-(b[3]+b[1])/2),t,font=f,fill=c)
def pan(nm,fond,des,t=(256,256)): im=Image.new('RGB',t,fond);d=ImageDraw.Draw(im);des(d,im);im.save(f'{O}/lc-p-{nm}.png',optimize=True)
J,R,N_,B_=(244,204,30),(206,38,34),(24,24,26),(242,242,238)
def damier(d,im):
    d.rectangle((6,6,249,249),outline=N_,width=6)
    for i in range(6):
        for j in range(4):
            if (i+j)%2==0: d.rectangle((44+i*28,72+j*28,71+i*28,99+j*28),fill=N_)
def horloge(d,im): d.rectangle((6,6,249,249),outline=N_,width=6);d.ellipse((58,58,198,198),outline=N_,width=14);d.line((128,128,128,82),fill=N_,width=12);d.line((128,128,164,128),fill=N_,width=12)
def drapeau(d,im): d.rectangle((6,6,249,249),outline=B_,width=6);d.line((84,52,84,212),fill=B_,width=12);d.polygon([(90,54),(190,74),(178,100),(192,128),(90,124)],fill=B_)
pan('horloge',R,horloge);pan('depart',R,drapeau);pan('damier-jaune',J,damier);pan('damier-rouge',R,damier)
pan('stop',R,lambda d,i:(d.rectangle((6,6,249,249),outline=B_,width=6),texte(d,128,128,'STOP',F(76),B_)))
for k in range(1,5): pan(f'km{k}',B_,lambda d,i:texte(d,128,64,f'{k} km',F(72),N_),(256,128))
def fl(sens):
    def f(d,im):
        for i in range(2):
            x=70+i*116;d.polygon([(x+30*sens,64),(x-34*sens,18),(x-34*sens,46),(x-4*sens,64),(x-34*sens,82),(x-34*sens,110)],fill=R)
    return f
pan('gauche',B_,fl(-1),(256,128));pan('droite',B_,fl(1),(256,128))
def barree(d,im): d.rectangle((5,5,506,130),outline=R,width=10);texte(d,256,68,'ROUTE BARRÉE',F(52),N_)
pan('barree',B_,barree,(512,136))
def band(nm,t,c):
    im=Image.new('RGB',(1024,160),c);d=ImageDraw.Draw(im);texte(d,512,80,t,F(104),B_)
    for u in (0,960):
        for i in range(4):
            for j in range(10): d.rectangle((u+i*16,j*16,u+i*16+15,j*16+15),fill=N_ if (i+j)%2==0 else B_)
    im.save(f'{O}/lc-a-{nm}.png',optimize=True)
band('depart','DÉPART',(24,92,170));band('arrivee','ARRIVÉE',(190,40,36))
uni=lambda c,f,k=3,s=1:save(np.zeros((64,64,3))+c+n(64,64,s)[...,None]*k,f)
uni((150,152,152),'gris');uni((126,106,80),'bois',9,2);uni((32,92,164),'arche');uni((228,230,230),'blanc');uni((38,46,54),'vitre')
# botte de paille : brins serres, deux ficelles
a=n(256,256,1.1)*13+gf(rg.standard_normal((256,256)),(.7,6),mode='wrap')*70;c=np.array((206,176,98.))+a[...,None]*np.array((1,.95,.7));c[:,62:67]=(70,96,150);c[:,188:193]=(70,96,150);u=np.minimum(np.arange(256),255-np.arange(256));e=np.minimum(u[None],u[:,None]);c*=(.62+.38*np.clip(e/18,0,1))[...,None];save(c,'paille')
a=np.zeros((16,128,3))+B_;a[:,:64]=R;save(a,'rubalise')
# public : huit silhouettes habillees, dessinees
im=Image.new('RGBA',(1024,512),(110,100,90,0));d=ImageDraw.Draw(im);VET=[(188,48,44),(44,82,150),(232,228,220),(52,60,66),(222,150,40),(62,112,70),(96,70,120),(214,214,80)];PAN=[(48,58,86),(60,60,62),(120,104,80),(40,44,52)];PEAU=[(214,170,140),(188,140,108),(228,188,160),(120,84,62)];CH=[(54,40,30),(96,70,44),(30,26,24),(170,140,92)]
for k in range(8):
    x=64+k*128;p=PAN[k%4];v=VET[k];s=PEAU[k%4];w=rg.uniform(.92,1.1)
    for g in (-1,1): a_=sorted((x+g*3,x+g*30*w));d.polygon([(x+g*3,270),(x+g*30*w,270),(x+g*27,490),(x+g*9,490)],fill=(*p,255));d.ellipse((x+g*18-15,484,x+g*18+15,508),fill=(44,40,38,255))
    d.rounded_rectangle((x-33*w,112,x+33*w,292),16,fill=(*v,255));o=tuple(int(c*.8) for c in v)
    for g in (-1,1):
        if k in (1,5): d.line([(x+g*32*w,128),(x+g*46,92),(x+g*26,42)],fill=(*o,255),width=18,joint='curve');d.ellipse((x+g*26-9,28,x+g*26+9,46),fill=(*s,255))
        elif k in (2,6): d.line([(x+g*32*w,128),(x+g*44,200),(x+g*8,216)],fill=(*o,255),width=18,joint='curve')
        else: d.line([(x+g*34*w,126),(x+g*42,204),(x+g*38,272)],fill=(*o,255),width=18,joint='curve');d.ellipse((x+g*38-9,266,x+g*38+9,286),fill=(*s,255))
    d.rectangle((x-9,92,x+9,118),fill=(*s,255));d.ellipse((x-21,44,x+21,102),fill=(*s,255));d.pieslice((x-23,38,x+23,92),180,360,fill=(*(CH[k%4] if k%3 else VET[(k+3)%8]),255))
a=np.asarray(im.resize((512,256),Image.LANCZOS),float).copy();a[...,:3]*=(1+n(256,512,5)*.07)[...,None];Image.fromarray(np.clip(a,0,255).astype(np.uint8)).save(f'{O}/lc-gens_n.png',optimize=True)
# fourgon blanc vu de cote
im=Image.new('RGBA',(1024,480),(210,212,212,0));d=ImageDraw.Draw(im);d.polygon([(20,40),(40,14),(790,14),(905,220),(1004,262),(1010,400),(14,400)],fill=(226,228,228,255));d.polygon([(700,48),(778,48),(868,214),(700,214)],fill=(40,50,58,255));d.line((690,30,690,396),fill=(170,172,172,255),width=4);d.line((380,30,380,396),fill=(186,188,188,255),width=3);d.rectangle((14,360,1010,400),fill=(70,72,74,255));d.rectangle((30,250,1000,270),fill=(206,38,34,255))
for x in (210,842): d.ellipse((x-74,330,x+74,478),fill=(26,26,28,255));d.ellipse((x-40,364,x+40,444),fill=(150,152,154,255))
im.resize((512,240),Image.LANCZOS).save(f'{O}/lc-camion-cote_n.png',optimize=True)
# ferme
a=np.array((196,182,156.))+(n(256,256,2)*6+n(256,256,14)*9)[...,None];a[90:170,96:160]=(74,68,62);a[:,:3]-=8;save(a,'mur')
a=np.array((148,82,60.))+(n(256,256,1.5)*8+n(256,256,10)*8)[...,None];a[::16]-=34;a[1::16]-=16
for i in range(16): a[i*16:i*16+16,(i%2)*8::16]-=16
save(a,'tuiles')
# pylone en treillis
im=Image.new('RGBA',(512,1024),(128,134,138,0));d=ImageDraw.Draw(im);c=(112,118,122,255);L=lambda y:10+74*(y/1023)**1.35
ys=[30,90,150,215,285,360,440,530,630,745,875,1020]
for g in (-1,1): d.line([(256+g*L(y_),y_) for y_ in ys],fill=c,width=9)
for a_,b_ in zip(ys[:-1],ys[1:]): d.line((256-L(a_),a_,256+L(b_),b_),fill=c,width=5);d.line((256+L(a_),a_,256-L(b_),b_),fill=c,width=5);d.line((256-L(b_),b_,256+L(b_),b_),fill=c,width=5)
for y_,w in ((120,170),(215,245),(310,190)):
    for g in (-1,1): d.polygon([(256,y_-26),(256+g*w,y_),(256,y_+12)],outline=c,width=6);d.line((256+g*w,y_,256+g*w,y_+34),fill=(70,84,80,255),width=7)
im.save(f'{O}/lc-pylone_n.png',optimize=True)
