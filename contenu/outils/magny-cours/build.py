import sys,os,math,numpy as np
sys.path[:0]=['.']
from scipy.interpolate import CubicSpline,RegularGridInterpolator,LinearNDInterpolator
from scipy.ndimage import gaussian_filter1d
from scipy.spatial import Delaunay,cKDTree
from shapely.geometry import Polygon,LineString,Point
from shapely.ops import unary_union
from shapely.strtree import STRtree
from shapely import prepared
import zones as Z
OUT='../../tracks/circuit/magny-cours';NAME='magny-cours';W=10.7;HW=W/2
# zones.py et decor.py comptent les metres sur le premier releve (4452,67 m) ; cv() les passe sur l'axe actuel.
# repere.npy : ancien s, nouveau s, decalage lateral de l'axe (+ a gauche). largeur.npy : vrais bords, mesures tous les metres.
CV=np.load('repere.npy');LT1=CV[-1,0];LT2=CV[-1,1]
def cv(s): k=math.floor(s/LT1) if s<LT1 or s>LT1 else 0;return float(np.interp(s-k*LT1,CV[:,0],CV[:,1]))+k*LT2
def vc(s): return float(np.interp(s%LT2,CV[:,1],CV[:,0]))
def dec(s): return float(np.interp(s%LT2,CV[:,1],CV[:,2]))
BP_=np.load('largeur.npy')
S0=round(cv(25.0),3)
f=np.load('fit.npz');K0,L0=f['k'],f['L'];X0=f['x0'];LT=L0.sum()
# les virages de plus de 5 km de rayon deviennent des droites (precision du jeu), puis on referme la boucle
def fin(K):
    x,y,h=X0
    for k,l in zip(K,L0):
        m=h+k*l/2;c=l*np.sinc(k*l/2/np.pi);x+=c*math.cos(m);y+=c*math.sin(m);h+=k*l
    return np.array([x-X0[0],y-X0[1],h-X0[2]])
turn=round(fin(K0)[2]/(2*math.pi))*2*math.pi
K0=np.where(np.abs(K0)<2e-4,0,K0)
for _ in range(6):
    e=fin(K0)-[0,0,turn];w=np.minimum(np.abs(K0),.02);J=np.array([(fin(K0+np.eye(len(K0))[i]*1e-7)-fin(K0))/1e-7 for i in range(len(K0))]).T
    K0=K0-w**2*(J.T@np.linalg.solve((J*w**2)@J.T,e))
print('fermeture',fin(K0)-[0,0,turn],'recalage max',np.abs(K0-np.where(np.abs(f['k'])<2e-4,0,f['k'])).max())
# ---------- axe exact
SB=np.r_[0,np.cumsum(L0)]
PB=[X0[:2]];HB=[X0[2]]
def step(p,h,k,u):
    m=h+k*u/2;c=u*np.sinc(k*u/2/np.pi);return np.array([p[0]+c*math.cos(m),p[1]+c*math.sin(m)]),h+k*u
for k,l in zip(K0,L0):
    p,h=step(PB[-1],HB[-1],k,l);PB.append(p);HB.append(h)
def axe(s):
    s=s%LT;i=min(np.searchsorted(SB,s,side='right')-1,len(K0)-1);p,h=step(PB[i],HB[i],K0[i],s-SB[i]);return p,h,K0[i]
assert abs(LT-LT2)<1e-6
# la zone des stands va de 4300 a 62
STA,STB=round(cv(4300),3),round(cv(62),3)
# ---------- altitude (IGN RGE ALTI, tous les 30 m)
zi=np.array([float(v) for v in open('z_axe.txt').read().replace('\n','').split(',')])[:150]
q=np.arange(151)*LT1/150
zc=CubicSpline(q,np.r_[zi,zi[0]],bc_type='periodic');fs=np.arange(0,LT,2.);zz=gaussian_filter1d(zc([vc(s) for s in fs]),9,mode='wrap')
ZS=CubicSpline(np.r_[fs,LT],np.r_[zz,zz[0]],bc_type='periodic')
# devers mesure : IGN LiDAR HD (50 cm), altitude a 4,5 m a gauche et a droite de l'axe, tous les 49,4 m (devers.txt)
from scipy.interpolate import PchipInterpolator
dv=np.array([float(v) for v in open('devers.txt').read().replace('\n','').split(',')]).reshape(-1,2);qd=np.arange(-3,94)*LT/90
bb=gaussian_filter1d(PchipInterpolator(qd,np.r_[(dv[-3:,1]-dv[-3:,0]),(dv[:,1]-dv[:,0]),(dv[:4,1]-dv[:4,0])]/9)(fs),4,mode='wrap')
# et l'altitude de l'axe est recalee dessus
ec=dv.mean(1)-CubicSpline(np.r_[fs,LT],np.r_[zz,zz[0]],bc_type='periodic')(np.arange(90)*LT/90);zz=zz+gaussian_filter1d(PchipInterpolator(qd,np.r_[ec[-3:],ec,ec[:4]])(fs),9,mode='wrap')
ZS=CubicSpline(np.r_[fs,LT],np.r_[zz,zz[0]],bc_type='periodic')
BK=CubicSpline(np.r_[fs,LT],np.r_[bb,bb[0]],bc_type='periodic') # >0 : virage a gauche -> gauche plus basse
# ---------- zones
c3=lambda s:9999. if s>4900 else round(cv(s),3)
Z.G=[(c3(z[0]),c3(z[1]))+z[2:] for z in Z.G];Z.D=[(c3(z[0]),c3(z[1]))+z[2:] for z in Z.D]
Z.KG,Z.KD=[[(c3(a),c3(b)) for a,b in T] for T in (Z.KG,Z.KD)];Z.PG,Z.PD=[[(c3(z[0]),c3(z[1]))+z[2:] for z in T] for T in (Z.PG,Z.PD)]
Z.KO={k:[(c3(a),c3(b)) for a,b in T] for k,T in Z.KO.items()};Z.KT={k:[(c3(a),c3(b)) for a,b in T] for k,T in Z.KT.items()}
def zone(T,s):
    for z in T:
        if z[0]<=s<z[1]: return z
