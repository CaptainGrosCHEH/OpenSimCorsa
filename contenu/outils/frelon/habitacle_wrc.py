"""Habitacle de la Frelon WRC : coque nue, arceau, deux baquets, harnais, copilote, planche de bord, console, levier de vitesses, grand frein a main, roue de secours.
Axes du jeu (x avant, y haut, z droite).  habitacle_wrc.py <sortie> [-v]"""
import os,sys; sys.path.insert(1,os.path.dirname(os.path.abspath(__file__))+'/../boxer-rs')
from corps import *
import habitacle as H
from habitacle import couture,bande
from mathutils.bvhtree import BVHTree
R=M.rounded; DZ=.36; VOL=(.08,.685,-DZ,17.)          # centre du volant et inclinaison
H.COUL.update(arceau=(.46,.47,.48),peinture=(.20,.205,.215),toit=(.20,.205,.215),rouge=(.42,.012,.010),bleu=(.02,.06,.30),mousse=(.03,.03,.032),papier=(.62,.60,.54),combi=(.030,.050,.115),orange=(.78,.24,.01),verre_noir=(.006,.006,.008),kevlar=(.38,.28,.05)); H.FACT.update(peinture=.42,toit=.42,arceau=.55,mousse=.5,papier=.8,combi=.6,kevlar=.6,tissu=.75)
AFF=dict(pilote=((.330,.716,-DZ),.196,.112,14),rapport=((.452,.842,-DZ),.150,.052,8),copilote=((.418,.742,DZ),.170,.088,12))      # afficheurs : centre, largeur, hauteur, inclinaison
COQ=[p for p in PIECES if p[0].startswith('INTERIEUR')]
def bvh_():
    V,T=M.join(*[(p[2],np.array(p[3])) for p in COQ if 'URRU' not in p[0]]); return BVHTree.FromPolygons([tuple(v) for v in V],[tuple(map(int,t)) for t in T])
