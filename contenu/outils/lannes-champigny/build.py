"""Speciale Lannes - Champigny : ecrit le circuit (.xml) et son modele 3D (.acc). Lance par cale.sh.
Repere du monde : Lambert 93 moins ORG. s = metres le long de la vraie route ; la tete cachee est avant 0, la queue apres LR."""
import os,math,random,numpy as np
from PIL import Image
from scipy.ndimage import binary_erosion
from scipy.interpolate import CubicSpline,CloughTocher2DInterpolator,LinearNDInterpolator
from scipy.ndimage import gaussian_filter1d,minimum_filter1d
from scipy.spatial import Delaunay,cKDTree
from shapely.geometry import Polygon,LineString,Point
from shapely.ops import unary_union
from shapely import prepared,contains_xy
NAME='lannes-champigny';OUT=f'../../tracks/circuit/{NAME}'
W=4.5;HW=W/2;BD=.6                       # route 4,5 m ; 60 cm de cailloux de chaque cote
TOUT,DEP,LONG=6000.,.06,.83              # longueur totale ; depart et longueur en % ronds pour le launcher
RQ=20.;TT=50+1.5*math.pi*RQ+30;LR=TOUT-2*TT;SD=TOUT*DEP-TT;SA=SD+TOUT*LONG
print('route %.1f m, attente %.1f, depart %.1f, arrivee %.1f, freinage %.1f'%(LR,SD,SD,SA,LR-SA))
ORG=np.array([872000.,6758000.])
# ---------- axe
f=np.load('fit.npz');segs=[]   # (longueur, courbure, genre)
segs+=[(50.,0.,'tete-mur'),(1.5*math.pi*RQ,-1/RQ,'tete'),(30.,0.,'tete')]
reste=LR
for k,l in zip(f['k'],f['L']):
    l=min(l,reste);reste-=l
    if l>.5: segs.append([l,0. if abs(k)<2e-4 else k,'route'])
segs+=[(30.,0.,'queue'),(1.5*math.pi*RQ,1/RQ,'queue'),(50.,0.,'queue-mur')]
e=TOUT-sum(x[0] for x in segs);segs[len(segs)-4][0]+=e
def step(p,h,k,u): m=h+k*u/2;c=u*np.sinc(k*u/2/np.pi);return np.array([p[0]+c*math.cos(m),p[1]+c*math.sin(m)]),h+k*u
p,h=np.array(f['x0'][:2])-ORG,float(f['x0'][2])
for l,k,_ in segs[2::-1]: p,h=step(p,h+math.pi,-k,l);h-=math.pi        # la tete, a reculons
SB=[-TT];PB=[p];HB=[h]
for l,k,_ in segs: p,h=step(p,h,k,l);PB.append(p);HB.append(h);SB.append(SB[-1]+l)
SB=np.array(SB);K=np.array([x[1] for x in segs])
assert np.hypot(*(PB[3]-(np.array(f['x0'][:2])-ORG)))<1e-6
def axe(s):
    i=min(max(np.searchsorted(SB,s,side='right')-1,0),len(K)-1);p,h=step(PB[i],HB[i],K[i],s-SB[i]);return p,h,K[i]
def axr(s):      # la route seule, prolongee tout droit aux deux bouts
    if s<0: p,h,_=axe(0.);return p+s*np.array([math.cos(h),math.sin(h)]),h
    if s>LR: p,h,_=axe(LR-1e-6);return p+(s-LR)*np.array([math.cos(h),math.sin(h)]),h
    return axe(s)[:2]
