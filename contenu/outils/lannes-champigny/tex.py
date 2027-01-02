"""Images de la speciale (lc-*.png). Usage : tex.py DOSSIER"""
import sys,os,numpy as np
from PIL import Image,ImageDraw,ImageFont
from scipy.ndimage import gaussian_filter as gf,gaussian_filter1d as g1
O=sys.argv[1];NM='../../tracks/circuit/magny-cours';rg=np.random.default_rng(7);os.makedirs(O,exist_ok=True)
def n(h,w,s): a=gf(rg.standard_normal((h,w)),s,mode='wrap');return a/a.std()
def save(a,f): Image.fromarray(np.clip(a,0,255).astype(np.uint8)).save(f'{O}/lc-{f}.png',optimize=True)
def relief(h,f,force):
    gx=(np.roll(h,-1,1)-np.roll(h,1,1))*force;gy=(np.roll(h,-1,0)-np.roll(h,1,0))*force;m=np.stack([-gx,gy,np.ones_like(h)],-1);m/=np.linalg.norm(m,axis=-1,keepdims=True);save(m*127.5+128,f+'-relief')
# --- route : calcaire concasse, pierre par pierre. Largeur de l'image : 5,7 m ; longueur : 6 m ; un pixel = 3 mm
from scipy.spatial import cKDTree
H=Wd=2048;PX=H/5.7;y=((np.arange(H)+.5)/H-.5)*5.7;Y=np.repeat(y[:,None],Wd,1)+g1(rg.standard_normal(Wd),90,mode='wrap')[None]*.6
roue=np.exp(-((np.abs(Y)-.78)/.42)**2);cord=np.exp(-((np.abs(Y)-1.75)/.42)**2)   # traces balayees et gravier pousse : comme looseAtStart() dans surface.cpp du moteur
mil=np.exp(-(Y/.34)**2);b=np.clip((np.abs(Y)-1.95)/.9,0,1);loose=np.clip(.30+.55*mil+.85*cord+.35*b-.42*roue,.03,1)
col=np.zeros((H,Wd,3))+np.array((188,176,152.));col+=(n(H,Wd,1.)*7+n(H,Wd,5.)*5+n(H,Wd,26.)*4)[...,None]-(roue*30)[...,None]*np.array((.85,1,1.2))-(np.exp(-((np.abs(np.abs(Y)-.78)-.36)/.09)**2)*13*(1+.5*n(H,Wd,18)))[...,None];h=n(H,Wd,1.)*.18+n(H,Wd,6.)*.3-roue*1.0
qx,qy=np.meshgrid(np.arange(Wd)+.5,np.arange(H)+.5);Q=np.c_[qx.ravel(),qy.ravel()]
for cm,pres,ht in ((1.3,.95,1.5),(2.3,.60,2.8),(4.2,.24,5.),(7.5,.05,7.5)):      # du gravillon a la pierre
    c=cm/100*PX;nc=int(round(Wd/c));g=Wd/nc;gx,gy=np.meshgrid(np.arange(nc),np.arange(nc));S_=((np.c_[gx.ravel(),gy.ravel()]+rg.uniform(.08,.92,(nc*nc,2)))*g)%Wd
    d,ix=cKDTree(S_,boxsize=Wd).query(Q,k=2,workers=-1);f=((d[:,1]-d[:,0])/g).reshape(H,Wd);i0=ix[:,0].reshape(H,Wd)
    la=loose[np.minimum(H-1,S_[:,1].astype(int)),np.minimum(Wd-1,S_[:,0].astype(int))];la=np.where(np.arange(nc*nc)>=0,la,0);ok=rg.random(nc*nc)<pres*la
    tn=rg.normal(0,1,nc*nc);pe=rg.normal(0,.5,(nc*nc,2));m=np.clip((f-.10)/.10,0,1)*ok[i0];dx=(((Q-S_[ix[:,0]]+Wd/2)%Wd-Wd/2)/g).reshape(H,Wd,2)
    bo=(1-np.clip(1-f*2.2,0,1)**2)*ht*(.8+.2*np.clip(tn,-2,2)[i0])+(dx*pe[i0]).sum(-1)*ht*.8   # facettes inclinees
    ton=np.array((206,198,180.))+tn[i0][...,None]*np.array((15,15.5,16.))+(dx*pe[i0]).sum(-1)[...,None]*55+(n(H,Wd,1.2)*4)[...,None];col=col*(1-m[...,None])+ton*m[...,None];h=h*(1-m)+(bo+h*.3)*m
