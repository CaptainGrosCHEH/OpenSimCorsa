"""Finitions de l'ancienne carrosserie : ouvertures, phares, feux, aileron, pots, peinture en 4096, modeles .acc"""
import os
from corps import *
from mathutils.bvhtree import BVHTree
from PIL import Image,ImageDraw,ImageFont,ImageFilter
import cv2,pieces as PC
OUT='sortie/'; ID='sc-boxer-rs'; N=4096; PX_=lambda x:(.1757*x/1.032+.4875)*N; TOP=lambda z:(1-.3204+.2*z)*N
R=M.rounded; NAS=R([(x*1.032,z) for x,z in((1.24,.10),(1.70,.13),(1.66,.37),(1.55,.43),(1.30,.40),(1.22,.30))],.022); OUI=[R([(1.032*(1.02+k*.075),.70),(1.032*(1.06+k*.075),.69),(1.032*(1.06+k*.075),.81),(1.032*(1.02+k*.075),.82)],.008) for k in range(5)]
G=pickle.load(open('caisse.pkl','rb')); D={}
def put(k,m,sym=False):
    D.setdefault(k,[]).append(m)
    if sym: D[k].append(M.mirror(*m))
V,T,U,_=G['caisse']; BV=BVHTree.FromPolygons([tuple(v) for v in V],[tuple(map(int,t)) for t in T]); 
def reuv(V2,T2):
    """repere, pour chaque petit triangle, celui dont il vient, et lui prend sa place dans l'image"""
    c=V2[T2].mean(1); o=np.zeros((len(T2),3,2))
    for i,q in enumerate(c):
        f=BV.find_nearest(Vector(q))[2]; a,b,d=V[T[f]]; e1,e2=b-a,d-a; g=np.array([[e1@e1,e1@e2],[e1@e2,e2@e2]]); h=V2[T2[i]]-a; w=np.linalg.solve(g+np.eye(2)*1e-12,np.stack([h@e1,h@e2])).T; o[i]=U[f][0]+w[:,:1]*(U[f][1]-U[f][0])+w[:,1:]*(U[f][2]-U[f][0])
    return o
def sol(x,z): h=BV.ray_cast(Vector((x,1.02 if x>.9 else 1.6,z)),Vector((0,-1,0))); return np.array(h[0]),np.array(h[1])
V2,T2=V.copy(),T.copy()
def ouvre(poly,s,prof,paroi,fond):
    global V2,T2
    g=lambda p:np.maximum(M.psdf(poly,np.stack([p[...,0],p[...,2]*s],-1)),.52-p[...,1]); a,(V2,T2)=M.clip(V2,T2,g,None); nn=M.normals(*a); up=np.sign(nn[:,1].sum()) or 1
    put(paroi,M.wall(*a,[lambda P,N,k=k:P-np.array([0,1.,0])*prof*k/2 for k in(1,2)])); put(fond,(a[0]-np.array([0,prof,0]),a[1]))
