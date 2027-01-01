"""Habitacle de la Boxer RS : formes, matieres, lumiere calculee par Cycles et peinte dans la texture."""
from vue import *
import sys,pickle,os,forme as S,coupe as C,maille as M,outils3d as O,cuisson as K
sys.path.insert(0,os.environ['DEPOT']+'/contenu/outils')
import cockpit as A
from PIL import Image,ImageDraw,ImageFont,ImageFilter
OUT=sys.argv[1]; DZ=-.2924; F1=A.FONT; F2=A.FONT2
CX=lambda y:.4400+(y-.640)*.13           # plan du combine, un peu incline
DEMI,Y0,Y1=.212,.644,.806                 # combine
CA=(-1,CX(1)-CX(0)*1,0)
def pave(P): return O.grille(np.asarray(P))
def patch(p): return pave(p.P)
def bande(prof,zs,xb,mat_n,put,n=4,pli=.52):
    """tend un profil (x, y) d'une porte a l'autre ; l'avant suit le pied du pare-brise"""
    c=O.lisse(prof,n) if n>1 else np.array(prof,float); G=[]
    for z,b in zip(zs,xb): G.append(np.c_[np.where(c[:,0]>pli,pli+(c[:,0]-pli)*(b-pli)/(.86-pli),c[:,0]),c[:,1],np.full(len(c),z)])
    put(mat_n,O.vers(O.grille(G),(-.6,1.1,0)))
def couture(path,put,pas=.0075,l=.0048,r=.0008,mat_n='fil'):
    p=np.asarray(path,float); s=np.r_[0,np.cumsum(np.linalg.norm(np.diff(p,axis=0),axis=1))]; V=[]
    f=lambda q:np.array([np.interp(q,s,p[:,k]) for k in range(3)])
    for q in np.arange(pas,s[-1]-pas,pas): V.append(O.tube([f(q-l/2),f(q+l/2)],[r,r],3,True))
    if V: put(mat_n,M.join(*V))
def pare_brise(z):
    return float(np.interp(abs(z),[0,.23,.39,.5,.64,.72,.77],[.900,.870,.830,.800,.712,.632,.58]))
