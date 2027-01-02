"""Ouvertures, phares, feux, aileron, lame, diffuseur, retroviseurs : tout ce qui n'est pas la caisse. Ecrit details.pkl"""
from corps import *
from mathutils.bvhtree import BVHTree
import pieces as PC_
R=M.rounded; P2=M.psdf
def bvh(V,T): return BVHTree.FromPolygons([tuple(v) for v in V],[tuple(map(int,t)) for t in T])
G=pickle.load(open('caisse.pkl','rb')); D={}
def put(k,m,sym=False):
    D.setdefault(k,[]).append((np.asarray(m[0],float),np.asarray(m[1])))
    if sym: D[k].append(M.mirror(*m))
# ---- lignes : (|z|, y) vu de face ou de dos, (x, y) vu de cote
PHARE=R([(.395,.585),(.455,.672),(.700,.712),(.800,.676),(.790,.600),(.640,.566),(.50,.560)],[.012,.03,.05,.02,.03,.06,.05])
FEU=R([(.455,.628),(.500,.725),(.800,.745),(.868,.700),(.862,.640),(.700,.615)],[.015,.03,.04,.03,.02,.05])
VENT_AR=R([(.500,.195),(.525,.330),(.720,.345),(.745,.235),(.690,.190)],.022)
OUIE=R([(.560,.500),(.660,.520),(.640,.300),(.585,.270)],[.02,.02,.03,.02])
ZF=lambda p:np.stack([abs(p[...,2]),p[...,1]],-1); ZC=lambda p:p[...,:2]
def normales(V,T):
    n=M.normals(V,T); return n
def densifier(V,T,g,h,bande):
    """coupe en deux les aretes plus longues que h dans la bande autour de g=0 : des decoupes nettes, sans trou dans le maillage"""
    for _ in range(6):
        e=np.sort(np.concatenate([T[:,[0,1]],T[:,[1,2]],T[:,[2,0]]]),1); u,inv=np.unique(e,axis=0,return_inverse=True); inv=inv.reshape(-1); L=np.linalg.norm(V[u[:,0]]-V[u[:,1]],axis=1); q=(V[u[:,0]]+V[u[:,1]])/2
        c=(L>h)&(abs(g(q))<bande+L/2)
        if not c.any(): break
        idx=np.full(len(u),-1); idx[c]=np.arange(c.sum())+len(V); V=np.vstack([V,q[c]]); m=idx[inv].reshape(3,-1).T; O_=[]
        for t,(a,b,d) in zip(T,m):
            n=int(a>=0)+int(b>=0)+int(d>=0)
            if n==0: O_.append(t); continue
            if n==3: O_+=[(t[0],a,d),(a,t[1],b),(d,b,t[2]),(a,b,d)]; continue
            for k in range(3):
                x,y,z=(a,b,d)[k],(a,b,d)[(k+1)%3],(a,b,d)[(k+2)%3]; p0,p1,p2=t[k],t[(k+1)%3],t[(k+2)%3]
                if n==1 and x>=0: O_+=[(p0,x,p2),(x,p1,p2)]; break
                if n==2 and x>=0 and y>=0: O_+=[(x,p1,y),(p0,x,y),(p0,y,p2)]; break
        T=np.array(O_)
    return V,T
def ouvrir(V,T,g,prof,pas=2):
    """enleve la partie g<0 ; renvoie le reste, le morceau retire et son bord qui s'enfonce"""
    V,T=densifier(V,T,g,.007,.006); a,b=M.clip(V,T,g,None); N=M.normals(*a); w=M.wall(a[0],a[1],[lambda P,N,k=k:P-N*prof*k/pas for k in range(1,pas+1)],lambda p:abs(g(p))<.002); return b,a,w
def caisse(V,T,tout=True):
    S_={}
    av=lambda p:p[...,0]
    for nom,g,prof in(('phare',lambda p:np.maximum(P2(PHARE,ZF(p)),1.25-p[...,0]),.045),('feu',lambda p:np.maximum(P2(FEU,ZF(p)),p[...,0]+1.55),.020),
                      ('vent_ar',lambda p:np.maximum(P2(VENT_AR,ZF(p)),p[...,0]+1.5),.05),('ouie',lambda p:np.maximum(P2(OUIE,ZC(p)),.6-abs(p[...,2])),.045)):
        (V,T),a,w=ouvrir(V,T,g,prof); S_[nom]=(a,w,prof)
    return V,T,S_