col-=(np.clip(gf(h,4,mode='wrap')-h,0,3)*15+np.clip(gf(h,1.5,mode='wrap')-h,0,3)*12)[...,None]                # ombre au pied des pierres
t=np.clip(b*2.3+n(H,Wd,22)*.42+n(H,Wd,6)*.2-1.05,0,1)[...,None];v_=np.array((112,118,66.))+(gf(rg.standard_normal((H,Wd)),(3.5,.8),mode='wrap')*60)[...,None];col=col*(1-t*.88)+v_*t*.88   # herbe qui gagne les bords
t=np.clip(mil*1.1+n(H,Wd,30)*.45-1.05,0,1)[...,None];col=col*(1-t*.55)+v_*t*.55
save(col,'terre');hr=np.asarray(Image.fromarray(h.astype(np.float32)).resize((1024,1024),Image.BOX));relief(hr,'terre',.42);save(np.asarray(Image.fromarray(np.clip(24+roue*10+n(H,Wd,30)*4,0,255).astype(np.float32)).resize((512,512),Image.BOX)),'terre-brillance');save(col[1500:,:548][:512,:512],'bord')
# grandes nuances, multipliees : passages plus bruns, plus humides
a=.93+n(128,2048,26)*.045+n(128,2048,7)*.02;save((np.clip(a,.72,1)[...,None]*np.array((1,.985,.955))*255),'nuance')
# --- herbe de base (celle de Magny-Cours)
Image.open(f'{NM}/nm-grass.png').save(f'{O}/lc-herbe.png')
# --- rameaux de feuilles : quatre, du vert clair au vert sombre ; un jeu par saison. Dessines, pas photographies
TONS=(1.16,.96,.71,.46)        # quatre tons dans la meme image : dehors et en haut, puis vers l'interieur et le bas de la couronne. Ombre sans direction.
def planche(nom,sz,dess,fond):
    im=Image.new('RGBA',(sz*2,sz*2),(*fond,0));dess(ImageDraw.Draw(im),sz);a=im.resize((1024,1024) if sz==1024 else (sz,sz),Image.LANCZOS);x=np.asarray(a,float).copy()
    # couleur etendue sous les bords transparents, pour ne pas avoir de lisere clair
    al=x[...,3:]/255;c=x[...,:3]*al;w=al.copy();r=c.copy()
    for s_ in (2,6,18): k=gf(w,(s_,s_,0))+1e-4;r_=gf(c,(s_,s_,0))/k;c=np.where(w>.02,c,r_*.999);w=np.where(w>.02,w,np.minimum(1,gf(w,(s_,s_,0))*40))
    x[...,:3]=np.where(al>.02,x[...,:3],np.clip(c/np.maximum(w,.02),0,255));x[...,3]=np.where(x[...,3]<10,0,x[...,3]);y=[np.concatenate([x[...,:3]*t*np.array((1,1+.05*(1-t),1+.06*(1-t))),x[...,3:]],-1) for t in TONS]
    a=np.vstack([np.hstack([y[2],y[3]]),np.hstack([y[0],y[1]])]);a=np.clip(a,0,255).astype(np.uint8);a[a[...,3]==0,:3]=(a[a[...,3]==0,:3]//12)*12+6;Image.fromarray(a).save(f'{O}/lc-{nom}.png',optimize=True)
VERT=[(112,134,66),(92,116,58),(76,98,52),(106,120,54)];ROUX=[(172,140,66),(160,106,54),(134,100,58),(132,132,66)];JEUNE=[(134,170,62),(118,158,58),(100,142,54),(140,166,70)]
def feuilles(pal,nu=False):
    def f(d,sz):
        r=np.random.default_rng(31)
        for k in range(4):
            X_,Y_=(k%2)*sz,(1-k//2)*sz;cx,cy=X_+sz/2,Y_+sz/2;c0=np.array(pal[k],float);bois_c=(74,62,48,255)
            tip=[]
            for q in range(22 if nu else 13):       # petites branches, du centre bas vers le tour
                a=r.uniform(-2.5,2.5);l=sz*r.uniform(.3,.47);p=[(cx,cy+sz*.22)];m=(cx+math.sin(a)*l*.45,cy+sz*.1-math.cos(a)*l*.45);e=(cx+math.sin(a)*l,cy-math.cos(a)*l*.98);d.line([p[0],m,e],fill=bois_c,width=int(sz/210)+1,joint='curve');tip.append((m,e))
                if nu:
                    for _ in range(7): t=r.uniform(.25,1);o_=(m[0]+(e[0]-m[0])*t,m[1]+(e[1]-m[1])*t);a2=a+r.uniform(-1,1);l2=sz*r.uniform(.05,.14);g_=(min(X_+sz*.97,max(X_+sz*.03,o_[0]+math.sin(a2)*l2)),min(Y_+sz*.97,max(Y_+sz*.03,o_[1]-math.cos(a2)*l2)));d.line([o_,g_],fill=bois_c,width=max(2,int(sz/330)))
            if nu: continue
            N=3000;am=[(r.uniform(-.30,.30)*sz+cx,r.uniform(-.32,.30)*sz+cy,r.uniform(.10,.17)*sz) for _ in range(15)]   # quinze bouquets, eclaires par le haut, sombres dessous
            for q in range(N):
                a=r.uniform(0,6.283);B3=am[int(q/N*15)];rr=math.sqrt(r.uniform(0,1));ra=B3[2]*rr*1.15;x,y_=B3[0]+math.cos(a)*ra*1.15,B3[1]+math.sin(a)*ra;a2=a+r.uniform(-1.1,1.1);L_=sz*r.uniform(.012,.021);wl=L_*r.uniform(.36,.5);f_=(q%200)/200
                c=c0*(.60-.42*math.sin(a)*rr+.22*f_+r.normal(0,.09))+r.normal(0,5,3);c=tuple(int(v) for v in np.clip(c,0,255));u=(math.cos(a2),math.sin(a2));v=(-u[1],u[0]);x=min(max(x,X_+L_),X_+sz-L_);y_=min(max(y_,Y_+L_),Y_+sz-L_)
                P=[(x+u[0]*L_*t+v[0]*wl*g,y_+u[1]*L_*t+v[1]*wl*g) for t,g in ((-1,0),(-.45,.8),(.15,1),(.65,.6),(1,0),(.65,-.6),(.15,-1),(-.45,-.8))];d.polygon(P,fill=(*c,255))
                cl=tuple(int(min(255,v_*1.18+6)) for v_ in c);d.polygon(P[:5],fill=(*cl,255))
    return f
import math
planche('arbre-feuilles_n',1024,feuilles(VERT),(70,96,40));planche('arbre-feuilles_n-printemps',1024,feuilles(JEUNE),(100,140,54));planche('arbre-feuilles_n-automne',1024,feuilles(ROUX),(150,104,40));planche('arbre-feuilles_n-hiver',1024,feuilles(VERT,True),(74,62,48))
def aiguilles(d,sz):                                # deux branches de pin sombre ; bas de l'image : cote tronc
    r=np.random.default_rng(5)
    for k in range(2):
        cx=k*sz+sz/2;d.line([(cx,2*sz),(cx,sz*.06)],fill=(70,54,40,255),width=int(sz/60))
        for q in range(84):
            t=r.uniform(.02,.97);y0=2*sz*(1-t)+sz*.06*t;sg=r.choice((-1,1));l=sz*(.47*(1-t*.55)*r.uniform(.6,1)*min(1,.45+t*3));e=(cx+sg*l,y0-l*r.uniform(.45,.9));e=(e[0],max(sz*.03,e[1]));d.line([(cx,y0),e],fill=(66,54,38,255),width=int(sz/130))
            for m in range(34):
                u=r.uniform(.08,1);x,y_=cx+(e[0]-cx)*u,y0+(e[1]-y0)*u;a=math.atan2(e[1]-y0,e[0]-cx)+r.uniform(-1.05,1.05);ll=sz*r.uniform(.045,.085);g=r.uniform(.6,1.2);x2=min(max(x+math.cos(a)*ll,k*sz+4),(k+1)*sz-4);d.line([(x,y_),(x2,max(4,y_+math.sin(a)*ll))],fill=(int(50*g),int(78*g),int(50*g),255),width=int(sz/80))
planche('arbre-pin_n',1024,aiguilles,(44,68,44))
# ecorce : sillons en long, mousse
# L'image couvre tout le tronc, du pied (sombre, mousse) a la couronne (sombre)
def pied(h_,bas,haut,k=.10): v=1-(np.arange(h_)+.5)/h_;return bas+(haut-bas)*(1-np.exp(-v/k))
a=gf(rg.standard_normal((1024,256)),(13,1.6),mode='wrap');a/=a.std();v=1-(np.arange(1024)+.5)/1024;c=np.array((116,104,88.))+(a*19+n(1024,256,2)*7)[...,None];m=np.clip(n(1024,256,16)*.6-.2+.9*np.exp(-v/.10)[:,None],0,1)[...,None];c=c*(1-m*.55)+np.array((86,98,58.))*m*.55
save(c*(pied(1024,.50,1.,.035)*np.interp(v,(.42,.72),(1,.58)))[:,None,None],'ecorce')
# pierres de la route
save(np.array((204,197,180.))+(n(64,256,1.4)*11+n(64,256,9)*12)[...,None],'pierre')
# --- touffes d'herbe : deux vertes, deux seches
def touffes(vert,seche):
    S=4;im=Image.new('RGBA',(1024*S,256*S),(*[int(v*.8) for v in vert],0));d=ImageDraw.Draw(im);r=np.random.default_rng(12)
    for k in range(4):
        c0=np.array(vert if k<2 else seche,float)
        for q in range(210):
            f_=q/210;x=(k*256+128+r.normal(0,46))*S;x=min(max(x,(k*256+20)*S),(k*256+236)*S);l=256*S*r.uniform(.42,.97)*(1-.35*abs(x/S-k*256-128)/90);q_=(x/S-k*256-128)/128*.55+r.uniform(-.16,.16);w=r.uniform(1.,2.3)*S;c=c0*(.56+.55*f_+r.normal(0,.06))
            P=[(x+q_*l*t*t,256*S-l*t*(1-.10*t)) for t in np.linspace(0,1,7)];P=[(min(max(u,(k*256+3)*S),(k*256+253)*S),v) for u,v in P]
            G=[(u-w*(1-t)**.6,v) for (u,v),t in zip(P,np.linspace(0,1,7))]+[(u+w*(1-t)**.6,v) for (u,v),t in reversed(list(zip(P,np.linspace(0,1,7))))];d.polygon(G,fill=(*[int(v) for v in np.clip(c,0,255)],255))
            if k in (1,3) and q>190: u,v=P[-1];d.ellipse((u-2.6*S,v-1*S,u+2.6*S,v+16*S),fill=(*[int(v_) for v_ in np.clip(np.array((168,150,98.))*r.uniform(.85,1.1),0,255)],255))
    a=np.asarray(im.resize((1024,256),Image.LANCZOS),float).copy();a[...,:3]*=pied(256,.42,1.10,.30)[:,None,None];return Image.fromarray(np.clip(a,0,255).astype(np.uint8))      # pied des touffes sombre
for s_,v_,w_ in (('',(104,122,62),(166,152,98)),('-printemps',(112,156,58),(140,160,76)),('-automne',(128,132,66),(170,150,98)),('-hiver',(150,144,90),(158,144,100))): touffes(v_,w_).save(f'{O}/lc-herbe-touffes_n{s_}.png',optimize=True)
# --- cloture : deux poteaux par image, trois fils
im=Image.new('RGBA',(512,256),(120,112,98,0));d=ImageDraw.Draw(im)
for v in (38,104,170): d.line([(0,v),(512,v+2)],fill=(122,118,110,255),width=4)
for u in (8,264): d.rectangle((u,8,u+15,256),fill=(118,104,84,255));d.rectangle((u,8,u+5,256),fill=(140,126,104,255))
a=np.asarray(im,float).copy();a[...,:3]*=(.5+.5*np.clip((256-np.arange(256))/46,0,1))[:,None,None];Image.fromarray(a.astype(np.uint8)).save(f'{O}/lc-cloture_n.png',optimize=True)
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
def triangle(sens):             # panneau routier de virage (A1a, A1b), celui des petites routes francaises
    def f(d,im):
        d.polygon([(128,16),(246,222),(10,222)],fill=R);d.polygon([(128,58),(210,200),(46,200)],fill=B_);d.line([(128-sens*16,190),(128-sens*16,140),(128+sens*4,118),(128+sens*18,96)],fill=N_,width=15,joint='curve');d.polygon([(128+sens*36,100),(128+sens*4,92),(128+sens*26,72)],fill=N_)
    return f
def tri_png(nm,sens):
    im=Image.new('RGBA',(256,256),(206,38,34,0));d=ImageDraw.Draw(im);triangle(sens)(d,im);im.save(f'{O}/lc-p-{nm}_n.png',optimize=True)
tri_png('virage-g',-1);tri_png('virage-d',1)
pan('attention',J,lambda d,i:(d.rectangle((6,6,249,249),outline=N_,width=8),texte(d,128,122,'!',F(190),N_)));pan('attention2',J,lambda d,i:(d.rectangle((6,6,249,249),outline=N_,width=8),texte(d,128,122,'!!',F(190),N_)))
a=np.zeros((128,32,3))+np.array((232,232,226.));a[18:44]=R;save((a+n(128,32,2)[...,None]*3)*(.55+.45*np.clip((128-np.arange(128))/24,0,1))[:,None,None],'balise')
a=np.zeros((64,64,3))+np.array((186,180,164.));a[:22]=(196,60,44);a+=n(64,64,1.3)[...,None]*9;save(a*(.5+.5*np.clip((64-np.arange(64))/16,0,1))[:,None,None],'borne')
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
uni((150,152,152),'gris');save((np.zeros((64,64,3))+(126,106,80)+n(64,64,2)[...,None]*9)*(.5+.5*np.clip((64-np.arange(64))/12,0,1))[:,None,None],'bois');uni((32,92,164),'arche');uni((228,230,230),'blanc');uni((38,46,54),'vitre')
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

# --- sous-bois : feuilles mortes. Image ramenee a la teinte moyenne de lc-herbe.png : la couleur vient de lc-sol-pres.png
def mortes(d,sz,N,r,fond=True):
    PAL=[(150,112,66),(122,88,54),(168,134,82),(98,74,50),(140,120,78),(112,100,60)]
    for q in range(N):
        x,y_=r.uniform(0,sz,2);a=r.uniform(0,6.283);L_=sz*r.uniform(.011,.020);wl=L_*r.uniform(.4,.62);f_=q/N;c=np.array(PAL[int(r.integers(0,6))])*(.45+.65*f_ if fond else r.uniform(.7,1.05))+r.normal(0,7,3);u=(math.cos(a),math.sin(a));v=(-u[1],u[0]);p=r.uniform(.8,1.2)
        for dx in ((-sz,0,sz) if fond else (0,)):
            for dy in ((-sz,0,sz) if fond else (0,)):
                if not(-L_<x+dx<sz+L_ and -L_<y_+dy<sz+L_): continue
                P=[(x+dx+u[0]*L_*t+v[0]*wl*g,y_+dy+u[1]*L_*t+v[1]*wl*g) for t,g in ((-1,0),(-.45,.8),(.15,1),(.65,.6),(1,0),(.65,-.6),(.15,-1),(-.45,-.8))];d.polygon(P,fill=(*[int(k) for k in np.clip(c,0,255)],255));d.polygon(P[:5],fill=(*[int(k) for k in np.clip(c*p,0,255)],255))
im=Image.new('RGB',(2048,2048),(52,44,32));mortes(ImageDraw.Draw(im),2048,9000,np.random.default_rng(3));a=np.asarray(im.resize((1024,1024),Image.LANCZOS),float);h_=a.mean(-1);a=a*(1+.10*n(1024,1024,60))[...,None]
m=np.clip(n(1024,1024,34)-.7,0,1)[...,None]*.6;a=a*(1-m)+(np.array((92,108,50.))*(.8+.25*n(1024,1024,1.5)[...,None]))*m;a*=np.array((186,186,162.))/a.mean((0,1));save(np.clip(a,0,255),'herbe-litiere');relief(np.asarray(Image.fromarray(h_.astype(np.float32)).resize((512,512),Image.BOX))/22,'herbe-litiere',.5)
S=Image.new('RGBA',(1024,1024),(110,84,54,0));r=np.random.default_rng(8);d=ImageDraw.Draw(S)
im=Image.new('RGBA',(1024,1024),(110,84,54,0));mortes(ImageDraw.Draw(im),1024,620,r,False);a=np.asarray(im,float).copy();yy,xx=np.mgrid[0:1024,0:1024];q=np.hypot(xx-512,yy-512)/512;ca=(gf(rg.random((1024,1024)),14)-.5);ca=ca/ca.std()*.16;a[...,3]*=(q+ca<.78);Image.fromarray(np.clip(a,0,255).astype(np.uint8)).resize((512,512),Image.LANCZOS).save(f'{O}/lc-feuilles-mortes_n.png',optimize=True)
# --- contact au sol : tache sombre et floue, sans direction (ciel cache par l'objet). Moitie gauche legere, moitie droite plus forte
yy,xx=np.mgrid[0:128,0:128];q=np.clip(np.hypot(xx-63.5,yy-63.5)/62,0,1);f_=(1-q*q)**2;a=np.zeros((128,256,4))+np.array((34,30,20,0.));a[:,:128,3]=f_*80;a[:,128:,3]=f_*122;Image.fromarray(a.astype(np.uint8)).save(f'{O}/lc-contact_n.png',optimize=True)