ZE=.100                                    # milieu de l'ecran central
def formes():
    G={}
    def put(k,m): G.setdefault(k,[]).append(m)
    zs=np.linspace(-.752,.752,61); xb=np.array([pare_brise(z)-.004 for z in zs])
    # ---- planche de bord en couches
    bande([(.86,.794),(.78,.803),(.68,.809),(.60,.811),(.555,.808),(.531,.801),(.519,.789),(.516,.777)],zs,xb,'alcantara',put)
    bande([(.516,.777),(.522,.773),(.527,.770)],zs,xb,'plastique',put,1)
    bande([(.527,.770),(.524,.745),(.516,.712),(.508,.690)],zs,xb,'carbone',put,3)
    bande([(.508,.690),(.503,.689),(.497,.688)],zs,xb,'metal',put,1)
    bande([(.497,.688),(.482,.683),(.471,.671),(.467,.655),(.468,.635),(.474,.612),(.486,.594)],zs,xb,'cuir',put)
    bande([(.486,.594),(.491,.590),(.502,.590)],zs,xb,'noir_mat',put,1)
    bande([(.502,.590),(.53,.545),(.58,.49),(.66,.43),(.76,.375),(.84,.35)],zs,xb,'plastique',put)
    L=lambda x,y,a,b,n=60:np.c_[np.full(n,x),np.full(n,y),np.linspace(a,b,n)]
    couture(L(.5225,.7985,-.74,-.53),put); couture(L(.5225,.7985,-.055,.74),put); couture(L(.4655,.664,-.74,.74),put)
    # ---- buses d'air : cadre, volets, molette
    def buse(z,y,w,h,x,r=0):
        put('noir_mat',O.vers(O.grille([[(x+.012,y+a*h/2,z+b*w/2) for b in(-1,1)] for a in(-1,1)]),(-1,y,z)))
        e=[(w/2,h/2),(-w/2,h/2),(-w/2,-h/2),(w/2,-h/2)]; ex=M.rounded(e,.010); ii=M.rounded([(q*.945 if abs(q)>1 else q-math.copysign(.0045,q),s-math.copysign(.0045,s)) for q,s in e],.007)
        put('metal_noir',O.vers(O.grille([[(x+.012,y+b,z+a) for a,b in ex],[(x-.004,y+b,z+a) for a,b in ex],[(x-.0055,y+(b+d)/2,z+(a+c)/2) for (a,b),(c,d) in zip(ex,ii)],[(x-.004,y+d,z+c) for c,d in ii],[(x+.012,y+d,z+c) for c,d in ii]],ferme_v=True),(-1,y,z)))
        n=3 if h<.05 else 4
        for k in range(n): put('plastique',O.boite((x+.001,y-h/2+h*(k+.5)/n,z),(.012,.0026,w-.010),.001,1,(0,0,-16)))
        for k in range(5): put('noir_mat',O.boite((x+.008,y,z-w/2+w*(k+.5)/5),(.007,h-.010,.0016),.0005,1))
        put('metal',O.boite((x-.005,y,z),(.010,h*.42,.010),.0025,2))
    for s in(-1,1): buse(s*.655,.729,.118,.052,.512); buse(ZE+s*.066,.640,.112,.034,.4655)
    # ---- ecran central, pose devant la planche
    ec=np.array([.4785,.752,ZE]); an=math.radians(9); u=np.array([0,0,1.]); v=np.array([math.sin(an),math.cos(an),0]); n=np.array([-math.cos(an),math.sin(an),0])
    put('metal_noir',O.prisme(M.rounded([(-.142,-.061),(.142,-.061),(.142,.061),(-.142,.061)],.012),ec,u,v,.013,.0035,3)); put('noir_mat',O.boite(ec-n*.03+[0,-.02,0],(.05,.06,.12),.01))
    # ---- combine : casquette et fond
    th=np.linspace(-.02,math.pi+.02,45); e=.50; arc=lambda a,b,y:np.c_[y+b*np.abs(np.sin(th))**e*np.sign(np.sin(th)),DZ+a*np.abs(np.cos(th))**e*np.sign(np.cos(th))]
    ou,mi,ii=arc(.232,.190,.640),arc(.226,.184,.640),arc(.217,.174,.640); r=lambda q,x:np.c_[np.full(len(q),x),q]
    put('alcantara',O.vers(O.grille([r(ou,.62),r(ou,.52),r(ou,.45),r(ou,.408),r(ou-[.0012,0],.401),r(mi,.3975)]),(.3,1.6,DZ)))
    put('cuir',O.vers(O.grille([r(mi,.3975),r((mi+ii)/2,.3965),r(ii,.3995)]),(-1,.75,DZ))); put('noir_mat',O.vers(O.grille([r(ii,.3995),r(ii,.42),r(ii,.47)]),(.42,.72,DZ)))
    couture(r(ou+[.0009,0],.412)[2:-2],put)
    put('noir_mat',O.vers(O.grille([[(.3965,.640,DZ+z) for z in np.linspace(-.226,.226,9)],[(.402,.6445,DZ+z) for z in np.linspace(-.222,.222,9)],[(.445,.6445,DZ+z) for z in np.linspace(-.222,.222,9)]]),(.38,1,DZ)))
    put('cuir',O.vers(O.grille([[(.3965,.640,DZ+z) for z in np.linspace(-.232,.232,9)],[(.40,.610,DZ+z) for z in np.linspace(-.21,.21,9)],[(.46,.598,DZ+z) for z in np.linspace(-.20,.20,9)]]),(-.3,.4,DZ)))
    na=np.array([-1,.13,0]); 
    yc=.7275; c0=np.array([CX(yc)-.0005,yc,DZ])
    put('metal',O.vers(O.tour([(.0705,-.004),(.0705,.004),(.0690,.0062),(.0668,.0062),(.0655,.002)],c0,na,72),c0+na*3+[0,.0,0]))
    for s in(-1,1):
        co=np.array([CX(yc)-.0005,yc,DZ+s*.1405]); U,Vv=np.array([0,0,1.]),np.array([.13,1,0])/math.hypot(.13,1); ex=M.rounded([(-.0655,-.0465),(.0655,-.0465),(.0655,.0465),(-.0655,.0465)],.012); ix=M.rounded([(-.0625,-.0435),(.0625,-.0435),(.0625,.0435),(-.0625,.0435)],.010); q=lambda P,h:[co+U*a+Vv*b+na*h for a,b in P]
        put('metal_noir',O.vers(O.grille([q(ex,0),q(ex,.0045),q(ix,.0045),q(ix,.0005)],ferme_v=True),co+na))
    # dix diodes de passage de rapport, au bord haut
    for k in range(10): put('diode',O.vers(O.tour([(.0052,-.002),(.0050,.0015),(.0034,.0032),(0,.0038)],(CX(.8045)-.0025,.8045,DZ+(k-4.5)*.0135),na,16),(-1,.9,DZ)))
    # ---- colonne et commodos
    put('plastique',O.tube(O.lisse([(.62,.575,DZ),(.53,.605,DZ),(.45,.638,DZ),(.40,.655,DZ)],5),[.052]*8+[.050]*4+[.047,.046,.044,.042],24)); put('metal',O.tube([(.41,.653,DZ),(.36,.667,DZ)],.018,20))
    for s in(-1,1): put('noir_mat',O.tube(O.lisse([(.425,.640,DZ+s*.03),(.420,.640,DZ+s*.09),(.408,.638,DZ+s*.150)],4),[.006]*5+[.0065,.0085,.0095,.009],12))
    # ---- trois jauges posees sur la planche : huile, eau, essence
    nm=np.array([-.93,.37,0])
    for z in(-1,0,1):
        cm=np.array([.600,.829,ZE+z*.082]); put('metal_noir',O.dehors(O.tour([(0,-.045),(.030,-.045),(.0365,-.020),(.0370,.002),(.0360,.0065),(.0340,.0082),(.0315,.0070),(.0305,.003),(0,.003)],cm,nm,48)))
        put('metal',O.vers(O.tour([(.0318,.0074),(.0308,.0074),(.0303,.0040)],cm,nm,48),cm+nm))
    # ---- console centrale
    prof=O.lisse([(.478,.592),(.445,.553),(.385,.497),(.30,.452),(.16,.430),(-.05,.420),(-.30,.424),(-.52,.44)],5); hw=.118; cs=[(-1,-.030),(-1,-.012),(-.975,-.004),(-.93,0),(-.5,.0015),(0,.002),(.5,.0015),(.93,0),(.975,-.004),(1,-.012),(1,-.030)]
    t=np.gradient(prof,axis=0); t/=np.linalg.norm(t,axis=1)[:,None]; nn=np.c_[t[:,1],-t[:,0]]
    put('carbone',O.vers(O.grille([[(p[0]+q[0]*h,p[1]+q[1]*h,z*hw) for z,h in cs] for p,q in zip(prof,nn)]),(-.2,2,0)))
    for s in(-1,1): put('cuir',O.vers(O.grille([[(p[0],y,s*(hw+.030*(1-(y-.162)/(p[1]-.19)))) for y in np.linspace(p[1]-.028,.162,5)] for p in prof]),(0,.4,s*.6)))
    on=lambda x:float(np.interp(-x,-prof[:,0],prof[:,1])); pt=lambda x,z,h=0:np.array([x,on(x),z])+h*np.array([np.interp(-x,-prof[:,0],nn[:,0]),np.interp(-x,-prof[:,0],nn[:,1]),0])
    def plan(x): a=np.array([np.interp(-x,-prof[:,0],nn[:,0]),np.interp(-x,-prof[:,0],nn[:,1]),0]); a/=np.linalg.norm(a); return a,np.array([a[1],-a[0],0])*1.0
    a,b=plan(.392); o=pt(.392,0,.006); put('metal_noir',O.prisme(M.rounded([(-.102,-.045),(.102,-.045),(.102,.045),(-.102,.045)],.008),o,(0,0,1),b,.012,.003,2))
    for k in range(7):                       # interrupteurs a bascule sous arceaux
        z=(k-3)*.0265; q=o+[0,0,z]+a*.006-b*.012; put('metal',O.tour([(.0062,0),(.0062,.003),(.004,.004)],q,a,14)); put('metal',O.tube([q,q+a*.012+b*.004,q+a*.024+b*.009],[.0022,.0026,.0036],10))
        if k in(0,1,6): put('rouge',O.prisme(M.rounded([(-.010,0),(.010,0),(.010,.030),(-.010,.030)],.004),q-b*.004+a*.026,(0,0,1),a*.45+b*.9,.0022,.0008,1))
        if k<6: put('metal_noir',O.tube(O.lisse([q+[0,0,.01325]-b*.014,q+[0,0,.01325]+a*.026-b*.006,q+[0,0,.01325]+a*.026+b*.010,q+[0,0,.01325]+b*.020],4),.0016,8))
    a,b=plan(.300)
    for z,k in((-.068,'rouge'),(0,'metal'),(.068,'jaune')):
        q=pt(.300,z,.001); put('metal_noir',O.vers(O.tour([(.0235,0),(.0235,.003),(.021,.005),(.0185,.006),(.0175,.021),(.0155,.0235),(0,.0235)],q,a,36),q+a)); put(k,O.vers(O.tour([(.0245,0),(.0245,.0045),(.0225,.0050)],q,a,36),q+a)); put('blanc',O.boite(q+a*.0238+b*.010,(.009,.0012,.0016),.0003,1,(0,0,30)))
    a,b=plan(.17); q=pt(.17,0,0); put('metal_noir',O.prisme(M.rounded([(-.045,-.062),(.045,-.062),(.045,.062),(-.045,.062)],.014),q+a*.004,(0,0,1),b,.008,.003)); put('alcantara',O.tube(O.lisse([q,q+[-.004,.03,0],q+[-.010,.060,0]],4),[.027,.024,.020,.017,.0145,.013,.0125,.012,.012],20)); 
    pm=q+[-.013,.060,0]; put('metal',O.dehors(O.tour([(0,0),(.0125,0),(.014,.004),(.0135,.010),(.018,.020),(.021,.032),(.0215,.044),(.018,.055),(.010,.061),(0,.062)],pm,(-.16,1,0),32)))
    put('cuir',O.boite((-.20,on(-.20)+.018,0),(.26,.055,.175),.022,4)); couture(np.array([(-.20+.118*x,on(-.2)+.0462,z) for x,z in((-1,-.066),(1,-.066),(1,.066),(-1,.066),(-1,-.066))]),put)
    for z in(-.045,.045): put('noir_mat',O.vers(O.tour([(.037,.001),(.034,.002),(.033,-.05),(0,-.05)],pt(.045,z,.001),plan(.045)[0],28),(.0,1,z)))
    # ---- portes
    old=A.build(); X=np.linspace(-.60,.70,40)
    for s in(-1,1):
        pr=[(.655,.163),(.690,.26),(.716,.36),(.706,.45)]; bas=O.lisse(pr,4)
        f=lambda P,x:np.c_[np.full(len(P),x),P[:,1],s*(P[:,0]-.02*max(0,(x-.45)/.25)**2)]
        put('plastique',O.vers(O.grille([f(bas,x) for x in X]),(0,.5,0)))
        mid=O.lisse([(.706,.45),(.700,.50),(.704,.555),(.722,.590)],4); put('cuir',O.vers(O.grille([f(mid,x) for x in X]),(0,.6,0)))
        ca=O.lisse([(.722,.590),(.7265,.592),(.734,.635),(.740,.685),(.737,.688)],3); put('carbone',O.vers(O.grille([f(ca,x) for x in X]),(0,.65,0)))
        ha=O.lisse([(.737,.688),(.730,.692),(.733,.730),(.742,.775),(.752,.792),(.775,.800)],4); put('alcantara',O.vers(O.grille([f(ha,x) for x in X]),(0,.85,0)))
        put('metal',O.tube(np.array([(x,.689,s*(.7345-.02*max(0,(x-.45)/.25)**2)) for x in X]),.0016,6)); couture(np.array([(x,.7015,s*(.7285-.02*max(0,(x-.45)/.25)**2)) for x in X]),put)
        put('cuir',O.boite((.03,.508,s*.686),(.50,.050,.066),.022,5)); couture(np.array([(x,.5335,s*.668) for x in np.linspace(-.19,.25,30)]),put)
        # tirant en sangle et poignee
        g=[]
        for q in O.lisse([(.32,.575,.712),(.30,.600,.676),(.20,.612,.664),(.10,.600,.676),(.08,.575,.712)],6): g.append([(q[0],q[1]-.013,s*q[2]),(q[0],q[1]+.013,s*q[2]),(q[0],q[1]+.013,s*(q[2]+.004)),(q[0],q[1]-.013,s*(q[2]+.004))])
        put('rouge',O.dehors(O.grille(g,ferme_v=True)))
        put('metal',O.boite((.40,.638,s*.726),(.105,.026,.012),.005,3,(0,0,6))); put('noir_mat',O.boite((.40,.638,s*.733),(.130,.046,.012),.006,3,(0,0,6)))
        cH=np.array([.42,.330,s*.703]); ah=np.array([0,.12,-s]); put('grille',O.vers(O.tour([(.080,.0),(.05,.005),(0,.007)],cH,ah,40),(.42,.4,0))); put('metal_noir',O.vers(O.tour([(.090,-.012),(.090,.004),(.086,.008),(.080,.004),(.080,-.004)],cH,ah,48),(.42,.4,0)))
        put('noir_mat',O.vers(O.grille([[(.66,y,s*z) for y,z in((.163,.66),(.40,.715),(.62,.74),(.765,.755))],[(.90,y,s*z) for y,z in((.163,.60),(.40,.66),(.62,.70),(.765,.72))]]),(.7,.5,0)))
    # ---- plancher : tapis nervure, repose-pieds
    for s in(-1,1):
        xs=np.linspace(-.58,.60,190); put('moquette',O.vers(O.grille([[(x,.163+.0025*math.sin(2*math.pi*k/4),s*z) for z in np.linspace(.13,.71,4)] for k,x in enumerate(xs)]),(0,2,s*.4)))
        t=np.linspace(0,1,110); put('alu',O.vers(O.grille([[(.60+.24*q-.006*max(0,math.sin(2*math.pi*k/11)),.163+.27*q+.006*max(0,math.sin(2*math.pi*k/11)),s*z) for z in np.linspace(.13,.71,4)] for k,q in enumerate(t)]),(0,1,s*.4)))
        put('noir_mat',O.vers(O.grille([[(x,y,s*.128) for y in(.15,.36,.60)] for x in(.36,.60,.90)]),(.6,.4,s*.6)))
    # ---- pedales
    for z,w,h,y in((DZ+.085,.058,.165,.315),(DZ-.035,.092,.090,.338)):
        put('alu',O.boite((.628,y,z),(.012,h,w),.005,3,(0,0,-30))); put('metal_noir',O.tube([(.640,y+.01,z),(.72,.47,z)],.009,12))
        for k in range(5 if h>.1 else 3):
            for q in(-1,1): put('noir_mat',O.boite((.620-.0+(k-(2 if h>.1 else 1))*.0135,y+(k-(2 if h>.1 else 1))*.0245,z+q*w*.24),(.006,.010,w*.32),.002,1,(0,0,-30)))
    put('alu',O.boite((.655,.30,DZ-.165),(.014,.19,.08),.005,3,(0,0,-38)))
    # ---- repris du premier habitacle : cloison, arceau, sieges, harnais, pare-soleil, extincteur
    for i in[72,75,76,*range(98,128),131,132,133,134,135]:
        p=old[i]; m=patch(p); put({'cuir':'cuir','tissu':'tissu'}.get(p.mat,p.mat),m)
    for zc in(DZ,-DZ):          # boucles et coutures des sieges
        put('metal',O.boite((-.10,.330,zc),(.055,.018,.05),.006,3,(0,0,10))); 
        for q in(-1,1): put('rouge',O.vers(O.grille([[(-.10-.02*t,.337+.01*t,zc+q*(.02+.20*t)+0),(-.145-.02*t,.337+.012*t,zc+q*(.02+.20*t))] for t in np.linspace(0,1,8)]),(0,2,zc)))
    # ---- retroviseur interieur, sans cadre
    c=np.array([.235,1.050,0]); g=[]; u=np.linspace(0,2*math.pi,41)[:-1]; e=lambda q,p:math.copysign(abs(q)**p,q)
    for h,k in((0,.0),(0,.97),(.003,1.0),(.012,1.0),(.022,.93),(.030,.70),(.033,.0)): g.append([c+[h,k*.036*e(math.sin(q),.55),k*.128*e(math.cos(q),.55)] for q in u])
    put('noir_mat',O.dehors(O.grille(g,ferme_v=True))); g=[[c+[-.0006,k*.034*e(math.sin(q),.55),k*.125*e(math.cos(q),.55)] for q in u] for k in(0,1)]; put('glace',O.vers(O.grille(g,ferme_v=True),(-1,1,0)))
    put('noir_mat',O.tube([c+[.028,.0,0],c+[.05,.045,0],c+[.045,.105,0]],[.009,.008,.012],12))
    # ---- garnissage du toit et des montants : la coque, vers l'interieur
    import lissage as LI,corps as CO
    for n,t,v,f,u in CO.P:
        if n.startswith('INT'): a=LI.raffiner(*LI.souder(v,np.array(f),np.array(u).reshape(-1,3,2)),n=2,lisse=0); put('toit',(a[0],a[1]))
    return {k:M.join(*m) for k,m in G.items()}