if __name__=='__main__':
    V,T=G['caisse'][0],G['caisse'][1]; n=M.normals(V,T); c=V-[0,.55,0]
    if (n*c*[.3,1,1]).sum(1).mean()<0: T=T[:,::-1]; print('caisse retournee')
    V,T,S_=caisse(V,T); BV=bvh(V,T); BT=bvh(*M.join(*[G[k][:2] for k in('caisse','ouies','parebrise','grille','caoutchouc','glaces')]))
    def haut(x,z): h=BT.ray_cast(Vector((x,1.7,z)),Vector((0,-1,0))); return np.array(h[0]),np.array(h[1])*np.sign(h[1][1])
    def devant(y,z,s=1): h=BT.ray_cast(Vector((s*3,y,z)),Vector((-s,0,0))); return np.array(h[0]),np.array(h[1])*np.sign(h[1][0]*s)
    def cote_(x,y): h=BT.ray_cast(Vector((x,y,2)),Vector((0,0,-1))); return np.array(h[0])
    # ---- phares : cuvette, deux projecteurs, lame de jour
    a,w,p=S_['phare']; N=M.normals(*a); put('noir_piece',(a[0]-N*p,a[1])); put('noir_piece',O.double(w)); put('w_phare',(a[0]-N*.002,a[1]))
    d=np.array([.94,.26,.22]); d/=np.linalg.norm(d)
    for s in(1,-1):
        ds=d*[1,1,s]
        for z,y,r in((.700,.642,.041),(.585,.622,.036)):
            q,nq=devant(y,s*z); o=q-ds*.050
            put('chrome',O.vers(O.tour([(r+.006,-.012),(r+.006,.016),(r+.002,.022),(r-.003,.016)],o,ds,48),o+ds)); put('lentille',O.vers(O.tour([(r-.003,.014),(r*.82,.026),(r*.55,.034),(r*.25,.039),(0,.040)],o,ds,48),o+ds)); put('led',O.vers(O.tour([(r+.012,.008),(r+.012,.014),(r+.009,.017),(r+.007,.014)],o,ds,48),o+ds))
        l=[]
        for z in np.linspace(.455,.745,16): y=np.interp(z,[.455,.55,.64,.745],[.655,.680,.694,.697]); q,nq=devant(y,s*z); l.append(q-nq*.020)
        put('led',O.tube(O.lisse(l,3),.0045,8))
    # ---- feux arriere : fond a diodes, verre
    a,w,p=S_['feu']; N=M.normals(*a); put('feu_fond',(a[0]-N*p*.8,a[1])); put('noir_piece',O.double(w)); put('w_feu',(a[0]-N*.002,a[1]))
    for k in('vent_ar','ouie'): a,w,p=S_[k]; N=M.normals(*a); put('noir_piece',O.double(w)); put('maille',(a[0]-N*p,a[1]))
    for s in(1,-1):
        for k in range(4):          # ouies des ailes avant : lames
            y=.325+k*.048; g=[]
            for t in np.linspace(0,1,6): x=.570+.085*t; z=cote_(.60,y)[2]; g.append([(x,y,s*(z-.006)),(x,y+.022,s*(z-.030)),(x,y+.025,s*(z-.030)),(x,y+.005,s*(z-.004))])
            put('carbone',O.dehors(O.grille(g,ferme_v=True,bouts=True)))
    # ---- calandre : montant au milieu et lames, puis bouche du bas
    for y0,y1,x0 in((.352,.492,0),(.115,.262,1)):
        for k in range(3 if x0 else 2):
            y=y0+(y1-y0)*(k+1)/(4 if x0 else 3); g=[]
            for z in np.linspace(-.37,.37,17): q=devant(y,z)[0]+[.008,0,0]; g.append([q+[0,-.005,0],q+[.010,0,0],q+[0,.005,0],q+[-.03,.003,0],q+[-.03,-.003,0]])
            put('noir_piece',O.dehors(O.grille(g,ferme_v=True,bouts=True)))
    put('laque',O.prisme(R([(1.79,.340),(1.872,.345),(1.868,.425),(1.846,.505),(1.79,.51)],[.004,.02,.03,.02,.004]),(0,0,0),(1,0,0),(0,1,0),.070,.012,3))
    for s in(1,-1):                  # antibrouillards bouches par une grille ronde
        q,nq=devant(.215,s*.60); put('noir_piece',O.vers(O.tour([(.046,-.02),(.046,.004),(.040,.008),(.036,.002),(0,.002)],q+[.006,0,0],(1,0,s*.25),32),q+[1,0,0]))
    # ---- lame avant en carbone : suit le bas du bouclier
    g=[]
    for z in np.linspace(-.875,.875,45):
        q=devant(.050,np.clip(z,-.86,.86))[0]; e=.040*(1-.5*(abs(z)/.875)**3); x=q[0]; g.append([(x-.20,.010,z),(x+e-.010,.010,z),(x+e,.016,z),(x+e-.010,.022,z),(x-.20,.022,z)])
    put('carbone',O.dehors(O.grille(g,ferme_v=True,bouts=True)))
    for s in(1,-1):
        for y0,x0 in((.19,1.60),(.31,1.565)):       # ailettes
            g=[]
            for t in np.linspace(0,1,9): x=x0+.075-.20*t; y=y0+.060*t; z0=cote_(min(x,1.60),y)[2] if x<1.62 else devant(y,.80)[0][2]; w=.010+.065*min(1,t*2.2)-.040*max(0,t-.7)/.3; z0=np.interp(x,[1.45,1.68],[.872,.800]); g.append([(x,y,s*z0),(x-.006,y,s*(z0+w)),(x-.006,y+.006,s*(z0+w)),(x,y+.010,s*z0)])
            put('carbone',O.dehors(O.grille(g,ferme_v=True,bouts=True)))
    # ---- bas de caisse
        put('carbone',O.prisme(R([(-.90,.004),(.60,.004),(.60,.020),(-.90,.020)],.004),(0,0,s*.855),(1,0,0),(0,1,0),.075,.005,2)) 
        put('carbone',O.prisme(R([(-.89,.010),(.59,.010),(.63,.110),(-.93,.110)],.012),(0,0,s*.772),(1,0,0),(0,1,0),.030,.005,2))      # joue qui relie la lame au bas de porte
    # ---- diffuseur et echappement
        for z in(.12,.34): put('carbone',O.prisme(R([(-1.72,.030),(-2.035,.055),(-2.045,.135),(-1.98,.150),(-1.72,.085)],[.004,.02,.02,.02,.004]),(0,0,s*z),(1,0,0),(0,1,0),.006,.002,1))
    g=[]
    for z in np.linspace(-.62,.62,25): g.append([(-1.70,.045,z),(-2.00,.118,z),(-2.00,.126,z),(-1.70,.053,z)])
    put('carbone',O.dehors(O.grille(g,ferme_v=True,bouts=True)))
    o=(-2.085,.165,-.46); put('inox',O.vers(O.tour([(.042,.35),(.042,.012),(.041,.002),(.039,0),(.037,.002)],o,(1,0,0),48),(-2,3,-.46))); put('inox',O.vers(O.tour([(.037,.002),(.0365,.10)],o,(1,0,0),48),(-3.5,.165,-.46))); put('noir_piece',O.vers(O.tour([(.037,.10),(0,.10)],o,(1,0,0),24),(-4,.165,-.46)))
    # ---- aileron : deux plans, derives, deux supports
    X,Y,W=-1.60,1.215,1.50; put('carbone',PC_.envergure(PC_.aile(.27,.11,.060,18),(X,Y),math.radians(-7),W,.02,31)); put('laque',PC_.envergure(PC_.aile(.15,.10,.060,16),(X-.265,Y+.050),math.radians(-27),W,.02,31))
    put('carbone',O.prisme(R([(X+.05,Y-.075),(X+.05,Y+.030),(X-.06,Y+.070),(X-.41,Y+.140),(X-.43,Y+.130),(X-.43,Y-.11),(X-.38,Y-.135),(X-.03,Y-.110)],[.03,.03,.05,.01,.01,.03,.03,.04],5),(0,0,W/2),(1,0,0),(0,1,0),.010,.003,2),True)
    yh=haut(-1.44,.40)[0][1]; put('carbone',O.prisme(R([(-1.34,haut(-1.34,.40)[0][1]-.01),(-1.47,yh-.02),(-1.77,Y-.005),(-1.62,Y-.005)],[.01,.02,.01,.01]),(0,0,.40),(1,0,0),(0,1,0),.012,.004,2),True)
    # ---- feu de pluie, au milieu du bouclier arriere, au-dessus du diffuseur
    q=devant(.205,0,-1)[0]; put('noir_piece',O.boite(q+[-.004,0,0],(.030,.052,.150),.006,2)); put('sangle',O.boite(q+[-.0200,0,0],(.004,.038,.134),.0015,2))
    # ---- bavettes, crochets, attaches de capot, antennes
    for s in(1,-1):
        for x,z0 in((AV-.395,.80),(AR-.380,.79)): put('bavette',O.prisme(R([(-.115,-.17),(.115,-.17),(.120,.10),(-.120,.10)],.015),(x,.085,s*z0),(0,0,1),(.10,1,0),.006,.002,1))
        q,nq=haut(1.60,s*.42); put('inox',O.vers(O.tour([(.017,-.002),(.017,.004),(.014,.006),(0,.006)],q,nq,20),q+nq))
    put('sangle',O.tube(O.lisse([(1.82,.085,.50),(1.885,.085,.50),(1.915,.072,.50),(1.915,.050,.50),(1.88,.040,.50)],5),.011,8)); put('sangle',O.tube(O.lisse([(-1.98,.17,.52),(-2.06,.165,.52),(-2.09,.150,.52),(-2.075,.130,.52),(-2.0,.13,.52)],5),.011,8))
    for x,z,h in((-.62,-.18,.30),(-.80,.16,.16)): q,nq=haut(x,z); put('noir_piece',O.tube([q-[0,.005,0],q+[-.02,.02,0],q+[-.02-h*.28,h,0]],[.011,.006,.0022],8))
    # ---- retroviseurs : coque laquee, glace a part
    for s in(1,-1):
        b=np.array([.575,.845,s*.905]); g=[]
        for t in np.linspace(0,1,11):
            e=math.sqrt(max(0,1-(1-t)**2.2)) if t<1 else 1; x=b[0]+.075*(1-t)-.045*t; g.append([(x,b[1]+.056*e*math.copysign(abs(math.sin(q))**.62,math.sin(q)),b[2]+.092*e*math.copysign(abs(math.cos(q))**.62,math.cos(q))) for q in np.linspace(0,2*math.pi,33)[:-1]])
        m=O.dehors(O.grille(g,ferme_v=True,bouts=True)); put('laque',m); k=s; put('noir_piece',O.tube(O.lisse([cote_(.60,.795)*[1,1,s]+[0,0,-s*.02],(.575,.812,s*.845),(.585,.825,s*.87)],5),[.016]*11,10)); put('glace_'+('droite' if s>0 else 'gauche'),O.vers((np.array([(b[0]-.0465,b[1]+v*.048,b[2]+u*.083) for u,v in((-1,-1),(1,-1),(1,1),(-1,1))]),np.array([(0,1,2),(0,2,3)])),b-[1,0,0]))
    def reduire(m,r):                # les decoupes ont rajoute des points partout autour d'elles
        o=K.poser('r',M.clean(*m,1e-5),mat('r',(.5,)*3),4); K.alleger(o,r,True); return O.fin(o)
    V,T=reduire((V,T),.62)
    D2={k:M.join(*m) for k,m in D.items()}; D2.update({k:reduire(D2[k],r) for k,r in(('noir_piece',.33),('w_phare',.12),('w_feu',.16),('feu_fond',.16),('maille',.12))}); pickle.dump(dict(caisse=(V,T),pieces=D2),open('details.pkl','wb')); print(len(T),{k:len(m[1]) for k,m in D2.items()})