# ---------- altitudes : LiDAR HD de l'IGN
D=np.loadtxt('dem.txt');zp=gaussian_filter1d(D[:472,2],.55,mode='nearest')
LZ=CubicSpline(np.arange(472)*12*5660.3/5662.3,zp);Zr=float(LZ(0))
ZS=lambda s:float(LZ(min(max(s,0.),LR)))-Zr
ZT=lambda s:float(LZ(s,1)) if 1<s<LR-1 else 0.
p0,h0=PB[0],HB[0];R0=p0-HW*np.array([-math.sin(h0),math.cos(h0)]);ca,sa=math.cos(-h0),math.sin(-h0)
def loc(P): P=np.atleast_2d(np.asarray(P,float)[...,:2])-R0;return np.c_[P[:,0]*ca-P[:,1]*sa,P[:,0]*sa+P[:,1]*ca]
def unloc(P): P=np.atleast_2d(np.asarray(P,float)[...,:2]);return np.c_[P[:,0]*ca+P[:,1]*sa,-P[:,0]*sa+P[:,1]*ca]+R0
# ---------- bas-cotes : jusqu'aux arbres, ou 11 m en terrain ouvert
b=np.load('bois.npz');FO,PI_=b['foret'],b['pin']
def masque(M,P): P=np.atleast_2d(P);j=((P[:,0]+ORG[0]-871900)/2.5).astype(int);i=((6762300-P[:,1]-ORG[1])/2.5).astype(int);ok=(i>=0)&(i<1600)&(j>=0)&(j<1520);r=np.zeros(len(P),bool);r[ok]=M[i[ok],j[ok]];return r
gs=np.arange(-20,LR+21,2.);G=[axr(s) for s in gs];GP=np.array([g[0] for g in G]);GN=np.array([[-math.sin(g[1]),math.cos(g[1])] for g in G]);GK=np.array([axe(min(max(s,0),LR-1e-3))[2] for s in gs])
LIM={}
for sd in (1,-1):
    o=np.arange(3.,18.,.75);m=np.array([masque(FO,GP+sd*x*GN) for x in o]);m=m&np.r_[m[1:],m[-1:]]
    d=np.where(m.any(0),o[m.argmax(0)],99.);d=np.clip(d,HW+2.6,HW+11.)
    for i,(p,n) in enumerate(zip(GP,GN)):                                  # deux parties de la route trop proches
        q=np.hypot(*(GP-p).T);j=(np.abs(gs-gs[i])>60)&(q<40)
        if j.any(): d[i]=min(d[i],q[j].min()/2-1)
    kk=np.array([max(0,(GK[max(0,i-5):i+6]*sd).max()) for i in range(len(gs))]);d=np.minimum(d,np.where(kk>1e-4,.8/np.maximum(kk,1e-4),99))
    d=minimum_filter1d(d,5)
    for i in range(1,len(d)): d[i]=min(d[i],d[i-1]+.8)
    for i in range(len(d)-2,-1,-1): d[i]=min(d[i],d[i+1]+.8)
    LIM[sd]=d