FACT=dict(moquette=.45,alu=.6,tissu=.6,arceau=.5,toit=.6,rouge_laque=.4,plastique=.75,fil=.6,noir_mat=.6,grille=.7)
COUL=dict(alcantara=(.045,.045,.049),cuir=(.032,.032,.035),plastique=(.024,.024,.026),noir_mat=(.010,.010,.011),carbone=None,metal=(.34,.34,.36),metal_noir=(.030,.031,.034),alu=(.22,.225,.235),moquette=(.020,.020,.022),tissu=(.055,.056,.060),rouge=(.42,.012,.010),rouge_laque=(.42,.010,.008),fil=(.34,.52,.05),
    arceau=(.055,.057,.063),toit=(.050,.050,.054),grille=(.02,.02,.022),glace=(.30,.36,.42),diode=(.05,.05,.055),jaune=(.60,.42,.02),blanc=(.7,.7,.7))
def tuile(nom,a,g=1.0):
    p='/tmp/tuile-%s.png'%nom; Image.fromarray(np.clip(a,0,255).astype('uint8')).convert('RGB').save(p); return bpy.data.images.load(p)
def matiere(k):
    m=mat('h_'+k,(.5,)*3,.7); nt=m.node_tree; b=nt.nodes['Principled BSDF']; c=COUL[k]; N=512; y,x=np.mgrid[0:N,0:N]; f=None
    if k=='carbone': q=(x//32+y//32)%4<2; e=np.where(q,(y%32)/32,(x%32)/32); f=(np.where(q,78,44)*(.72+.45*np.sin(e*math.pi)),.032)
    elif k in('alcantara','toit'): f=(np.clip(128*(1+.11*A.noise(N,1.3)+.045*A.noise(N,9)),0,255),.16)
    elif k=='cuir': f=(np.clip(128*(1+.14*A.noise(N,2.6)+.05*A.noise(N,20)),0,255),.07)
    elif k in('plastique','noir_mat','moquette'): f=(np.clip(128*(1+.13*A.noise(N,1.6)),0,255),.09)
    elif k=='tissu': q=((x//8)%2)^((y//8)%2); f=(100+56*q+14*A.noise(N,1.5),.05)
    elif k in('rouge',): f=(np.clip(128*(1+.22*np.sin(x/N*2*math.pi*40))+8*A.noise(N,1.2),0,255),.10)
    elif k=='alu': f=(np.clip(128*(1+.10*A.noise(N,1.0))-0,0,255),.2)
    elif k=='grille': q=np.hypot(x%64-32,(y+(x//64%2)*32)%64-32); f=(np.where(q<19,10,190),.05)
    if f:
        im=tuile(k,np.dstack([f[0]]*3)); t=nt.nodes.new('ShaderNodeTexImage'); t.image=im; t.projection='BOX'; t.projection_blend=.15; im.colorspace_settings.name='Non-Color'; tc=nt.nodes.new('ShaderNodeTexCoord'); mp=nt.nodes.new('ShaderNodeMapping'); mp.inputs['Scale'].default_value=(1/f[1],)*3; nt.links.new(tc.outputs['Object'],mp.inputs[0]); nt.links.new(mp.outputs[0],t.inputs[0])
        mx=nt.nodes.new('ShaderNodeVectorMath'); mx.operation='MULTIPLY'; nt.links.new(t.outputs[0],mx.inputs[0]); c=c or (.17,.172,.185); mx.inputs[1].default_value=tuple(2*q for q in c); nt.links.new(mx.outputs[0],b.inputs['Base Color'])
    else: b.inputs['Base Color'].default_value=(*c,1)
    return m
def monter(G):
    """deplie toutes les matieres dans une seule image et prepare la lumiere ; ecrit habitacle.blend"""
    s=bpy.context.scene; obs=[]
    for k,m in G.items():
        o=K.poser('h_'+k,m,matiere(k),.62); obs.append(o)
    print('habitacle',{k:len(m[1]) for k,m in G.items()},sum(len(m[1]) for m in G.values()))
    # depliage : chaque matiere avec sa finesse, puis une seule image
    for o in obs:
        o.data.uv_layers.new(name='uv'); sel=K.sel; sel(o); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.smart_project(angle_limit=math.radians(66),island_margin=.0); bpy.ops.uv.average_islands_scale(); bpy.ops.object.mode_set(mode='OBJECT')
        me=o.data; ar=sum(p.area for p in me.polygons); u=me.uv_layers.active.data; ua=0
        for p in me.polygons:
            q=[u[i].uv for i in p.loop_indices]; ua+=abs((q[1][0]-q[0][0])*(q[2][1]-q[0][1])-(q[2][0]-q[0][0])*(q[1][1]-q[0][1]))/2
        f=math.sqrt(ar/max(ua,1e-9))*FACT.get(o.name[2:],1)*.2
        U=np.zeros(len(u)*2); u.foreach_get('uv',U); u.foreach_set('uv',U*f)
    h=K.reunir(obs,'HABITACLE'); K.sel(h); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.select_all(action='SELECT'); bpy.ops.uv.pack_islands(margin=.0009,shape_method='AABB'); bpy.ops.object.mode_set(mode='OBJECT')
    # lumiere : ciel par les vitres, la carrosserie fait de l'ombre
    P=pickle.load(open('caisse.pkl','rb')); gm=mat('caisse',(.03,.03,.03),.9)
    for k in('caisse_loin','caoutchouc'): K.poser('c',(P[k][0],P[k][1]),gm,3)
    w=bpy.data.worlds.new('w'); s.world=w; w.use_nodes=True; w.node_tree.nodes['Background'].inputs[0].default_value=(.86,.93,1,1); w.node_tree.nodes['Background'].inputs[1].default_value=1.55
    s.cycles.max_bounces=5; s.cycles.diffuse_bounces=4
    bpy.ops.wm.save_as_mainfile(filepath=os.path.abspath('habitacle.blend'))
    if '-v' in sys.argv:
        s.render.engine='CYCLES'
        shot('h1.png',B((-.02,.90,DZ)),B((1.,.62,DZ+.12)),lens=20,size=(1200,700),spp=48); shot('h2.png',B((-.25,1.0,.25)),B((.6,.55,-.10)),lens=22,size=(1200,700),spp=48)
if __name__=='__main__': reset(); monter(formes())