if __name__=='__main__':
    reset()
    for s in(1,-1):
        ouvre(NAS,s,.050,'carbone','grille_fond')
        for o in OUI: ouvre(o,s,.030,'noir_piece','noir_piece')
        for k in range(4):                       # lames du capot
            x=1.032*(1.325+k*.095); g=[]
            for z in np.linspace(.128,.392,9):
                q,_=sol(x,s*z); g.append([(q[0]+.022,q[1]-.006,s*z),(q[0]-.020,q[1]-.026,s*z),(q[0]-.021,q[1]-.031,s*z),(q[0]+.021,q[1]-.011,s*z)])
            put('carbone',O.dehors(O.grille(g,ferme_v=True,bouts=True)))
    # ---- phares : cuvette noire, deux projecteurs, anneau et bandeau de diodes
    Vp,Tp=G['phare'][0],G['phare'][1]; 
    for s in(1,-1):
        m=Vp[Tp].mean(1)[:,2]*s>0; a=M.compact(Vp,Tp[m]); nn=M.normals(*a); c=a[0].mean(0); sg=1 if (nn@np.array([.6,.6,s*.3])).mean()>0 else -1; nn=nn*sg
        put('noir_piece',(a[0]-nn*.048,a[1] if sg>0 else a[1][:,::-1])); w=M.wall(a[0],a[1],[lambda P,N:P-N*sg*.024,lambda P,N:P-N*sg*.048]); put('noir_piece',O.double(w))
        d=np.array([.86,.34,s*.38]); d/=np.linalg.norm(d)
        def pres(x,z): i=np.argmin((a[0][:,0]-x)**2+(a[0][:,2]*s-z)**2); return a[0][i],nn[i]
        for x,z,r in((1.795,.632,.060),(1.955,.545,.040)):
            p,n1=pres(x,z); o=p-n1*.050+d*.002
            put('chrome',O.vers(O.tour([(r+.007,-.01),(r+.007,.018),(r+.003,.024),(r-.003,.018)],o,d,48),o+d)); put('lentille',O.vers(O.tour([(r-.003,.016),(r*.82,.028),(r*.55,.037),(r*.25,.042),(0,.043)],o,d,48),o+d)); put('led',O.vers(O.tour([(r+.0125,.010),(r+.0125,.017),(r+.0090,.020),(r+.0070,.017)],o,d,48),o+d))
        # feu de jour : suit le bord bas du phare
        l=max(M.loops(a[1]),key=len); b=a[0][l]; nb=nn[l]; q=b+(c-b)/np.linalg.norm(c-b,axis=1)[:,None]*.020-nb*.022; bas=q[:,1]<np.interp(q[:,0],[1.68,2.10],[.585,.515]); k0=next(i for i in range(len(q)) if bas[i] and not bas[i-1]); seq=[]
        for i in range(len(q)):
            j=(k0+i)%len(q)
            if not bas[j]: break
            seq.append(q[j])
        put('led',O.tube(O.lisse(seq[::3],3),.0052,8))
    # ---- feux arriere : fond a diodes derriere le verre
    Vf,Tf=G['feu'][0],G['feu'][1]; cf=np.array([-1.5,.55,0]); nf=M.normals(Vf,Tf); feu=[]
    out=((Vf-cf)*nf).sum(1).mean()>0; nf=nf if out else -nf; feu=(Vf-nf*.010,Tf if out else Tf[:,::-1]); put('noir_piece',O.double(M.wall(Vf,Tf,[lambda P,N:P-N*(1 if out else -1)*.010])))
    # ---- aileron, a la place exacte de l'ancien
    X,Y,W=-1.93,1.165,1.82; put('carbone',PC.envergure(PC.aile(.30,.11,.055,18),(X,Y),math.radians(-6),W,.035,41)); put('laque',PC.envergure(PC.aile(.13,.10,.05,16),(X-.285,Y+.062),math.radians(-24),W,.035,41))
    put('carbone',O.prisme(R([(X+.05,Y-.10),(X+.06,Y+.03),(X-.02,Y+.065),(X-.30,Y+.125),(X-.425,Y+.135),(X-.43,Y-.10),(X-.36,Y-.165),(X-.10,Y-.165)],[.03,.04,.05,.05,.015,.04,.05,.05],5),(0,0,W/2),(1,0,0),(0,1,0),.012,.004,3),True)
    a=O.lisse([(-1.60,.845),(-1.635,.96),(-1.70,1.07),(-1.78,1.18),(-1.87,1.255),(-1.97,1.275),(-2.06,1.24),(-2.10,1.175)],6); b=O.lisse([(-2.045,1.155),(-2.02,1.195),(-1.965,1.218),(-1.90,1.20),(-1.84,1.135),(-1.79,1.04),(-1.76,.95),(-1.79,.82)],6); put('carbone',O.prisme([tuple(q) for q in np.vstack([a,b])],(0,0,.37),(1,0,0),(0,1,0),.016,.005),True)
    # ---- pots ronds, a leur place
    for s in(1,-1):
        o=(-2.29,.135,s*.485); put('inox',O.vers(O.tour([(.0555,.55),(.0555,.012),(.0545,.003),(.052,.0),(.0495,.003)],o,(1,0,0),56),(-2,3,s*.485))); put('inox',O.vers(O.tour([(.0495,.003),(.049,.02),(.049,.10)],o,(1,0,0),56),(-3.5,.135,s*.485))); put('noir_piece',O.vers(O.tour([(.049,.10),(0,.10)],o,(1,0,0),32),(-4,.135,s*.485)))
        # ---- ailettes du bouclier, en carbone galbe
        for x0,y0,l in((2.02,.215,.26),(1.99,.315,.22)):
            g=[]
            for t in np.linspace(0,1,10):
                x=x0-l*t; y=y0+.085*t; z0=.80+.125*t; w=.012+(.13-.012)*min(1,t*1.7+.05)-.065*max(0,t-.72)/.28; g.append([(x,y,s*z0),(x-.012,y+.004*t,s*(z0+w)),(x-.012,y+.004*t+.007,s*(z0+w)),(x,y+.010,s*z0)])
            put('carbone',O.dehors(O.grille(g,ferme_v=True,bouts=True)))
    # ---- essuie-glace, crochet
    Gv=BVHTree.FromPolygons([tuple(v) for v in G['verre'][0]],[tuple(map(int,t)) for t in G['verre'][1]]); w=[]
    for x,z in zip(np.linspace(.79,.70,12),np.linspace(-.05,.50,12)):
        h=Gv.ray_cast(Vector((x,1.6,z)),Vector((0,-1,0)))
        if h[0] is not None and h[0][1]>.78: w.append(np.array(h[0])+[.010,.012,0])
    if len(w)>5: put('noir_piece',O.tube(w,.0055,8)); put('noir_piece',O.tube([(.93,.795,.18),(.86,.825,.20),w[len(w)//2]+[.006,.008,0]],[.009,.007,.006],8))
    D2={k:M.join(*m) for k,m in D.items()}; print({k:len(m[1]) for k,m in D2.items()},len(T2))
    g=mat('g',(.5,.5,.5),.5); U2=reuv(V2,T2)
    def obj(n,v,t,u,ang=.6):
        o=K.poser(n,(v,t),g,ang); uv=o.data.uv_layers.new(name='uv'); k=0
        uv.data.foreach_set('uv',np.asarray(u).ravel()); return o
    cai=obj('CAISSE',V2,T2,U2); loin=obj('LOIN',G['caisse_loin'][0],G['caisse_loin'][1],G['caisse_loin'][2],.6); loin.hide_render=True
    ob={k:obj(k,*G[k][:3]) for k in('verre','caoutchouc','phare','feu','maille','bouchon')}
    for k in('verre','phare','feu','maille'): ob[k].hide_render=k!='verre'
    s=bpy.context.scene; w=bpy.data.worlds.new('w'); s.world=w; w.light_settings.distance=.5
    bpy.ops.mesh.primitive_plane_add(size=9,location=(0,0,-.09))
    for r,cx,cy in((.345,1.249,.270),(.362,-1.208,.287)):
        for z in(-1,1): bpy.ops.mesh.primitive_cylinder_add(vertices=48,radius=r,depth=.28,location=(cx,z*.79,cy),rotation=(math.pi/2,0,0))
    COL=dict(carbone=(.028,.029,.032),noir_piece=(.013,.013,.015),grille_fond=(.012,.012,.014),inox=(.34,.32,.30),chrome=(.46,.47,.50),lentille=(.32,.38,.48),led=(1.,1.,1.))
    lq=K.poser('laque',D2.pop('laque'),g,.6); lq.data.uv_layers.new(name='uv')
    for d in lq.data.uv_layers.active.data: d.uv=(.44,.31)
    dt=[K.poser(k,m,mat('c_'+k,COL[k]),.6) for k,m in D2.items()]; dt=K.reunir(dt,'DETAILS'); K.deplier(dt,.0015)
    a=K.cuire(cai,2048,'AO',64,10); np.save('ao.npy',np.where(a[...,3]>0,a[...,0],np.nan))
    a=K.cuire(dt,2048,'AO',48,5); al=K.cuire(dt,2048,'DIFFUSE',1,5,{'COLOR'})[...,:3]; yy,xx=np.mgrid[0:2048,0:2048]; tw=np.where((xx//5+yy//5)%4<2,1.35,.72); car=np.abs(al-np.array(COL['carbone'])).sum(-1)<.006
    al=np.where(car[...,None],al*tw[...,None],al); led=al.min(-1)>.9; k=np.where(led,1.15,.22+.80*np.clip(a[...,0],0,1)); Image.fromarray((K.srgb(al*k[...,None])*255).astype('uint8')).save(OUT+'details.png',optimize=True)
    np.savez('feu.npz',V=feu[0],T=feu[1]); bpy.ops.wm.save_as_mainfile(filepath=os.path.abspath('corps.blend'))