lim=lambda sd,s:float(np.interp(s,gs,LIM[sd]))           # distance de la barriere a l'axe
# ---------- fichier du circuit
pas=lambda k:2. if abs(k)>.012 else 4.
def xml():
    o=[]
    num=lambda n,v,u='m',i=8:o.append(' '*i+f'<attnum name="{n}" unit="{u}" val="{v:.9g}" />')
    st=lambda n,v,i=8:o.append(' '*i+f'<attstr name="{n}" val="{v}" />')
    for i,(l,k,g) in enumerate(segs):
        a,b=SB[i],SB[i+1];ro=g=='route';o.append(f'      <section name="s{i:03d}">')
        if k==0: st('type','str');num('lg',l)
        else: st('type','lft' if k>0 else 'rgt');num('arc',math.degrees(abs(k)*l),'deg');num('radius',1/abs(k))
        num('z start',ZS(a));num('z end',ZS(b));num('profil start tangent',ZT(a)*100,'%');num('profil end tangent',ZT(b)*100,'%')
        num('banking start',0,'deg');num('banking end',0,'deg');st('surface','lc-terre-dirt' if ro else 'lc-herbe-grass');num('profil steps length',pas(k))
        for sd,nn in ((1,'Left'),(-1,'Right')):
            mur=(g=='tete-mur' and sd>0) or (g=='queue-mur' and sd<0)
            w=(lambda s:lim(sd,s)-HW-BD) if ro else (lambda s:3.)
            o.append(f'        <section name="{nn} Side">');num('start width',w(a),'m',10);num('end width',w(b),'m',10);st('surface','lc-herbe-grass',10);o.append('        </section>')
            o.append(f'        <section name="{nn} Border">');num('width',BD,'m',10);num('height',1.2 if mur else 0,'m',10);st('surface','wall' if mur else 'lc-bord-dirt' if ro else 'lc-herbe-grass',10);st('style','wall' if mur else 'plan',10);o.append('        </section>')
            o.append(f'        <section name="{nn} Barrier">');num('width',.1,'m',10);num('height',1.,'m',10);st('surface','barrier',10);st('style','fence',10);o.append('        </section>')
        o.append('      </section>')
    at=lambda s:f's{min(max(np.searchsorted(SB,s,side="right")-1,0),len(segs)-1):03d}'
    cs=np.arange(SD-30,LR,255.);cx=[]
    for i,s in enumerate(cs):
        k=axe(s)[2];sd=-1 if k>=0 else 1;of=HW+sd*(lim(sd,s)-.8)
        cx.append(f'''    <section name="camera{i+1:02d}">
      <attstr name="segment" val="{at(s)}" />
      <attnum name="to right" val="{of:.2f}" />
      <attnum name="to start" val="0" />
      <attnum name="height" val="{3.2 if i%3 else 6}" />
      <attstr name="fov start" val="{at(s-127) if i else 's000'}" />
      <attstr name="fov end" val="{at(s+127) if i<len(cs)-1 else f's{len(segs)-1:03d}'}" />
    </section>''')
    surf=''
    for n,t,mu,rr,ru,lo,gr in (('lc-terre-dirt','lc-terre.png',.80,.030,.008,3.,.012),('lc-bord-dirt','lc-bord.png',.72,.045,.014,2.,.03),('lc-herbe-grass','lc-herbe.png',.55,.08,.02,3.,0)):
        surf+=f'''    <section name="{n}">
      <attstr name="texture name" val="{t}" />
      <attstr name="texture type" val="continuous" />
      <attnum name="texture size" unit="m" val="10" />
      <attnum name="friction" val="{mu}" />
      <attnum name="rolling resistance" val="{rr}" />{f"""
      <attnum name="loose depth" unit="m" val="{gr}" />""" if gr else ""}
      <attnum name="roughness" unit="m" val="{ru}" />
      <attnum name="roughness wavelength" unit="m" val="{lo}" />
    </section>
'''
    for n,f_ in (('wall',.6),('barrier',.5)):
        surf+=f'''    <section name="{n}">
      <attstr name="texture name" val="lc-paille.png" />
      <attnum name="friction" val="{f_}" />
      <attnum name="rolling resistance" val="0.02" />
      <attnum name="roughness" unit="m" val="0" />
      <attnum name="roughness wavelength" unit="m" val="1" />
      <attnum name="rebound" val="0.3" />
      <attnum name="dammage" val="10" />
    </section>
'''
    nl='\n'
    t=f'''<?xml version="1.0" encoding="UTF-8"?>
<!-- Speciale Lannes - Champigny, route ouverte en terre. Fabrique par contenu/outils/lannes-champigny/build.py.
     Trace, altitudes et photo : IGN (BD TOPO, LiDAR HD, BD ORTHO), Licence Ouverte 2.0.
     Mode Rallye seulement : depart {DEP*100:.0f} %, longueur {LONG*100:.0f} %. -->
<!DOCTYPE params SYSTEM "../../../src/libs/tgf/params.dtd">
<params name="{NAME}" type="param" mode="mw">
  <section name="Surfaces">
{surf}  </section>
  <section name="Header">
    <attstr name="name" val="Rallye : Lannes - Champigny" />
    <attstr name="category" val="circuit" />
    <attnum name="version" val="4" />
    <attstr name="author" val="Sebastien et Claude, donnees IGN" />
    <attstr name="copyright" val="Licence Art Libre ; donnees IGN sous Licence Ouverte 2.0" />
    <attstr name="description" val="Speciale de rallye en terre, 4,98 km, en Haute-Marne. Mode Rallye seulement." />
  </section>
  <section name="Rally Stage">
    <attnum name="start" unit="m" val="{TOUT*DEP:.0f}" />
    <attnum name="finish" unit="m" val="{TOUT*(DEP+LONG):.0f}" />
    <attstr name="only" val="yes" />
    <attnum name="max cars" val="6" />
    <attnum name="cars before" val="10" />
  </section>
  <section name="Local Info">
    <attnum name="altitude" unit="m" val="{Zr:.0f}" />
    <attnum name="latitude" unit="deg" val="47.9200" />
    <attnum name="longitude" unit="deg" val="5.3260" />
    <attnum name="time of day" unit="s" val="54000" />
    <attnum name="sun ascension" unit="deg" val="55" />
  </section>
  <section name="Graphic">
    <attstr name="3d description" val="{NAME}.acc" />
    <attstr name="background image" val="background.png" />
    <attnum name="background color R" val="0.5" />
    <attnum name="background color G" val="0.5" />
    <attnum name="background color B" val="0.55" />
    <attnum name="ambient color R" val="0.2" />
    <attnum name="ambient color G" val="0.2" />
    <attnum name="ambient color B" val="0.2" />
    <attnum name="diffuse color R" val="1" />
    <attnum name="diffuse color G" val="1" />
    <attnum name="diffuse color B" val="1" />
    <attnum name="specular color R" val="0.1" />
    <attnum name="specular color G" val="0.1" />
    <attnum name="specular color B" val="0.1" />
    <attnum name="light position x" val="4400" />
    <attnum name="light position y" val="-9000" />
    <attnum name="light position z" val="6000" />
    <section name="Environment Mapping">
      <section name="map 1">
        <attstr name="env map image" val="env.png" />
      </section>
    </section>
  </section>
  <section name="Starting Grid">
    <attnum name="rows" val="1" />
    <attnum name="distance to start" unit="m" val="4.0" />
    <attnum name="distance between columns" unit="m" val="12.0" />
    <attnum name="offset within a column" unit="m" val="0.0" />
    <attnum name="initial height" unit="m" val="0.2" />
  </section>
  <section name="Main Track">
    <attnum name="width" unit="m" val="{W}" />
    <attstr name="surface" val="lc-terre-dirt" />
    <attnum name="profil steps length" unit="m" val="4" />
    <section name="Track Segments">
{nl.join(o)}
    </section>
  </section>
  <section name="Sectors">
    <section name="1">
      <attnum name="distance from start" unit="m" val="{TOUT*DEP+1660:.0f}" />
    </section>
    <section name="2">
      <attnum name="distance from start" unit="m" val="{TOUT*DEP+3320:.0f}" />
    </section>
  </section>
  <section name="Cameras">
{nl.join(cx)}
  </section>
</params>
'''
    os.makedirs(OUT,exist_ok=True);open(f'{OUT}/{NAME}.xml','w',encoding='utf-8').write(t);print('segments',len(segs))
