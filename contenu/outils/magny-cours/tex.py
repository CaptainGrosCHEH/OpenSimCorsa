import numpy as np,os,shutil,sys
from PIL import Image,ImageDraw,ImageFont,ImageFilter
from scipy.ndimage import gaussian_filter as gf
O=sys.argv[1];J='../../../speed-dreams-data/data/tracks/circuit/jarama/'
rng=np.random.default_rng(58)
def n(h,w,s):
    a=gf(rng.standard_normal((h,w)),s,mode='wrap');return a/a.std()
def save(a,f): Image.fromarray(np.clip(a,0,255).astype(np.uint8)).save(f'{O}/nm-{f}.png')
def col(g,c): return g[...,None]*0+np.array(c,float)+g[...,None]
# piste : 4 largeurs de long (42,8 m) sur 10,7 m ; v = largeur. Grain, bandes de pose, joints, reprises.
def relief(h,f,force,taille=None):
    """-relief.png : h en unites de gris, du plus creux au plus haut"""
    if taille: h=np.asarray(Image.fromarray(h.astype(np.float32)).resize(taille,Image.BOX))
    gx=(np.roll(h,-1,1)-np.roll(h,1,1))*force;gy=(np.roll(h,-1,0)-np.roll(h,1,0))*force
    m=np.stack([-gx,gy,np.ones_like(h)],-1);m/=np.linalg.norm(m,axis=-1,keepdims=True);Image.fromarray(np.clip(m*127.5+128,0,255).astype(np.uint8)).save(f'{O}/nm-{f}-relief.png')
def brillance(g,f,taille=None):
    im=Image.fromarray(np.clip(g,0,255).astype(np.uint8));(im.resize(taille,Image.BOX) if taille else im).save(f'{O}/nm-{f}-brillance.png')
def bitume(f,c,gros,k):
    global rng
    rng=np.random.default_rng(k);H,L=1024,4096;fin=n(H,L,.8);moy=n(H,L,2.2)
    g=fin*6*gros+moy*3*gros+n(H,L,14)*1.6+n(H,L,70)*2.
    cl=(n(H,L,1.)>2.2)*16*gros-(n(H,L,1.3)>2.3)*13                         # gravillons clairs, trous
    g+=cl+gf(rng.standard_normal(H),9,mode='wrap')[:,None]*14               # bandes de pose
    creux=np.zeros((H,L))
    for v0 in (.36,.70):                                                     # joints en long
        y=(v0*H+gf(rng.standard_normal(L),60,mode='wrap')*9).astype(int);x=np.arange(L)
        for d in range(-2,3): creux[(y+d)%H,x]=np.maximum(creux[(y+d)%H,x],(1-abs(d)/3)*(.55+.45*(n(1,L,25)[0]>-.3)))
    x0=int(L*.62);creux[:,x0:x0+3]=np.maximum(creux[:,x0:x0+3],.5)           # reprise en travers
    g-=gf(creux,.7)*17
    A=col(g,c)+n(H,L,40)[...,None]*np.array((1.4,.3,-1.6));save(A,f)
    relief(fin*1.+moy*1.4+cl*.12-creux*5,f,.05,(2048,512));brillance(46+moy*9-creux*30+n(H,L,30)*6,f,(1024,256))
bitume('asphalt',(104,102,100),1.,58);bitume('asphalt-neuf',(92,91,91),.75,59)
rng=np.random.default_rng(60)
# trace de la trajectoire : 148 m de long, 18 m de large, multipliee par le bitume
H,L=512,4096;y=(np.arange(H)+.5)/H*18-9;o=gf(rng.standard_normal(L),170,mode='wrap');o=o/o.std()*.35
a=np.full((H,L),.97);Y=y[:,None]-o[None]
a-=.11*np.exp(-(Y/2.1)**2);a-=.07*(np.exp(-((Y-.85)/.38)**2)+np.exp(-((Y+.85)/.38)**2))*(1+.35*gf(rng.standard_normal(L),40,mode='wrap')/.045*.6)
a+=gf(rng.standard_normal((H,L)),(1.2,90),mode='wrap')*.33                     # trainees
for i in range(16):                                                             # freinages et derives
    x0=rng.integers(0,L);l=rng.integers(150,700);yy=rng.normal(0,2.6);p=rng.uniform(-.0016,.0016);x=np.arange(l)
    for e in (0,1.5):
        q=((yy+e+p*x+9)/18*H).astype(int);f=np.sin(np.pi*x/l)*rng.uniform(.05,.12)
        for d in range(5): a[np.clip(q+d,0,H-1),(x0+x)%L]-=f*(1-abs(d-2)/3)
