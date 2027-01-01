import numpy as np,os,shutil,sys
from PIL import Image,ImageDraw,ImageFont,ImageFilter
from scipy.ndimage import gaussian_filter as gf
O=sys.argv[1];J='../../../speed-dreams-data/data/tracks/circuit/jarama/'
rng=np.random.default_rng(58)
def n(h,w,s):
    a=gf(rng.standard_normal((h,w)),s,mode='wrap');return a/a.std()
def save(a,f): Image.fromarray(np.clip(a,0,255).astype(np.uint8)).save(f'{O}/nm-{f}.png')
def col(g,c): return g[...,None]*0+np.array(c,float)+g[...,None]
# piste : v = largeur (10,7 m), lignes blanches sur les bords
h=1024;g=n(h,h,.7)*7+n(h,h,3)*2.5+n(h,h,40)*2
g+=np.repeat(gf(rng.standard_normal(h),6,mode='wrap')[:,None]*9,h,1)
A=col(g,(84,85,88));px=h/10.7
for y in (int(.10*px),h-int(.10*px)-int(.15*px)): n(int(.15*px),h,1.2)  # lignes blanches : tracees par build.py (largeur variable)
save(A,'asphalt')
g=n(512,512,.7)*8+n(512,512,5)*3+n(512,512,40)*3;save(col(g,(98,99,102)),'asphalt-degagement')
save(col(n(256,256,.8)*7+n(256,256,12)*5,(52,128,205)),'asphalt-bleu')
save(col(n(256,256,.8)*7+n(256,256,12)*5,(30,150,112)),'asphalt-vert')
save(col(n(64,64,1)*5,(226,226,220)),'asphalt-ligne')
# herbe seche d'ete
j=np.asarray(Image.open(J+'ja-grass.png').convert('RGB').resize((1024,1024))).astype(float)
l=j.mean(-1,keepdims=True);l=l-l.mean();m=1/(1+np.exp(-(n(1024,1024,22)*.9+n(1024,1024,5)*.6)))[...,None]
save(np.array((168,148,102))*m+np.array((128,128,76))*(1-m)+l*.6,'grass')
g=np.asarray(Image.open(J+'gravel.png').convert('L').resize((1024,1024))).astype(float);g-=g.mean()
save(np.array((203,190,166))+g[...,None]*.8+(n(1024,1024,.8)*9+n(1024,1024,30)*4)[...,None],'gravel')
# vibreur : u = 4 m (rouge puis blanc)
a=np.zeros((128,512,3));a[:,:256]=(196,48,40);a[:,256:]=(228,226,220);a+=(n(128,512,1)*7+n(128,512,10)*6)[...,None];save(a,'curb')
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
            if main: base=(226,226,222) if ((c//4+r//2)%2) else (196,44,42)
            else: base=(196,204,206)
            x=c*16;a[y+9:y+25,x+2:x+14]=np.array(base)+rng.normal(0,6)
            if rng.random()<(.42 if main else .22):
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
for f in ('raceline.png','background-sky.png','env.png'): shutil.copy(J+f,O)