def zval(z,s):
    e=min(z[1],LT);t=(s-z[0])/(e-z[0]);return z[3]+(z[4]-z[3])*t,z[6]+(z[7]-z[6])*t
def inr(T,s): return next((r for r in T if r[0]<=s<r[1]),None)
# ---------- segments
cuts=set(np.round(SB[:-1],3))|{S0}
for T in (Z.G,Z.D): cuts|={float(z[0]) for z in T}
hard=set(float(z[0]) for T in (Z.G,Z.D) for z in T)|{S0}
for T in (Z.KG,Z.KD):
    for a,b in T: cuts|={float(a),float(min(b,LT-1))}
c=sorted(x for x in cuts if 0<=x<LT);out=[]
sbs=set(np.round(SB[:-1],3))
for x in c:
    if out and x-out[-1]<1.2 and x not in hard|sbs: continue
    if out and x-out[-1]<1.2 and out[-1] not in hard|sbs: out[-1]=x;continue
    if out and x-out[-1]<.02: continue
    out.append(x)
c=out;i0=c.index(S0)
c=c[i0:]+[x+LT for x in c[:i0]]+[S0+LT]
segs=[]
for a,b in zip(c[:-1],c[1:]):
    # une coupure ignoree peut laisser deux courbures dans un segment : moyenne exacte de l'angle
    h=lambda s:(np.interp(s%LT,SB,HB)+(HB[-1]-HB[0])*(s//LT))
    segs.append([a,b,(h(b)-h(a))/(b-a)])
# ---------- distance des barrieres : pas de chevauchement entre deux parties de la piste
st=np.arange(0,LT,3.);PA=np.array([axe(s)[0] for s in st]);HA=np.array([axe(s)[1] for s in st])
core=[LineString([PA[i],PA[(i+1)%len(st)]]) for i in range(len(st))];tree=STRtree(core)
def dlim(s,side):
    p,h,k=axe(s);n=np.array([-math.sin(h),math.cos(h)])*side
    lim=60.
    a=p+n*HW;b=p+n*(HW+90);ray=LineString([a,b])
    for j in tree.query(ray):
        ds=abs((st[j]-s+LT/2)%LT-LT/2)
        if ds<45: continue
        x=ray.intersection(core[j])
        if not x.is_empty: lim=min(lim,(ray.project(Point(x.coords[0]))-HW)/2-1.)
    for u in (-9,-6,-3,0,3,6,9):
        kk=axe(s+u)[2]*side
        if kk>1e-4: lim=min(lim,.82*(1/kk-HW))
    return lim
gs=np.arange(0,LT,2.);LIM={}
for side in (1,-1):
    l=np.array([dlim(s,side) for s in gs])
    # la limite varie doucement le long de la piste (45 degres au plus)
    for r in range(3):
        for i in range(len(l)*2): l[i%len(l)]=min(l[i%len(l)],l[(i-1)%len(l)]+2.)
        for i in range(len(l)*2,0,-1): l[i%len(l)]=min(l[i%len(l)],l[(i+1)%len(l)]+2.)
    LIM[side]=np.maximum(l,2.2)
def ext(side,s):
    # bitume en plus de la largeur fixe du jeu, pour atteindre le vrai bord de piste
    z=zone(Z.G if side>0 else Z.D,s%LT)
    if z and z[2]=='w': return 0.
    return max(0.,float(np.interp(s%LT,np.arange(len(BP_)+1),np.r_[BP_[:,0 if side>0 else 1],BP_[0,0 if side>0 else 1]]))-HW)
def side_vals(side,z,s):
    bw,d=zval(z,s);e=ext(side,s);sh=-side*dec(s);d=max(d+sh,e+3.2)
    bw=.6 if z[2]=='w' else max(bw+sh,e+.3) if bw>3 else e+bw
    d=min(d,np.interp(s%LT,np.r_[gs,LT],np.r_[LIM[side],LIM[side][0]]));bw=min(bw,d-.6);return bw,d
# ---------- repere du jeu : bord droit de la ligne de depart = origine, axe x vers l'avant
p0,h0,_=axe(S0);h0w=h0;R0=p0-HW*np.array([-math.sin(h0),math.cos(h0)]);ca,sa=math.cos(-h0),math.sin(-h0);Zr=float(ZS(S0))
def loc(P):
    P=np.atleast_2d(np.asarray(P,float))-R0;return np.c_[P[:,0]*ca-P[:,1]*sa,P[:,0]*sa+P[:,1]*ca]
STEP=4.0;pas=lambda k:1.2 if abs(k)>.04 else 2. if abs(k)>.012 else 4.;HK=float(os.environ.get('HK','.02'))
mat={'a':'road1','g':'grass','v':'gravel','p':'road1-pits'}
VU={}
def xml():
    o=[];pits={};VU.clear()
    def num(n,v,u=None,ind=8): o.append(' '*ind+f'<attnum name="{n}"'+(f' unit="{u}"' if u else '')+f' val="{v:.6g}" />' if n not in('lg','arc','radius') else ' '*ind+f'<attnum name="{n}" unit="{u}" val="{v:.9g}" />')
    def st_(n,v,ind=8): o.append(' '*ind+f'<attstr name="{n}" val="{v}" />')
    for i,(a,b,k) in enumerate(segs):
        nm=f's{i:03d}';m=((a+b)/2)%LT
        if abs(a-STA)<.01: nm='stands-debut'
        if abs(b-LT-STB)<.01 or abs(b-STB)<.01: nm='stands-fin'
        segs[i]=segs[i][:3]+[nm]
        o.append(f'      <section name="{nm}">')
        ln=b-a
        if abs(k)<2e-5: st_('type','str');num('lg',ln,'m')
        else: st_('type','lft' if k>0 else 'rgt');num('arc',math.degrees(abs(k)*ln),'deg');num('radius',1/abs(k),'m')
        num('z start',float(ZS(a%LT))-Zr,'m');num('z end',float(ZS(b%LT))-Zr,'m')
        num('profil start tangent',float(ZS(a%LT,1))*100,'%');num('profil end tangent',float(ZS(b%LT,1))*100,'%')
        num('banking start',-math.degrees(math.atan(BK(a%LT))),'deg');num('banking end',-math.degrees(math.atan(BK(b%LT))),'deg')
        st_('surface','asphalt');num('profil steps length',pas(k),'m')
        for side,T,KT,nn in ((1,Z.G,Z.KG,'Left'),(-1,Z.D,Z.KD,'Right')):
            z=zone(T,m);bw,_=side_vals(side,z,m);s1=side_vals(side,z,max(a%LT,z[0]))[1];bb=b%LT if b%LT>a%LT else LT;s2=side_vals(side,z,bb-1e-6)[1]
            e=ext(side,m);large=zval(z,m)[0]>3;kr=inr(KT,m) and z[2]!='w';plus=e>.3 and z[2]!='w';kerb=kr and not large and not plus
            # bande principale, bordure, quatrieme bande (Left Kerb / Right Kerb), bas-cote : voir travaux/accords-circuit.md
            # la bordure en "asphalt" va jusqu'a la ligne blanche ; un degagement est en "road1", sinon il compterait comme piste
            qu=None;deg=large and z[2]!=z[5]
            if z[2]=='w': B_=(bw,1.,'wall','wall')
            elif plus:
                B_=(e,0,'asphalt','plan')
                if deg and (z[2]=='a' or not kr): qu=(bw-e,mat[z[2]])
                elif kr: qu=(1.2,'curb-magny')
            elif kerb: B_=(1.2,HK,'curb-magny','curb')
            elif kr: # vibreur a plat devant un degagement
                B_=(1.2,0,'curb-magny','plan')
                if deg: qu=(bw-1.2,mat[z[2]])
            else: B_=(bw,0,mat[z[2]],'plan')
            bw=B_[0];w1,w2=max(s1-bw,.4),max(s2-bw,.4)
            if qu: qu=(min(qu[0],w1,w2),qu[1]);VU[qu[1]]=VU.get(qu[1],0)+b-a
            if kr and not (B_[2]=='curb-magny' or qu and qu[1]=='curb-magny'): VU['vibreur seulement peint']=VU.get('vibreur seulement peint',0)+b-a
            o.append(f'        <section name="{nn} Side">');num('start width',w1,'m',10);num('end width',w2,'m',10);st_('surface',mat[z[5]],10);o.append('        </section>')
            o.append(f'        <section name="{nn} Border">');num('width',bw,'m',10);num('height',B_[1],'m',10);st_('surface',B_[2],10);st_('style',B_[3],10);o.append('        </section>')
            if qu: o.append(f'        <section name="{nn} Kerb">');num('width',qu[0],'m',10);num('height',0,'m',10);st_('surface',qu[1],10);o.append('        </section>')
            br=z[8];o.append(f'        <section name="{nn} Barrier">');num('width',.1,'m',10);num('height',3. if br in 'fcx' else 1.1,'m',10);st_('surface','tire-wall' if br=='t' else 'wall' if br in 'cx' else 'barrier',10);st_('style','wall' if br in 'cx' else 'fence',10);o.append('        </section>')
        o.append('      </section>')
    seg='\n'.join(o)
    def at(s):
        s=s if s>=S0 else s+LT
        return next(x[3] for x in segs if x[0]<=s<x[1])
    cams=[(90,-14,6,'d'),(300,-30,8,'d'),(560,20,9,'g'),(840,24,9,'g'),(1200,-12,7,'d'),(1500,18,10,'g'),(1705,24,8,'g'),(1960,24,8,'g'),(2230,-18,7,'d'),(2420,-22,8,'d'),(2560,-30,10,'d'),(2760,-13,7,'d'),(3000,-7,9,'d'),(3230,26,9,'g'),(3440,14,7,'g'),(3590,15,7,'g'),(3800,6,8,'g'),(4000,-20,7,'d'),(4130,24,7,'g'),(4250,-16,8,'d'),(4400,-9,8,'d')]
    cams=[(cv(c[0]),)+c[1:] for c in cams];cx=[];M=[]
    for i,(s,o_,h_,_) in enumerate(cams):
        prev=cams[i-1][0] if i else cams[-1][0]-LT;nxt=cams[(i+1)%len(cams)][0]+(0 if i+1<len(cams) else LT)
        a=((s+prev)/2)%LT;b=((s+nxt)/2)%LT
        # "to right" est compte depuis le bord droit
        cx.append(f'''    <section name="camera{i+1:02d}">
      <attstr name="segment" val="{at(s)}" />
      <attnum name="to right" val="{HW+o_:.2f}" />
      <attnum name="to start" val="0" />
      <attnum name="height" val="{h_}" />
      <attstr name="fov start" val="{at(a)}" />
      <attstr name="fov end" val="{at(b)}" />
    </section>''')
    t=f'''<?xml version="1.0" encoding="UTF-8"?>
<!-- Circuit de Nevers Magny-Cours, trace Grand Prix. Fabrique par contenu/outils/magny-cours/build.py.
     Trace et altitudes : IGN (BD TOPO, RGE ALTI, BD ORTHO), Licence Ouverte 2.0. -->
<!DOCTYPE params SYSTEM "../../../src/libs/tgf/params.dtd">
<params name="{NAME}" type="param" mode="mw">
  <section name="Surfaces">
{open('surfaces.txt').read()}    <section name="curb-magny">
      <attstr name="texture name" val="nm-curb.png" />
      <attnum name="friction" val="1.1" />
      <attnum name="rolling resistance" val="0.02" />
      <attnum name="roughness" unit="m" val="0.012" />
      <attnum name="roughness wavelength" unit="m" val="0.5" />
    </section>
  </section>
  <section name="Header">
    <attstr name="name" val="Nevers Magny-Cours" />
    <attstr name="category" val="circuit" />
    <attnum name="version" val="4" />
    <attstr name="author" val="Sebastien et Claude, donnees IGN" />
    <attstr name="copyright" val="Licence Art Libre ; donnees IGN sous Licence Ouverte 2.0" />
    <attstr name="description" val="Le circuit Grand Prix de Nevers Magny-Cours : grande courbe, Estoril, epingle d'Adelaide, Lycee. 30 m de denivele." />
  </section>
  <section name="Local Info">
    <attstr name="station" val="LFQG" />
    <attnum name="altitude" unit="m" val="{Zr:.0f}" />
    <attnum name="latitude" unit="deg" val="46.8640" />
    <attnum name="longitude" unit="deg" val="3.1636" />
    <attnum name="time of day" unit="s" val="50400" />
    <attnum name="sun ascension" unit="deg" val="50" />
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
    <attnum name="rows" val="2" />
    <attstr name="pole position side" val="right" />
    <attstr name="pole position side rolling" val="left" />
    <attnum name="distance to start" unit="m" val="8.0" />
    <attnum name="distance between columns" unit="m" val="16.0" />
    <attnum name="offset within a column" unit="m" val="8.0" />
    <attnum name="initial height" unit="m" val="0.2" />
  </section>
  <section name="Main Track">
    <attnum name="width" unit="m" val="{W}" />
    <attstr name="surface" val="asphalt" />
    <attnum name="profil steps length" unit="m" val="{STEP}" />
    <section name="Pits">
      <attnum name="pit style" val="1" />
      <attstr name="side" val="left" />
      <attstr name="entry" val="{at(cv(float(os.environ.get('ENTREE','4160'))))}" />
      <attstr name="start" val="stands-debut" />
      <attstr name="end" val="stands-fin" />
      <attstr name="exit" val="{at(cv(170))}" />
      <attnum name="length" unit="m" val="10.5" />
      <attnum name="width" unit="m" val="5.0" />
      <attnum name="max pits" val="20" />
      <attnum name="speed limit" unit="km/h" val="80" />
    </section>
    <section name="Track Segments">
{seg}
    </section>
  </section>
  <section name="Sectors">
    <section name="1">
      <attnum name="distance from start" unit="m" val="{(1610-186)*LT/4411:.1f}" />
    </section>
    <section name="2">
      <attnum name="distance from start" unit="m" val="{(3219-186)*LT/4411:.1f}" />
    </section>
  </section>
<!--FEUX-->
  <section name="Cameras">
{chr(10).join(cx)}
  </section>
</params>
'''
    open(f'{OUT}/{NAME}.xml','w',encoding='utf-8').write(t);print('segments',len(segs))
xml()
# ---------- maillage : memes pas que le jeu
stn=[] # (s, P monde, h, zL, zR)
iv=[]  # (station i, segment)
def zedge(s):
    z=float(ZS(s%LT))-Zr;b=float(BK(s%LT))*HW;return z-b,z+b
for a,b,k,nm in segs:
    n=int((b-a)/pas(k))+1
    # le jeu interpole avec la meme courbe (Hermite entre bouts de segment)
    za,zb=float(ZS(a%LT))-Zr,float(ZS(b%LT))-Zr;ta,tb=float(ZS(a%LT,1))*(b-a),float(ZS(b%LT,1))*(b-a);ba,b2=float(BK(a%LT))*HW,float(BK(b%LT))*HW
    for j in range(n):
        for e in ((j,j+1)):
            pass
        t=j/n;H=lambda y0,y1:y0*(2*t**3-3*t*t+1)+y1*(3*t*t-2*t**3)+ta*(t**3-2*t*t+t)+tb*(t**3-t*t)
        s=a+(b-a)*t;p,h,_=axe(s);stn.append((s,p,h,H(za-ba,zb-b2),H(za+ba,zb+b2)));iv.append(((a+b)/2,a,b))
N=len(stn);stn.append((S0+LT,)+stn[0][1:]);print('stations',N)
class Mesh:
    def __init__(s): s.o={}
    def add(s,tex,chunk,V,T,UV,two=False,flat=False,layers=None):
        m=s.o.setdefault((tex,chunk,two,flat),dict(v=[],i={},t=[],ex=layers))
        def vi(p):
            key=(round(p[0],3),round(p[1],3),round(p[2],3));i=m['i'].get(key)
            if i is None: i=m['i'][key]=len(m['v']);m['v'].append(key)
            return i
        for t in T: m['t'].append([(vi(V[a]),UV[a]) for a in t])
M=Mesh()
def quad(tex,ch,a,b,c,d,ua,ub,uc,ud,two=False,flat=False): # a,b,c,d dans le sens direct
    M.add(tex,ch,[a,b,c,d],[(0,1,2),(0,2,3)],[ua,ub,uc,ud],two,flat)
def P3(st_,off):
    s,p,h,zl,zr=st_;q=p+off*np.array([-math.sin(h),math.cos(h)]);l=loc(q)[0]
    z=zl if off>=HW else zr if off<=-HW else (zl+zr)/2+(zl-zr)/2*off/HW
    return np.array([l[0],l[1],z])
def ch(s): return int((s-S0)//180)
def unloc(P):
    P=np.atleast_2d(np.asarray(P,float)[...,:2]);return np.c_[P[:,0]*ca+P[:,1]*sa,-P[:,0]*sa+P[:,1]*ca]+R0
def herbe(c_,V,T):
    w=unloc(np.array(V));pres=(w[:,0]>100).all() and (w[:,0]<1000).all() and (w[:,1]>-200).all() and (w[:,1]<1060).all()
    ex=[(p[0]/14,p[1]/14,0,0,*(((x-100)/900,(y+200)/1260) if pres else ((x+1400)/3900,(y+1800)/4300))) for p,(x,y) in zip(V,w)]
    M.add('nm-grass.png',c_+('p' if pres else 'l') if isinstance(c_,str) else f'{c_}'+('p' if pres else 'l'),list(V),T,ex,layers='nm-sol-pres.png' if pres else 'nm-sol-loin.png')
# trajectoire (ligne sombre)
from scipy.sparse import diags,csr_matrix
from scipy.optimize import lsq_linear
ss=np.linspace(S0,S0+LT,int(LT/6),endpoint=False);pp=np.array([axe(s)[0] for s in ss]);hh=np.array([axe(s)[1] for s in ss]);nn=np.c_[-np.sin(hh),np.cos(hh)];n_=len(ss)
D2=csr_matrix(np.roll(np.eye(n_),1,1)+np.roll(np.eye(n_),-1,1)-2*np.eye(n_))
from scipy.sparse import vstack
Am=vstack([D2@diags(nn[:,0]),D2@diags(nn[:,1]),diags(np.full(n_,.004))]).tocsr();bm=-np.r_[D2@pp[:,0],D2@pp[:,1],np.zeros(n_)]
rl=lsq_linear(Am,bm,(np.array([-4.-ext(-1,s) for s in ss]),np.array([4.+ext(1,s) for s in ss])),max_iter=200).x;RL=lambda s:np.interp((s-S0)%LT,np.r_[ss-S0,LT],np.r_[rl,rl[0]])
np.save('../../../.travail/rl.npy',np.c_[ss,rl])
tw={'a':('nm-asphalt-degagement.png',5.),'g':('nm-grass.png',14.),'v':('nm-gravel.png',9.),'p':('nm-asphalt-degagement.png',5.),'B':('nm-asphalt-bleu.png',4.),'V':('nm-asphalt-vert.png',4.),'O':('nm-asphalt-orange.png',3.)}
bar={1:[],-1:[]};corr=[]
LN='nm-asphalt-ligne.png';NEUF=[(cv(1440),cv(1665)),(cv(3290),cv(3785))]   # bitume plus sombre sur la photo
for i in range(N):
    A,B=stn[i],stn[i+1];m,sa_,sb_=iv[i];mm=m%LT
    sA,sB=A[0],(B[0] if i<N-1 else S0+LT);c_=ch(sA)
    # piste : bandes en travers, jusqu'aux vrais bords ; la ligne blanche fait 15 cm
    U=lambda s:(s-S0)*round(LT/W/4)/LT;U2=lambda s:(s-S0)*30/LT;tb_='nm-asphalt-neuf.png' if any(a<=mm<b for a,b in NEUF) else 'nm-asphalt.png'
    def bande(s):
        r,l=-HW-ext(-1,s),HW+ext(1,s);i_=np.linspace(-HW+.15,HW-.15,5)
        return [r,r+.15,max(r+.15,min(-HW,i_[0]))]+[*i_]+[min(l-.15,max(HW,i_[-1])),l-.15,l]
    oA,oB=bande(sA),bande(sB)
    for j in range(len(oA)-1):
        a,b,a2,b2=oA[j],oA[j+1],oB[j],oB[j+1]
        if b-a<1e-3 and b2-a2<1e-3: continue
        V=[P3(A,a),P3(B,a2),P3(B,b2),P3(A,b)]
        if j in(0,len(oA)-2): quad(LN,c_,*V,(sA,0),(sB,0),(sB,1),(sA,1));continue
        ex=[]
        for (s,o_) in ((sA,a),(sB,a2),(sB,b2),(sA,b)): ex.append((U(s),(o_+HW)/W,0,0,U2(s),.5+(o_-RL(s))/18))
        M.add(tb_,c_,V,[(0,1,2),(0,2,3)],ex,layers='nm-trajectoire.png')
    for side,T,KT,PT in ((1,Z.G,Z.KG,Z.PG),(-1,Z.D,Z.KD,Z.PD)):
        z=zone(T,mm);la=sa_%LT;lb=la+(sb_-sa_)
        def lin(s):
            d0=side_vals(side,z,max(la,z[0]))[1];d1=side_vals(side,z,min(lb,min(z[1],LT))-1e-6)[1];t=(s-sa_)/(sb_-sa_)
            bw=side_vals(side,z,min(max(la+(s-sa_),z[0]),min(z[1],LT)-1e-6))[0];return bw,d0+(d1-d0)*t
        (wa,da),(wb,db)=lin(sA),lin(sB)
        if i==N-1 or sB>=sb_-1e-6: (wb,db)=lin(sb_)
        ea,eb=ext(side,sA),ext(side,sB);kerb=inr(KT,mm);flatk=kerb and (zval(z,mm)[0]>3 or ext(side,mm)>.3);pt=inr(PT,mm)
        L=[] # (off a, off b, matiere)
        if z[2]=='w':
            L=[(.6,.6,'W'),(da,db,z[5])]
        else:
            if kerb: L.append((ea+1.2,eb+1.2,'K' if not flatk else 'k'))
            base=1.2 if kerb else 0;ba_,bb_=ea+base,eb+base
            if kerb and zval(z,mm)[0]<=3: wa,wb=ba_,bb_
            if inr(Z.KO[side],mm): ba_+=1.3;bb_+=1.3;L.append((ba_,bb_,'O'))
            if inr(Z.KT[side],mm): ba_+=1.1;bb_+=1.1;L.append((ba_,bb_,'D'))
            if pt:
                L.append((ba_+pt[2],bb_+pt[2],'B'))
                if pt[3]: L.append((ba_+pt[2]+pt[3],bb_+pt[2]+pt[3],'V'))
                if z[2]=='g' and not kerb and pt[2]<3: pass
            L.append((wa,wb,z[2]));L.append((da,db,z[5]))
        x0,x1=ea,eb
        for oa,ob,mt in L:
            oa=min(max(oa,x0),da);ob=min(max(ob,x1),db)
            if oa-x0<1e-3 and ob-x1<1e-3: continue
            q=[P3(A,side*(HW+x0)),P3(B,side*(HW+x1)),P3(B,side*(HW+ob)),P3(A,side*(HW+oa))]
            if mt in 'Kk':
                hk=HK if mt=='K' else .004;q[2][2]+=hk;q[3][2]+=hk
                u=[(sA/7,0),(sB/7,0),(sB/7,1),(sA/7,1)];tx='nm-curb.png'
                if mt=='K': # petite marche derriere
                    e=[q[3],q[2],q[2]-[0,0,HK],q[3]-[0,0,HK]];quad('nm-asphalt-degagement.png',c_,*e,(0,0),(1,0),(1,.1),(0,.1),two=True)
            elif mt=='W':
                w0=[q[0],q[1],q[2],q[3]];up=[p+[0,0,1.0] for p in w0];ua,ub=sA/4,sB/4
                quad('nm-wall-beton.png',c_,w0[0],w0[1],up[1],up[0],(ua,0),(ub,0),(ub,1),(ua,1),two=True,flat=True)
                quad('nm-wall-beton.png',c_,w0[3],w0[2],up[2],up[3],(ua,0),(ub,0),(ub,1),(ua,1),two=True,flat=True)
                quad('nm-wall-beton.png',c_,up[0],up[1],up[2],up[3],(ua,.9),(ub,.9),(ub,1),(ua,1),two=True,flat=True)
                x0,x1=oa,ob;continue
            elif mt=='D': tx='nm-asphalt-dents.png';u=[(sA/9.6,0),(sB/9.6,0),(sB/9.6,1),(sA/9.6,1)]
            else:
                tx,sc=tw[mt];u=[(p[0]/sc,p[1]/sc) for p in q]
            if mt=='g': q_=q if side>0 else q[::-1];herbe(c_,q_,[(0,1,2),(0,2,3)]);x0,x1=oa,ob;continue
            if side>0: quad(tx,c_,*q,*u)
            else: quad(tx,c_,q[3],q[2],q[1],q[0],u[3],u[2],u[1],u[0])
            x0,x1=oa,ob
        bar[side].append((A,B,da,db,z[8],sA,sB,c_))
        corr.append(Polygon([loc(A[1]+0*A[1])[0],loc(B[1])[0],P3(B,side*(HW+db))[:2],P3(A,side*(HW+da))[:2]]).buffer(.02))
        # ligne blanche de la voie des stands
        if side>0 and z[2]=='w':
            for o1,o2,t_ in ((5.,5.15,LN),(5.15,7.,'nm-asphalt-bleu.png' if mm>cv(4200) and mm<cv(4352) else LN if mm>cv(4352) or mm<cv(20) else None),(7.,7.15,LN)):
                if not t_: continue
                q=[P3(A,HW+o1),P3(B,HW+o1),P3(B,HW+o2),P3(A,HW+o2)]
                for p in q: p[2]+=.012
                quad(t_,c_,*q,(sA/4,0),(sB/4,0),(sB/4,.45),(sA/4,.45))
# barrieres
def vert(tex,c_,a,b,h0,h1,ua,ub,two=True): quad(tex,c_,a+[0,0,h0],b+[0,0,h0],b+[0,0,h1],a+[0,0,h1],(ua,0),(ub,0),(ub,1),(ua,1),two=two,flat=True)
for side in (1,-1):
    prev=None
    for A,B,da,db,t,sA,sB,c_ in bar[side]:
        a,b=P3(A,side*(HW+da)),P3(B,side*(HW+db));f_=[]
        if t=='x': pass
        elif t=='r': vert('nm-barrier-rail.png',c_,a,b,0,1.0,sA/4,sB/4)
        elif t=='f': vert('nm-barrier-grille.png',c_,a,b,0,3.,sA/6,sB/6)
        elif t=='c': vert('nm-wall-beton.png',c_,a,b,0,1.1,sA/4,sB/4);a2,b2=P3(A,side*(HW+da+.15)),P3(B,side*(HW+db+.15));quad('nm-barrier-grille.png',c_,a2+[0,0,1.05],b2+[0,0,1.05],b2+[0,0,3.4],a2+[0,0,3.4],(sA/6,.4),(sB/6,.4),(sB/6,1),(sA/6,1),two=True,flat=True)
        else:
            a2,b2=P3(A,side*(HW+da+.8)),P3(B,side*(HW+db+.8));vert('nm-barrier-pneus.png',c_,a,b,0,1.1,sA/6,sB/6);quad('nm-barrier-pneus.png',c_,a+[0,0,1.1],b+[0,0,1.1],b2+[0,0,1.1],a2+[0,0,1.1],(sA/6,.8),(sB/6,.8),(sB/6,1),(sA/6,1),two=True,flat=True);vert('nm-barrier-grille.png',c_,a2,b2,0,3.,sA/6,sB/6)
        if prev is not None:
            pa,pt_=prev
            if np.hypot(*(pa-a)[:2])>.3 and t!='x': vert('nm-barrier-rail.png',c_,pa,a,0,1.0,0,1)
        prev=(b,t)
# ---------- terrain
lonr=np.arange(3.154,3.1741,.002);latr=np.arange(46.855,46.8731,.002)
dem=np.array([[float(v) for v in l.split(',')] for l in open('dem.txt').read().strip().split('\n')])-Zr
from pyproj import Transformer
TI=Transformer.from_crs(2154,4326,always_xy=True)
rg=RegularGridInterpolator((latr,lonr),dem)
def DEM(P):
    w=unloc(P);lo,la=TI.transform(w[:,0]+712000,w[:,1]+6640000);return rg(np.c_[np.clip(la,latr[0],latr[-1]-1e-9),np.clip(lo,lonr[0],lonr[-1]-1e-9)])
CO=unary_union(corr);import pickle;from shapely import affinity;pickle.dump(affinity.affine_transform(CO,[ca,sa,-sa,ca,R0[0],R0[1]]),open('../../../.travail/corr.pkl','wb'));CP=prepared.prep(CO)
pts=[]
for side in (1,-1):
    for A,B,da,db,*_ in bar[side]:
        a,b=P3(A,side*(HW+da)),P3(B,side*(HW+db));pts+= [a,b,(a+b)/2]
B3=np.array(pts);bt=cKDTree(B3[:,:2])
wx,wy=np.meshgrid(np.arange(-250,1301,35.),np.arange(-520,1291,35.));g=loc(np.c_[wx.ravel(),wy.ravel()])
CB=prepared.prep(CO.buffer(6));keep=np.array([not CB.contains(Point(p)) for p in g]);g=g[keep]
d,ix=bt.query(g,k=6);w=1/(d+1)**2;zb=(B3[ix,2]*w).sum(1)/w.sum(1);t=np.clip((d[:,0]-8)/70,0,1);t=t*t*(3-2*t);gz=zb*(1-t)+DEM(g)*t
wx,wy=np.meshgrid(np.arange(-1300,2351,130.),np.arange(-1600,2351,130.));o_=np.c_[wx.ravel(),wy.ravel()];o_=o_[(o_[:,0]<-270)|(o_[:,0]>1320)|(o_[:,1]<-540)|(o_[:,1]>1310)];go=loc(o_)
TP=[B3,np.c_[g,gz],np.c_[go,DEM(go)]]
# talus des spectateurs, le long de la ligne droite du Golf
def off3(s,off): p,h,_=axe(s);return loc(p+off*np.array([-math.sin(h),math.cos(h)]))[0]
bank=[];bpoly=[]
for a,b in ((cv(915),cv(1345)),(cv(1440),cv(1655))):
    lo_=[];hi=[]
    for s in np.arange(a,b+1,12.):
        z=zone(Z.G,s);d_=HW+side_vals(1,z,s)[1];z0=zedge(s)[0];e=min(1,(s-a)/30,(b-s)/30)
        for o1,hz in ((2,0),(9,2.4),(18,4.4),(28,6.2),(36,6.4),(50,1.5)): 
            p=off3(s,d_+o1);bank.append((p[0],p[1],z0+hz*max(e,0)))
        lo_.append(off3(s,d_+1));hi.append(off3(s,d_+52))
    bpoly.append(Polygon(lo_+hi[::-1]).buffer(4))
BP=unary_union(bpoly);k_=np.array([not BP.contains(Point(p)) for p in TP[1]]);TP[1]=TP[1][k_]
bank=np.array([p for p in bank if not CP.contains(Point(p[:2]))]);TP.append(bank)
TP=np.vstack(TP);_,u_=np.unique(np.round(TP[:,:2],1),axis=0,return_index=True);TP=TP[np.sort(u_)]
tri=Delaunay(TP[:,:2]);cen=TP[tri.simplices][:,:,:2].mean(1);CI=prepared.prep(CO.buffer(-.15))
ground=LinearNDInterpolator(tri,TP[:,2])
nt=0
for t,c0 in zip(tri.simplices,cen):
    if CI.contains(Point(c0)): continue
    V=TP[t]
    e1,e2=V[1]-V[0],V[2]-V[0]
    if e1[0]*e2[1]-e1[1]*e2[0]<0: V=V[::-1]
    herbe(f'T{int(c0[0]//400)}_{int(c0[1]//400)}',V,[(0,1,2)]);nt+=1
print('terrain',nt)
def gz_(x,y): return float(ground(x,y))
# ---------- decor
exec(open('decor.py').read())
# ---------- ecriture
def write(fn):
    f=open(fn,'w');mats=['MATERIAL "" rgb 0.60 0.60 0.60  amb 0.80 0.80 0.80  emis 0.40 0.40 0.40  spec 0.05 0.05 0.05  shi 50  trans 0']
    f.write('AC3Db\n'+'\n'.join(mats)+f'\nOBJECT world\nkids {len(M.o)}\n');nT=0
    for j,((tex,c_,two,flat),m) in enumerate(sorted(M.o.items(),key=lambda x:(x[0][0].endswith('_n.png') or 'grille' in x[0][0],str(x[0])))):
        f.write(f'OBJECT poly\nname "{"TKMN" if m["ex"] else "OBJ"}{j}"\n')
        if m['ex']: f.write(f'texture "{tex}" base\ntexture empty_texture_no_mapping tiled\ntexture "{m["ex"]}" skids\ntexture empty_texture_no_mapping shad\n')
        else: f.write(f'texture "{tex}"\n')
        f.write(f'numvert {len(m["v"])}\n')
        SH=globals()['SHIFT']
        for x,y,z in m['v']: f.write(f'{x+SH[0]:.3f} {z+SH[2]:.3f} {-(y+SH[1]):.3f} 0 1 0\n')
        f.write(f'numsurf {len(m["t"])}\n');fl=(0 if flat else 0x10)|(0x20 if two else 0)
        for t in m['t']:
            f.write(f'SURF 0x{fl:02x}\nmat 0\nrefs 3\n'+''.join(f'{i} '+' '.join(f'{v:.4f}' for v in u)+'\n' for i,u in t));nT+=1
        f.write('kids 0\n')
    f.close();print('triangles',nT,'objets',len(M.o))
SHIFT=[float(v) for v in open('shift.txt').read().split()] if os.path.exists('shift.txt') else [0,0,0]
np.save('../../../.travail/bords.npy',np.array([np.r_[P3(a,-HW),P3(a,HW)] for a in stn]))
write(f'{OUT}/{NAME}.acc');feux()
open('../../../.travail/cap.txt','w').write(repr(float(h0w)))
# plan du circuit
from PIL import Image,ImageDraw
c2=np.array([axe(s)[0] for s in np.arange(0,LT,2)]);mn,mx=c2.min(0),c2.max(0);sc=430/(mx-mn).max();pp2=(c2-mn)*sc;pp2+= (512-(mx-mn)*sc)/2;pp2[:,1]=512-pp2[:,1]
im=Image.new('RGBA',(1024,1024),(0,0,0,0));d=ImageDraw.Draw(im);q2=[tuple(p*2) for p in pp2];d.line(q2+q2[:2],fill=(20,20,20,255),width=30,joint='curve');d.line(q2+q2[:2],fill=(255,255,255,255),width=18,joint='curve')
i=int(S0/2);d.line([tuple(pp2[i]*2+[-9,-14]),tuple(pp2[i]*2+[9,14])],fill=(220,40,40,255),width=9);im.resize((512,512),Image.LANCZOS).save(f'{OUT}/outline.png')
print('quatrieme bande (m)',{k:round(v) for k,v in VU.items()})