xml()
# ---------- maillage, aux memes endroits que le jeu
stn=[]                                   # (s, P, h, z)
for i,(l,k,g) in enumerate(segs):
    a,b=SB[i],SB[i+1];n=int(l/pas(k))+1;za,zb,ta,tb=ZS(a),ZS(b),ZT(a)*l,ZT(b)*l
    for j in range(n):
        t=j/n;s=a+l*t;p,h,_=axe(s);stn.append((s,p,h,za*(2*t**3-3*t*t+1)+zb*(3*t*t-2*t**3)+ta*(t**3-2*t*t+t)+tb*(t**3-t*t),g))
p,h,_=axe(SB[-1]);stn.append((SB[-1],p,h,ZS(SB[-1]),'queue-mur'))
def off(s,o): p,h=axr(s);return loc(p+o*np.array([-math.sin(h),math.cos(h)]))[0]
B=[]
for s,p,h,z,g in stn:
    n=np.array([-math.sin(h),math.cos(h)]);B.append(np.r_[loc(p-HW*n)[0],z,loc(p+HW*n)[0],z])
os.makedirs('../../../.travail',exist_ok=True);np.save('../../../.travail/bords.npy',np.array(B));open('../../../.travail/cap.txt','w').write(repr(float(h0)))
class Mesh:
    def __init__(s): s.o={}
    def add(s,tex,ch,V,T,UV,two=False,flat=False,layers=None):
        m=s.o.setdefault((tex,ch,two,flat),dict(v=[],i={},t=[],ex=layers))
        def vi(p):
            q=(round(float(p[0]),3),round(float(p[1]),3),round(float(p[2]),3));i=m['i'].get(q)
            if i is None: i=m['i'][q]=len(m['v']);m['v'].append(q)
            return i
        for t in T: m['t'].append([(vi(V[a]),UV[a]) for a in t])