def formes():
    G={}; BV=bvh_()
    def put(k,m,sym=False):
        G.setdefault(k,[]).append((np.asarray(m[0],float),np.asarray(m[1])))
        if sym: G[k].append(M.mirror(*m))
    def coque(x,an,ret=.045,y0=.66):
        """point de la coque, a l'angle an (degres, 0 a droite, 90 en haut), recule de ret vers l'interieur"""
        d=np.array([0,math.sin(math.radians(an)),math.cos(math.radians(an))]); h=BV.ray_cast(Vector((x,y0,0)),Vector(d)); q=np.array(h[0]) if h[0] is not None else np.array([x,y0,0])+d*.6; return q-d*ret
    def rive(x,ret=.030):
        """bord lateral du toit : le tube s'y cache, hors de la vue du pilote"""
        q=None
        for a in np.arange(75,20,-.5):
            d=np.array([0,math.sin(math.radians(a)),math.cos(math.radians(a))]); h=BV.ray_cast(Vector((x,.66,0)),Vector(d))
            if h[0] is None or np.linalg.norm(np.array(h[0])-[x,.66,0])>.82: break
            q=np.array(h[0])-d*ret
        return q-[0,.010,0]
    for n,t,v,f,u in COQ:
        a=LI.raffiner(*LI.souder(v,np.array(f),np.array(u).reshape(-1,3,2)),n=2,lisse=0); put('toit' if 'UP' in n else 'noir_mat' if 'RU' in n else 'peinture',a[:2])
    # ---- planche de bord floquee, suit le pied du pare-brise
    PB=G0['parebrise'][0]; pied=lambda z:max(.50,float(PB[abs(abs(PB[:,2])-abs(z))<.06][:,0].max())-.030) if (abs(abs(PB[:,2])-abs(z))<.06).any() else .60
    zs=np.linspace(-.735,.735,61); xb=np.array([pied(min(abs(z),.64)) for z in zs]); xb=np.convolve(np.r_[[xb[0]]*3,xb,[xb[-1]]*3],np.ones(7)/7,'valid')
    bande([(.86,.806),(.74,.812),(.62,.812),(.53,.808),(.475,.799),(.452,.786),(.446,.768)],zs,xb,'alcantara',put)
    bande([(.446,.768),(.444,.735),(.448,.690),(.458,.640),(.475,.605),(.505,.590)],zs,xb,'alcantara',put)
    bande([(.505,.590),(.58,.560),(.70,.52),(.84,.50)],zs,xb,'noir_mat',put,2)
    couture(np.c_[np.full(80,.4690),np.full(80,.7985),np.linspace(-.72,.72,80)],put)
    for z in(-.645,.645,-.135,.135):          # aerateurs ronds
        a=np.array([-1,.10,0]); a/=np.linalg.norm(a); o=np.array([.447,.725,z]); put('metal_noir',O.vers(O.tour([(.041,-.01),(.041,.006),(.038,.009),(.034,.006),(.032,-.012)],o,a,36),o+a)); put('noir_mat',O.vers(O.tour([(.033,-.012),(0,-.012)],o,a,24),o+a))
        for k in(-1,0,1): put('plastique',O.boite(o+[-.002,k*.018,0],(.016,.0025,.060),.001,1,(0,0,-10)))
        put('metal',O.vers(O.tour([(.009,-.002),(.009,.010),(.006,.012),(0,.012)],o,a,18),o+a))
    # ---- afficheur du pilote, sur la colonne, et bandeau du rapport au-dessus de la planche
    def boitier(c,l,h,an,ep=.030,mat_='carbone'):
        c=np.asarray(c,float); a=math.radians(an); n=np.array([-math.cos(a),math.sin(a),0]); v=np.array([math.sin(a),math.cos(a),0]); put(mat_,O.prisme(R([(-l/2,-h/2),(l/2,-h/2),(l/2,h/2),(-l/2,h/2)],.010),c-n*ep/2,(0,0,1),v,ep,.003,2)); return c,n,v
    boitier(*AFF['pilote']); put('noir_mat',O.boite((.392,.735,-DZ),(.10,.045,.07),.006))
    boitier(*AFF['rapport'],.026); put('noir_mat',O.boite((.470,.815,-DZ),(.03,.030,.09),.004))
    # afficheur du copilote : distances et temps
    boitier(*AFF['copilote']); put('noir_mat',O.boite((.445,.742,DZ),(.05,.05,.08),.006))
    for k in range(4): put('orange' if k==0 else 'noir_mat',O.boite((.396,.690,DZ+(k-1.5)*.036),(.012,.012,.020),.003,2))
    put('noir_mat',O.boite((.410,.690,DZ),(.022,.022,.160),.004))
    # ---- colonne
    a=math.radians(VOL[3]); ax=np.array([math.cos(a),-math.sin(a),0]); o=np.array(VOL[:3]); put('metal_noir',O.tube([o+ax*.045,o+ax*.20,o+ax*.55],[.024,.024,.020],20)); put('metal',O.vers(O.tour([(.034,.05),(.034,.075),(.026,.080)],o,ax,28),o)); put('noir_mat',O.boite(o+ax*.17+[0,-.005,0],(.10,.066,.088),.010,3,(0,0,-VOL[3])))
    for s in(-1,1): put('noir_mat',O.tube([o+ax*.15+[0,.01,s*.04],o+ax*.145+[0,.028,s*.15]],[.007,.0055],10)); put('plastique',O.boite(o+ax*.144+[0,.030,s*.158],(.012,.014,.036),.004,2))
    # ---- console centrale : plaque carbone inclinee, interrupteurs, fusibles, molettes, coupe-circuit
    n=np.array([-.90,.43,0]); n/=np.linalg.norm(n); v=np.array([n[1],-n[0],0]); c=np.array([.395,.590,0]); P=lambda z,h,e=0:c+np.array([0,0,z])+v*h+n*e
    put('carbone',O.prisme(R([(-.118,-.125),(.118,-.125),(.128,.095),(-.128,.095)],.012),c,(0,0,1),v,.008,.002,2)); put('noir_mat',O.prisme(R([(-.110,-.12),(.110,-.12),(.118,.09),(-.118,.09)],.01),c-n*.045,(0,0,1),v,.080,.004,2))
    for k in range(7):                        # bascules protegees par un arceau
        q=P((k-3)*.030,.062,.004); put('metal',O.vers(O.tour([(.0062,0),(.0062,.003),(.004,.004)],q,n,12),q+n)); put('metal',O.tube([q,q+n*.013+v*.004,q+n*.025+v*.009],[.0022,.0026,.0036],8))
        if k in(0,6): put('rouge',O.prisme(R([(-.010,0),(.010,0),(.010,.030),(-.010,.030)],.004),q-v*.004+n*.027,(0,0,1),n*.35+v*.94,.0022,.0008,1))
    for s in(-1,1): put('metal_noir',O.tube(O.lisse([P(s*.106,.040,.003),P(s*.106,.046,.030),P(s*.106,.078,.030),P(s*.106,.086,.003)],5),.003,8))
    for i in range(3):
        for k in range(8): put(('rouge','bleu','orange','jaune')[(k*3+i)%4],O.prisme([(-.0042,-.0075),(.0042,-.0075),(.0042,.0075),(-.0042,.0075)],P(-.083+k*.0135,-.072+i*.022,.007),(0,0,1),v,.006,.001,1))
    put('noir_mat',O.prisme(R([(-.060,-.036),(.060,-.036),(.060,.036),(-.060,.036)],.006),P(-.036,-.050,.0035),(0,0,1),v,.004,.001,1))
    for z,h,k in((.060,-.020,'rouge'),(.060,-.075,'metal'),(.098,-.048,'orange')): q=P(z,h,.004); put('metal_noir',O.vers(O.tour([(.0205,0),(.0205,.003),(.0165,.006),(.0150,.022),(.0135,.024),(0,.024)],q,n,28),q+n)); put(k,O.vers(O.tour([(.0215,0),(.0215,.0045),(.0195,.005)],q,n,28),q+n)); put('blanc',O.boite(q+n*.0243+v*.008,(.009,.0012,.0016),.0003,1,(0,0,30)))
    q=P(0,.022,.004); put('vert' if 'vert' in H.COUL else 'orange',O.vers(O.tour([(.011,0),(.011,.006),(.009,.008),(0,.008)],q,n,24),q+n)); put('metal',O.vers(O.tour([(.015,0),(.015,.004),(.012,.005)],q,n,24),q+n))
    # ---- tunnel, puis leviers
    pr=[(-.150,.130),(-.125,.235),(-.085,.262),(.085,.262),(.125,.235),(.150,.130)]; pr=O.lisse(pr,4); put('carbone',O.vers(O.grille([[(x,y if x<.35 else y+(x-.35)*.5,z) for z,y in pr] for x in np.linspace(-.62,.72,24)]),(0,2,0)))
    def levier(b,h,r,pomme,soufflet=True):
        L=O.lisse([b,np.asarray(b)*.6+np.asarray(h)*.4,h],6); put('metal_noir',O.tube(L,r,12)); put(*pomme)
        if soufflet: b=np.array(b); put('alcantara',O.tube(O.lisse([b+[0,-.01,0],b+[0,.025,0],b+(np.array(h)-b)*.22],4),[.050,.048,.044,.038,.031,.024,.018,.014,.012],20))
    hL=np.array([.105,.655,-.115]); levier((.150,.262,-.050),hL,.0095,('metal',O.dehors(O.tour([(0,-.012),(.011,-.012),(.016,.002),(.0195,.016),(.021,.030),(.019,.042),(.012,.050),(0,.052)],hL,(-.08,1,-.1),28))))
    hF=np.array([.070,.640,.018]); levier((.060,.262,.030),hF,.0110,('alcantara',O.tube([hF+[-.001,-.075,.002],hF+[0,-.06,.001],hF+[0,.0,0],hF+[.001,.045,-.001],hF+[.001,.052,-.001]],[.0125,.0165,.0165,.0165,.010],20)))
    put('rouge',O.dehors(O.tour([(0,.050),(.0150,.050),(.0165,.056),(.0150,.064),(0,.066)],hF,(.02,1,0),24)))
    put('metal',O.tube([(.060,.300,.030),(.170,.300,.030)],[.006,.006],10)); put('metal_noir',O.tube([(.120,.300,.030),(.245,.300,.030)],[.017,.017],20)); put('noir_mat',O.tube(O.lisse([(.245,.300,.030),(.31,.33,.03),(.38,.28,.02),(.52,.24,.02)],5),.0045,8))      # maitre-cylindre du frein a main
    put('metal_noir',O.prisme(R([(.01,.262),(.27,.262),(.26,.318),(.03,.318)],.008),(0,0,.052),(1,0,0),(0,1,0),.005,.001,1))
    # ---- baquets
    S0=[(.02,.345),(-.10,.318),(-.22,.278),(-.325,.262),(-.400,.300),(-.440,.40),(-.480,.52),(-.520,.64),(-.560,.76),(-.592,.87),(-.612,.965),(-.620,1.035)]
    LA=[.215,.222,.225,.222,.215,.212,.222,.240,.232,.172,.160,.120]; HA=[.055,.085,.110,.128,.135,.135,.150,.165,.120,.085,.150,.090]
    ce=O.lisse([(x,y,0) for x,y in S0],4); k_=np.linspace(0,len(S0)-1,len(ce)); la=np.interp(k_,range(len(S0)),LA); ha=np.interp(k_,range(len(S0)),HA); la,ha=(np.convolve(np.r_[q[:1],q[:1],q,q[-1:],q[-1:]],np.ones(5)/5,'valid') for q in(la,ha)); tg=np.gradient(ce,axis=0); tg/=np.linalg.norm(tg,axis=1)[:,None]; no=np.c_[-tg[:,1],tg[:,0],0*tg[:,0]]; no*=np.sign(no@np.array([1,1.,0]))[:,None]
    u=np.linspace(-1,1,33); forme=np.sign(u)*np.minimum(1,abs(u)*1.45); haut=np.clip((abs(u)-.56)/.44,0,1)**1.5
    def nappe(z0,e): return [[ce[i]+no[i]*(ha[i]*hh*(1 if e==0 else 1)+(0 if e==0 else -e))+np.array([0,0,z0+f*(la[i]+.030*hh+(e if e else 0))]) for f,hh in zip(forme,haut)] for i in range(len(ce))]
    for z0 in(-DZ,DZ):
        A_=np.array(nappe(z0,0)); B_=np.array(nappe(z0,.012)); mil=np.array([-.1,.8,z0]); put('tissu',O.vers(O.grille(A_),mil+[.4,.3,0])); put('carbone',(lambda m:(m[0],O.vers(m,mil+[.4,.3,0])[1][:,::-1]))(O.grille(B_)))
        bord=np.vstack([A_[:,0],A_[-1,1:],A_[::-1,-1][1:],A_[0,::-1][1:]]); bord=np.vstack([bord,bord[:1]]); put('alcantara',O.tube(bord[::2],.0095,8))
        # coussins : assise, lombaires, epaules, tete
        for a_,b_,l,ep in((.06,.235,.72,.030),(.40,.52,.66,.028),(.555,.70,.70,.026),(.865,.945,.62,.032)):
            i0,i1=int(a_*len(ce)),int(b_*len(ce)); g=[]
            for i in range(i0,i1+1):
                t=(i-i0)/(i1-i0); e=ep*(1-(2*t-1)**4)**.5*.8+.004; w=la[i]*l; g.append([ce[i]+no[i]*(e*(1-abs(q)**4)**.5+.002)+np.array([0,0,z0+q*w]) for q in np.linspace(-1,1,17)])
            put('mousse',O.vers(O.grille(g),mil+[.4,.3,0]))
        # harnais six points
        bo=np.array([-.262,.418,z0])
        for s in(-1,1):
            ep_=O.lisse([(-.575,.800,z0+s*.075),(-.535,.800,z0+s*.085),(-.455,.745,z0+s*.088),(-.345,.60,z0+s*.070),(-.275,.465,z0+s*.030),bo],6)
            if z0>0: ep_=ep_+np.array([.062,.020,0])*np.clip(np.linspace(0,3,len(ep_)),0,1)[:,None]
            def sangle(L,w,k,nn): 
                g=[[q-np.asarray(w)*.5*l,q+np.asarray(w)*.5*l] for q,l in zip(L,nn)]; put(k,O.vers(O.grille(g),(.6,1.2,z0)))
            sangle(ep_,(0,0,1),'rouge',np.full(len(ep_),.070)); sangle(O.lisse([bo,(-.285,.405,z0+s*.09),(-.345,.375,z0+s*.175),(-.40,.335,z0+s*.212)],6),(.35,.94,0),'rouge',np.full(19,.046)); sangle(O.lisse([bo,(-.215,.365,z0+s*.018),(-.20,.315,z0+s*.035),(-.23,.285,z0+s*.05)],4),(0,0,1),'rouge',np.full(13,.040))
            put('metal',O.boite(ep_[16]+[.006,.006,0],(.012,.030,.082),.003,2,(0,0,35))); put('noir_mat',O.tube([(-.66,.800,z0+s*.075),(-.60,.805,z0+s*.075),(-.575,.800,z0+s*.075)],.012,6))
            put('metal_noir',O.prisme(R([(-.46,.165),(.02,.165),(.02,.20),(-.10,.30),(-.38,.27),(-.46,.21)],.01),(0,0,z0+s*.245),(1,0,0),(0,1,0),.005,.001,1))
        nb=np.array([.55,.83,0]); put('metal',O.vers(O.tour([(.031,0),(.031,.010),(.026,.015),(0,.016)],bo+[0,.004,0],nb,28),bo+nb)); put('rouge',O.vers(O.tour([(.017,.016),(.016,.020),(0,.020)],bo+[0,.004,0],nb,20),bo+nb))
    # ---- arceau soude
    def barre(P,r=.0205,n=5,k='arceau'): put(k,O.tube(O.lisse(P,n) if n else P,r,14))
    Xh=-.655; an=[-24,4,33,48,58,74,90]; D_=[coque(Xh,a_,.050 if a_<50 else .045) for a_ in an]; D_[0][1]=.140; ar=D_+[q*[1,1,-1] for q in D_[-2::-1]]; barre(ar,.022); co=D_[3]
    for s in(-1,1):
        m=np.array([1,1,s]); L=[rive(x) for x in(-.60,-.40,-.10,.15)]; L=[q*m for q in L]; print('rive',[q.round(2).tolist() for q in L]) if s>0 else None; pa=[]
        for x,y in((.42,1.055),(.60,.955),(.76,.850)):
            h=BV.ray_cast(Vector((x,y-.03,0)),Vector((0,0,1))); z=(h[0][2] if h[0] is not None else .62)-.050; pa.append(np.array([x,y-.030,min(z,.66)])*m)
        barre(L+pa+[np.array([.80,.60,.66])*m,np.array([.80,.14,.655])*m],.021); av=L[-1]
        por=.655; barre([(Xh,.62,s*por),(.10,.37,s*(por+.02)),(.79,.20,s*por)],.0205,0); barre([(Xh,.22,s*por),(.10,.40,s*(por+.012)),(.79,.55,s*por)],.0205,0); barre([(Xh,.60,s*.64),(.02,.585,s*(por+.02)),(.80,.60,s*.655)],.018,0)
        barre([co*m,np.array([-1.10,.86,.56])*m,np.array([-1.40,.66,.50])*m],.0205,0); barre([co*m,np.array([-1.40,.66,-.50])*m],.0190,0); barre([co*m,np.array([Xh,.16,-.60])*m],.0205,0)
        g=av; t=np.array([-.63,coque(-.63,90,.050)[1]-.004,0]); barre([L[0],L[-1]*[1,1,-1]],.0185,0)
        for q,d1,d2 in((co*m,(0,-1,0),(.9,0,0)),(L[-1],(-.9,.06,0),(.7,-.45,0))):      # goussets
            a_=q+np.array(d1)*.10; b_=q+np.array(d2)*.10; put('arceau',O.prisme([(0,0),(1,0),(0,1)],q,a_-q,b_-q,.003,0,1))
    barre([co,co*[1,1,-1]] if False else [(Xh,.805,-.64),(Xh,.805,.64)],.0190,0); barre([L[-1]*[1,1,-1],[.19,coque(.19,90,.045)[1],0],L[-1]],.0195,5)
    for s in(-1,1): barre([rive(-.58)*[1,1,s],rive(-.44)*[1,1,s]],.031,0,'mousse')
    # ---- portes : panneaux en kevlar, mousse, sangle, vide-poche
    for s in(-1,1):
        zp=.722; put('kevlar',O.prisme(R([(-.56,.20),(.60,.20),(.62,.52),(.52,.660),(-.56,.690)],.03),(0,0,s*zp),(1,0,0),(0,1,0),.006,.002,1)); put('mousse',O.boite((-.18,.36,s*(zp-.035)),(.50,.24,.055),.020,3)); put('noir_mat',O.boite((.37,.335,s*(zp-.030)),(.20,.13,.05),.010,2))
        put('rouge',O.tube(O.lisse([(.16,.610,s*(zp-.006)),(.13,.620,s*(zp-.03)),(.05,.622,s*(zp-.034)),(.02,.610,s*(zp-.006))],5),.0065,8)); put('metal',O.boite((.33,.590,s*(zp-.010)),(.09,.022,.012),.004,2))
        for x,y in((-.53,.23),(.56,.23),(.57,.50),(-.53,.66),(0,.21)): q=np.array([x,y,s*(zp-.004)]); put('metal',O.vers(O.tour([(.007,0),(.006,.003),(0,.003)],q,(0,0,-s),10),q+[0,0,-s]))
    # ---- sol : plaques repose-pieds, pedales
    for s in(-1,1): put('alu',O.prisme(R([(0,0),(.40,0),(.40,.40),(0,.40)],.015),(.505,.150,s*DZ-.20),(.94,.34,0),(0,0,1),.004,.001,1)); put('alu',O.prisme(R([(0,0),(.48,0),(.48,.44),(0,.44)],.015),(.02,.142,s*DZ-.22),(1,0,0),(0,0,1),.004,.001,1))
    put('alu',O.boite((.640,.300,DZ),(.014,.20,.36),.005,2,(0,0,-38)))
    for z,w,h,y in((-DZ+.085,.050,.150,.345),(-DZ-.010,.066,.080,.365),(-DZ-.100,.060,.080,.365)):
        put('alu',O.boite((.615,y,z),(.010,h,w),.004,2,(0,0,-28))); put('metal_noir',O.tube([(.622,y+.01,z),(.70,.50,z)],.008,10))
        for k in range(3): put('noir_mat',O.boite((.608+(k-1)*.012,y+(k-1)*.0225,z),(.005,.008,w*.75),.002,1,(0,0,-28)))
    # ---- extincteur, trousse, caisson et prise d'air de toit
    put('rouge_laque',O.dehors(O.tour([(0,-.19),(.045,-.19),(.056,-.175),(.058,0),(.056,.15),(.042,.18),(.016,.19),(.014,.21),(0,.21)],(-.85,.215,0),(0,0,1),32)))
    for z in(-.10,.10): put('metal',O.vers(O.tour([(.0595,-.012),(.0595,.012)],(-.85,.215,z),(0,0,1),32),(-.85,3,z))) 
    put('metal_noir',O.boite((-.85,.235,.225),(.05,.045,.035),.006,2)); y_=coque(-.03,90,.0)[1]; put('carbone',O.boite((-.03,y_-.022,0),(.22,.050,.25),.012,3))
    for s in(-1,1): put('noir_mat',O.boite((-.142,y_-.024,s*.060),(.006,.026,.090),.002,1)); put('metal',O.tube([(-.147,y_-.030,s*.060-.03),(-.147,y_-.030,s*.060+.03)],.003,6))
    put('noir_mat',O.boite((-.03,y_-.055,0),(.10,.022,.07),.006,2)); put('orange',O.boite((-.082,y_-.055,.015),(.004,.010,.012),.001,1))      # intercom
    # ---- roue de secours, sangles, cric
    c=np.array([-1.18,.335,0]); a_=math.radians(8); rot=lambda V:np.c_[V[:,0]*math.cos(a_)-V[:,2]*math.sin(a_)*-1,-V[:,2]*math.cos(a_)+V[:,0]*math.sin(a_),V[:,1]]+c
    def pose(k,m,r=1):
        o=K.poser('q',m,mat('q',(.5,)*3),3); K.alleger(o,r,False) if r<1 else None; V_,T_=O.fin(o); V2=rot(V_); put(k,(V2,T_[:,::-1] if np.linalg.det(rot(np.eye(3))-rot(np.zeros((3,3))))<0 else T_))
    pose('mousse',FR_.pneu(),.55); J,Br=FR_.jante(); pose('blanc',Br,.5); pose('blanc',J,.6)
    for s in(-1,1): put('orange',O.vers(O.grille([[(-1.18+x,.335+.118+.03*(1-abs(x)/.36),s*.10+w) for w in(-.022,.022)] for x in np.linspace(-.36,.36,13)]),(-1.18,2,0)))
    put('rouge_laque',O.boite((-1.52,.43,.25),(.10,.10,.42),.012,2)); put('metal',O.tube([(-1.52,.49,.06),(-1.52,.49,.46)],.016,14))
    # ---- retroviseur interieur
    c=np.array([.300,1.030,0]); g=[]; u=np.linspace(0,2*math.pi,41)[:-1]; e=lambda q,p:math.copysign(abs(q)**p,q)
    for h,k in((0,.0),(0,.97),(.003,1.0),(.012,1.0),(.022,.93),(.030,.70),(.033,.0)): g.append([c+[h,k*.030*e(math.sin(q),.55),k*.118*e(math.cos(q),.55)] for q in u])
    put('noir_mat',O.dehors(O.grille(g,ferme_v=True))); put('noir_mat',O.tube([c+[.028,.0,0],c+[.045,.035,0],c+[.02,.085,0]],[.008,.007,.010],10)); glace=O.vers(O.grille([[c+[-.0012,k*.028*e(math.sin(q),.55),k*.115*e(math.cos(q),.55)] for q in u] for k in(0,1)],ferme_v=True),(-1,1,0))
    # ---- carnet de notes du copilote (lui est pose par fin_hab_wrc.py)
    cb=np.array([.060,.668,DZ]); w=np.array([0,0,1.]); v2=np.array([.80,.60,0])
    for s in(-1,1): put('papier',O.prisme([(0,-.105),(s*.152,-.105),(s*.152,.105),(0,.105)][::s],cb,(0,0,1),v2*[1,1,1]+[-.0,0,0],.008,.001,1))
    put('metal_noir',O.tube([cb-v2*.105,cb+v2*.105],.006,8))
    return {k:M.join(*m) for k,m in G.items()},glace
import importlib.util as _iu; _sp=_iu.spec_from_file_location('roue_wrc',ICI+'/roue.py'); FR_=_iu.module_from_spec(_sp); _sp.loader.exec_module(FR_)
if __name__=='__main__':
    G0=pickle.load(open('caisse.pkl','rb')); reset(); G,gl=formes(); pickle.dump(gl,open('glace.pkl','wb')); H.monter(G); s=bpy.context.scene
    if '-v' in sys.argv:
        s.render.engine='CYCLES'; import json
        for i,(e,t,l) in enumerate((((-.42,.95,-DZ),(1.,.72,-.20),16),((-1.15,1.08,.0),(.6,.55,0),15),((.55,1.02,.0),(-.7,.50,.0),15),((-.25,.95,-.25),(.25,.48,.10),22))): shot('h%d.png'%i,B(e),B(t),lens=l,size=(1000,560),spp=32)