a[:3]=.97;a[-3:]=.97;Image.fromarray(np.clip(a*255,0,255).astype(np.uint8)).convert('RGB').save(f'{O}/nm-trajectoire.png')
def peint(f,c,k=1.):
    fin=n(512,512,.8);g=fin*6+n(512,512,3)*3+n(512,512,24)*5;us=np.clip(n(512,512,7)*.5+n(512,512,1.5)*.5-1.35,0,1)[...,None]*k
    save(col(g,c)*(1-us)+col(g,(96,97,99))*us,f);relief(fin+n(512,512,2.)*.8,f,.11);brillance(92-us[...,0]*60+n(512,512,12)*8,f,(256,256))
g=n(1024,1024,.8)*8+n(1024,1024,4)*3.5+n(1024,1024,60)*3-(n(1024,1024,1.2)>2.4)*12;save(col(g,(108,108,107)),'asphalt-degagement');relief(g*.14,'asphalt-degagement',.06);brillance(34+n(256,256,12)*6,'asphalt-degagement')
peint('asphalt-bleu',(66,138,202));peint('asphalt-vert',(34,142,108));peint('asphalt-orange',(208,112,58),1.4)
im=n(128,128,1)*5;save(col(im,(222,222,216)),'asphalt-ligne');relief(im*.1,'asphalt-ligne',.1);brillance(118+im,'asphalt-ligne')
# dents blanches sur fond vert, derriere le vibreur de la ligne droite (4 dents de 2,4 m)
a=np.zeros((128,1024,3))+(36,146,128);yy,xx=np.mgrid[0:128,0:1024];xx=xx%256
a[(xx<yy*1.5+20)&(yy>6)&(yy<122)]=(222,224,220)
us=np.clip(n(128,1024,3)*.5-.95,0,1)[...,None];save(a*(1-us)+np.array((100,101,103))*us+n(128,1024,1)[...,None]*5,'asphalt-dents');brillance(95+n(128,1024,8)*8,'asphalt-dents')
# herbe : claire et presque neutre, la teinte vient de nm-sol-*.png
j=np.asarray(Image.open(J+'ja-grass.png').convert('L').resize((1024,1024))).astype(float);j-=gf(j,40,mode='wrap')
g=j*.8+n(1024,1024,1.1)*9+n(1024,1024,4)*6;t=n(1024,1024,9)[...,None]*np.array((4.,0,-4))
save(col(g,(186,186,162))+t,'grass')
# bacs a gravier : cailloux, et sillons du rateau
p=n(1024,1024,1.6);g=p*11+n(1024,1024,.7)*7+np.sin(np.arange(1024)[:,None]/1024*2*np.pi*26+n(1024,1024,60)*1.2)*3
save(col(g,(196,182,156))+n(1024,1024,45)[...,None]*np.array((5,4.5,3.5)),'gravel');relief(p,'gravel',.16)
# vibreur : u = 7 m (rouge puis blanc), peinture passee
a=np.zeros((128,896,3));a[:,:448]=(184,62,50);a[:,448:]=(224,221,213);us=np.clip(n(128,896,4)*.45+n(128,896,1.2)*.35-.8,0,1)[...,None]
a=a*(1-us)+np.array((150,140,132))*us;a[:,::64]-=16;a+=(n(128,896,1)*7+n(128,896,14)*6)[...,None];save(a,'curb')
cr=np.cos(np.linspace(0,np.pi*2*14,896,endpoint=False))[None]*6+n(128,896,1.2);relief(cr,'curb',.06);brillance(88+n(128,896,6)*12,'curb')
# mur beton, rail
g=n(128,512,1)*4+n(128,512,20)*5;a=col(g,(186,186,182));a[:14]-=22;a[:,::128]-=50;save(a,'wall-beton')
im=Image.open(J+'tr-barrier.png').convert('RGB').resize((512,128));im.save(f'{O}/nm-barrier-rail.png')
Image.open(J+'tr-bar-gr.png').save(f'{O}/nm-barrier-grille.png');print('grille',Image.open(J+'tr-bar-gr.png').mode)
# murs de pneus bleu / vert / blanc (u = 6 m)
a=np.zeros((128,768,3));cs=[(36,104,190),(36,104,190),(28,140,96)]
for i in range(12):
    x0=i*64;xs=np.linspace(-1,1,64);sh=(np.sqrt(np.clip(1-xs**2,0,1))*.75+.3);a[:,x0:x0+64]=np.array(cs[i//4])*sh[None,:,None]
for r in range(6): a[r*21:r*21+4]*=.55
save(a+n(128,768,1)[...,None]*4,'barrier-pneus')
# tribunes
def seats(f,main):
    a=np.zeros((512,1024,3))+(120,122,124)
    for r in range(16):
        y=r*32;a[y:y+7]=(84,86,90)
        for c in range(64):
            base=(214,216,214) if ((c//4+r//2)%2) else (70,72,76)
            x=c*16;a[y+9:y+25,x+2:x+14]=np.array(base)+rng.normal(0,6)
            if rng.random()<(.34 if main else .16):
                t=rng.choice([(220,40,40),(40,70,160),(240,240,240),(30,30,34),(240,190,40),(60,130,70)]);a[y+12:y+28,x+2:x+14]=t;a[y+4:y+12,x+5:x+11]=(206,160,130)
    save(a+n(512,1024,1)[...,None]*4,f)
seats('tribune-principale',True);seats('tribune',False)
a=col(n(256,256,1)*3,(196,199,202));a[:,::32]-=26;save(a,'toit')
a=col(n(256,512,2)*3,(150,152,156));a[:,::64]-=40;a[::64]-=30;save(a,'structure')
# facade des stands : etage vitre vert-bleu, bandeau blanc
a=np.zeros((512,512,3));yy=np.linspace(0,1,512)[:,None,None]
a[:]=np.array((70,128,128))*(1.25-.5*yy)+n(512,512,60)[...,None]*7
for x in range(0,512,64): a[:,x:x+5]=(216,220,220)
for y in (0,160,320): a[y:y+26]=(224,226,226);a[y+26:y+30]=(70,80,84)
a[486:]=(224,226,226);save(a,'facade-verre')
a=np.zeros((256,512,3))+(206,208,210)
for x in (0,256): a[50:,x+18:x+238]=(74,78,84);a[60:,x+26:x+230:6]=(60,63,68);a[22:44,x+30:x+226]=(52,110,180)
save(a+n(256,512,1)[...,None]*3,'garages')
a=np.zeros((256,512,3))+(214,212,204);a[60:120,40:470]=(80,100,112);a[60:120,40:470:54]=(214,212,204);a[150:210,40:470]=(80,100,112);a[150:210,40:470:54]=(214,212,204);save(a+n(256,512,2)[...,None]*3,'batiment')
F=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',150)
for t in ('150','100','50'):
    im=Image.new('RGB',(384,192),(240,240,236));d=ImageDraw.Draw(im);d.rectangle((3,3,380,188),outline=(30,30,30),width=6);b=d.textbbox((0,0),t,font=F);d.text(((384-b[2]-b[0])/2,(192-b[3]-b[1])/2),t,font=F,fill=(20,20,20));im.save(f'{O}/nm-panneau-{t}.png')
F2=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',84)
im=Image.new('RGB',(1024,128),(24,92,170));d=ImageDraw.Draw(im);b=d.textbbox((0,0),'OpenSimRacing',font=F2);d.text(((1024-b[2])/2,(128-b[3]-b[1])/2),'OpenSimRacing',font=F2,fill='white');im.save(f'{O}/nm-bandeau.png')
for a_,b_ in (('pc-tree3_n','tree-a_n'),('pc-tree5_n','tree-b_n'),('pc-tree7_n','tree-c_n'),('pc-tree2_n','tree-d_n')):
    im=Image.open(J+a_+'.png').convert('RGBA');q=np.asarray(im).astype(float)
    if a_=='pc-tree5_n': q[...,:3]*=(.72,.84,.62)
    Image.fromarray(np.clip(q,0,255).astype(np.uint8)).resize((512,512)).save(f'{O}/nm-{b_}.png')
save(np.zeros((32,32,3))+(26,26,28)+n(32,32,1)[...,None]*3,'noir');save(np.zeros((32,32,3))+(222,224,224)+n(32,32,1)[...,None]*3,'blanc')
# feux et panneaux des postes
def rond(f,c,h):
    yy,xx=np.mgrid[-1:1:128j,-1:1:128j];r=np.hypot(xx,yy);q=np.zeros((128,128,4));q[...,:3]=np.array(c)*(1-.25*r[...,None])+h*np.clip(1-r*1.6,0,1)[...,None];q[...,3]=np.clip((.94-r)*30,0,1)*255
    Image.fromarray(np.clip(q,0,255).astype(np.uint8)).save(f'{O}/nm-{f}.png')
rond('feu-rouge',(255,36,24),90);rond('feu-vert',(40,255,120),90);rond('feu-jaune',(255,190,20),90);rond('feu-bleu',(40,90,255),90);rond('feu-eteint',(46,14,14),0)
for f,c in (('jaune',(255,206,0)),('vert',(0,226,70)),('rouge',(255,24,16)),('bleu',(20,90,255)),('blanc',(250,250,250)),('eteint',(22,22,24))):
    v_=np.array(c,float);a=np.zeros((96,128,3))+(v_*.72 if f!='eteint' else 14);yy,xx=np.mgrid[0:96,0:128];a[np.hypot(xx%8-3.5,yy%8-3.5)<3.5]=v_
    Image.fromarray(np.clip(a,0,255).astype(np.uint8)).save(f'{O}/nm-panneau-{f}.png')
a=np.zeros((96,300,3));a[:,:100]=(40,70,150);a[:,100:200]=(236,236,234);a[:,200:]=(200,44,44);save(a+n(96,300,12)[...,None]*9,'drapeau')
a=np.zeros((256,256,3))+(208,210,210);yy,xx=np.mgrid[0:256,0:256];a[((xx//32+yy//32)%2)==0]=(74,76,80);save(a+n(256,256,1)[...,None]*4,'damier')
for f in ('env.png',): shutil.copy(J+f,O)

# saisons (travaux/accords-circuit.md) : arbres nus en hiver, roux en automne, vert tendre au printemps
import random,math
def nu(f,k,large):
    random.seed(k);S=1024;im=Image.new('RGBA',(S,S),(92,82,72,0));d=ImageDraw.Draw(im)
    def br(x,y,a,l,w,p):
        if p==0 or l<5: return
        x2=x+math.cos(a)*l*large;y2=y-math.sin(a)*l;g=random.randint(-10,10);d.line((x,y,x2,y2),fill=(84+g,74+g,66+g,255),width=max(1,round(w)))
        for _ in range(3 if p>6 else random.choice((2,3))): br(x2,y2,a+random.uniform(-.62,.62)+(math.pi/2-a)*.06,l*random.uniform(.66,.86),w*.62,p-1)
    br(S/2,S-6,math.pi/2,S*.215,26,10);im.resize((512,512),Image.BOX).save(f'{O}/nm-tree-{f}_n-hiver.png')
nu('a',3,1.);nu('b',8,1.05);nu('d',12,.95)
for f in 'abcd':
    q=np.asarray(Image.open(f'{O}/nm-tree-{f}_n.png')).astype(float);L=q[...,:3].mean(-1,keepdims=True)
    for s_,c in (('automne',dict(a=(1.55,1.08,.5),b=(1.5,1.2,.5),c=(1.2,1.1,.6),d=(1.5,.95,.45))[f]),('printemps',(1.0,1.28,.62)))+((('hiver',(.86,.92,.84)),) if f=='c' else ()):
        r=q.copy();r[...,:3]=L*np.array(c)*.85+q[...,:3]*.15;Image.fromarray(np.clip(r,0,255).astype(np.uint8)).save(f'{O}/nm-tree-{f}_n-{s_}.png')