M=Mesh();UP=np.array([0,0,1.])
def quad(tex,ch,a,b,c,d,ua=(0,0),ub=(1,0),uc=(1,1),ud=(0,1),two=False,flat=False): M.add(tex,ch,[a,b,c,d],[(0,1,2),(0,2,3)],[ua,ub,uc,ud],two,flat)
# la route : la vraie, plus 12 m droits aux deux bouts
RS=[(-12.,)+axr(-12.)+(ZS(0),),]+[x[:4] for x in stn if x[4]=='route']+[(LR,)+axr(LR)+(ZS(LR),),(LR+12.,)+axr(LR+12.)+(ZS(LR),)]
X0,Y0,X1,Y1=100.,200.,3800.,4200.         # cadre de la photo du sol, repere du monde (voir sol.py)
def P3(r,o): s,p,h,z=r;q=loc(p+o*np.array([-math.sin(h),math.cos(h)]))[0];return np.array([q[0],q[1],z])
def herbe(ch,V,T,lit=False):
    w=unloc(np.array(V));pres=(w[:,0]>=X0).all() and (w[:,0]<=X1).all() and (w[:,1]>=Y0).all() and (w[:,1]<=Y1).all()
    lit=lit and pres;e_=4.5 if lit else 9
    ex=[(q[0]/e_,q[1]/e_,0,0,*(((x-X0)/(X1-X0),(y-Y0)/(Y1-Y0)) if pres else ((x+2600)/9000,(y+2600)/9000))) for q,(x,y) in zip(V,w)]
    M.add('lc-herbe-litiere.png' if lit else 'lc-herbe.png',f'{ch}{"p" if pres else "l"}',list(V),T,ex,layers='lc-sol-pres.png' if pres else 'lc-sol-loin.png')
bord=[];corr=[];TR=HW+BD
# ornieres en relief : le gravier pousse depasse de 3 cm entre et a cote des traces ; les roues restent a la hauteur de la physique, qui ne change pas
ORN=[-TR,-2.3,-1.9,-1.55,-1.15,-.78,-.42,-.18,.18,.42,.78,1.15,1.55,1.9,2.3,TR]
def orn(o): a=abs(o);return .030*math.exp(-((a-1.75)/.34)**2)+.024*math.exp(-(a/.26)**2)
for A,C in zip(RS[:-1],RS[1:]):
    ch=int((A[0]+20)//160);a,c=A[0],C[0]
    for o1,o2 in zip(ORN[:-1],ORN[1:]):
        V=[P3(A,o1)+UP*orn(o1),P3(C,o1)+UP*orn(o1),P3(C,o2)+UP*orn(o2),P3(A,o2)+UP*orn(o2)];ex=[(s/6,(o+TR)/(2*TR),0,0,s/230,(o+TR)/(2*TR)) for s,o in ((a,o1),(c,o1),(c,o2),(a,o2))]
        M.add('lc-terre.png',ch,V,[(0,1,2),(0,2,3)],ex,layers='lc-nuance.png')
    for sd in (1,-1):
        da,dc=lim(sd,a),lim(sd,c);sb=da<HW+6 and all(masque(FO,unloc(P3(A,sd*(da+x_))[:2]))[0] for x_ in (0,2.5));wa,wc=(TR+.55+.35*math.sin(a/7.)+.2*math.sin(a/2.9),TR+.55+.35*math.sin(c/7.)+.2*math.sin(c/2.9)) if sb else (da,dc)
        for u1,u2,v1,v2,lt in (((TR,TR,wa,wc,False),(wa,wc,da,dc,True)) if sb else ((TR,TR,da,dc,False),)):
            V=[P3(A,sd*u1),P3(C,sd*u2),P3(C,sd*v2),P3(A,sd*v1)];V=V if sd>0 else V[::-1];herbe(f'B{ch}_',V,[(0,1,2),(0,2,3)],lt)
        bord.append((P3(A,sd*da),P3(C,sd*dc)))
    corr.append(Polygon([P3(A,-lim(-1,a))[:2],P3(C,-lim(-1,c))[:2],P3(C,lim(1,c))[:2],P3(A,lim(1,a))[:2]]).buffer(.02))
CO=unary_union(corr);CP=prepared.prep(CO)
# ---------- terrain
WD=np.c_[D[:,:2]-ORG,D[:,2]-Zr];LO=np.load('loin.npy')-ORG;ZL=np.array([float(v) for v in open('z/loin.txt').read().split(',')])-Zr;NL=194
TOUS=np.r_[WD,np.c_[LO[:NL],ZL[:NL]]];H_=LO[NL:][::4]-np.array([1900.,2200.]);H2=np.array([1900.,2200.])+H_/np.hypot(*H_.T)[:,None]*4300
TOUS=np.r_[TOUS,np.c_[H2,ZL[NL::4]]];_,u=np.unique(np.round(TOUS[:,:2]),axis=0,return_index=True);DEM=CloughTocher2DInterpolator(TOUS[u,:2],TOUS[u,2])
B3=np.array([q for a,b_ in bord for q in (a,b_)]+[P3(RS[0],o) for o in (-3,0,3)]+[P3(RS[-1],o) for o in (-3,0,3)]);bt=cKDTree(B3[:,:2]);AX=cKDTree(GP)
PT=[B3]
def maille(pas_,r0,r1,x0=-2600,x1=6400,y0=-2300,y1=6700):
    x,y=np.meshgrid(np.arange(x0,x1,pas_),np.arange(y0,y1,pas_));x[1::2]+=pas_/2;P=np.c_[x.ravel(),y.ravel()];d=AX.query(P)[0];P=P[(d>=r0)&(d<r1)];z=DEM(P);ok=np.isfinite(z);P,z=P[ok],z[ok]
    L=loc(P);d,ix=bt.query(L,k=4)
    w=1/(d+.5)**2;zb=(B3[ix,2]*w).sum(1)/w.sum(1);t=np.clip((d[:,0]-3)/22,0,1);t=t*t*(3-2*t);z=zb*(1-t)+z*t
    ok=d[:,0]>3.;k=ok&~contains_xy(CO.buffer(2.5),L[:,0],L[:,1]);PT.append(np.c_[L,z][k])
maille(11.,0,45);maille(26.,45,220);maille(60.,220,700);maille(210.,700,1e9)
TP=np.vstack(PT);_,u=np.unique(np.round(TP[:,:2],1),axis=0,return_index=True);TP=TP[np.sort(u)];tri=Delaunay(TP[:,:2]);cen=TP[tri.simplices][:,:,:2].mean(1);CI=CO.buffer(-.15)
ground=LinearNDInterpolator(tri,TP[:,2]);dans=contains_xy(CI,cen[:,0],cen[:,1]);nt=0
for t,c in zip(tri.simplices[~dans],cen[~dans]):
    V=TP[t];e1,e2=V[1]-V[0],V[2]-V[0]
    if e1[0]*e2[1]-e1[1]*e2[0]<0: V=V[::-1]
    far=AX.query(unloc(c)[0])[0]>800;c_=1400 if far else 350;herbe(f'T{int(c[0]//c_)}_{int(c[1]//c_)}{"L" if far else ""}_',V,[(0,1,2)],not far and masque(FO,unloc(V)).all());nt+=1
print('terrain',nt)
def gz(x,y):
    z=float(ground(x,y));return z if z==z else 0.
exec(open('decor.py').read())
def write(fn):
    FL.o={k_:b_ for k_,b_ in FL.o.items() if b_['f']};f=open(fn,'w');f.write('AC3Db\nMATERIAL "" rgb 0.60 0.60 0.60  amb 0.80 0.80 0.80  emis 0.40 0.40 0.40  spec 0.05 0.05 0.05  shi 50  trans 0\n'+f'OBJECT world\nkids {len(M.o)+len(FL.o)}\n');nT=0
    for j,((tex,c_,two,flat),m) in enumerate(sorted(M.o.items(),key=lambda x:(x[0][0].endswith('_n.png'),str(x[0])))):
        f.write(f'OBJECT poly\nname "{"TKMN" if m["ex"] else "OBJ"}{j}"\n')
        if m['ex']: f.write(f'texture "{tex}" base\ntexture empty_texture_no_mapping tiled\ntexture "{m["ex"]}" skids\ntexture empty_texture_no_mapping shad\n')
        else: f.write(f'texture "{tex}"\n')
        f.write(f'numvert {len(m["v"])}\n')
        for x,y,z in m['v']: f.write(f'{x+SH[0]:.3f} {z+SH[2]:.3f} {-(y+SH[1]):.3f} 0 1 0\n')
        f.write(f'numsurf {len(m["t"])}\n');fl=(0 if flat else 0x10)|(0x20 if two else 0)
        for t in m['t']: f.write(f'SURF 0x{fl:02x}\nmat 0\nrefs 3\n'+''.join(f'{i} '+' '.join(f'{v:.4f}' for v in u)+'\n' for i,u in t));nT+=1
        f.write('kids 0\n')
    nF=ecrire_flore(f);f.close();print('triangles',nT,'+ flore',nF,'objets',len(M.o),'+',len(FL.o),'Mo',os.path.getsize(fn)//2**20)
SH=[float(v) for v in open('shift.txt').read().split()] if os.path.exists('shift.txt') else [0,0,0]
write(f'{OUT}/{NAME}.acc')
