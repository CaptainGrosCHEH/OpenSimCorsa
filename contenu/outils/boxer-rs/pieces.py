"""Pieces ajoutees a la carrosserie. {matiere: [(V, T), ...]} ; les pieces de cote sont faites a droite puis en miroir."""
import numpy as np,math,outils3d as O,forme as S,coupe as C,maille as M
def surface(x=None,y=None,z=None,d=None,f=S.F):
    """point de la coque : la coordonnee absente est cherchee depuis l'exterieur"""
    if x is None: o,v=np.array([d*2.6,y,z]),np.array([-d*1.,0,0])
    elif y is None: o,v=np.array([x,1.6,z]),np.array([0,-1.,0])
    else: o,v=np.array([x,y,1.3]),np.array([0,0,-1.])
    ts=np.linspace(0,2.5,1500); k=np.argmax(f(o+v*ts[:,None])<0); return S.project((o+v*ts[k])[None],f,4)[0]
def aile(corde,ep,camb,n=14):
    s=(1-np.cos(np.pi*np.arange(n+1)/n))/2; h=5*ep*(.2969*s**.5-.126*s-.3516*s*s+.2843*s**3-.1036*s**4); m=-4*camb*s*(1-s)
    return np.array([(-corde*a,corde*(b+c)) for a,b,c in zip(s,m,h)]+[(-corde*a,corde*(b-c)) for a,b,c in list(zip(s,m,h))[-2:0:-1]])
def envergure(prof,at,ang,W,tombe=.045,n=31):
    c,s=math.cos(ang),math.sin(ang); R=[]
    for z in np.linspace(-W/2,W/2,n):
        q=abs(z)/(W/2); dy=-tombe*np.clip((q-.45)/.55,0,1)**2; dx=-.03*q**2
        R.append([(at[0]+x*c+y*s+dx,at[1]-x*s+y*c+dy,z) for x,y in prof])
    return O.dehors(O.grille(R,ferme_v=True,bouts=True))
def faire():
    G={}; 
    def put(k,m,sym=False):
        G.setdefault(k,[]).append(m)
        if sym: G[k].append(M.mirror(*m))
    R=M.rounded
    # ---- aileron
    X,Y,W=-1.93,1.205,1.78
    put('carbone',envergure(aile(.33,.10,.055),(X,Y),math.radians(-7),W)); put('laque',envergure(aile(.145,.10,.05),(X-.318,Y+.058),math.radians(-27),W))
    put('carbone',O.prisme(R([(X+.06,Y-.13),(X+.075,Y+.02),(X-.05,Y+.075),(X-.33,Y+.135),(X-.475,Y+.150),(X-.485,Y-.06),(X-.40,Y-.215),(X-.13,Y-.225)],[.04,.04,.06,.05,.02,.04,.06,.05],4),(0,-.045,W/2-.002),(1,0,0),(0,1,0),.011,.004),True)
    for dy in(-.150,-.120,-.090): put('noir_piece',O.boite((X-.36,Y-.045+dy,W/2+.004),(.13,.010,.006),.002,1,(0,0,-8)),True)
    a=O.lisse([(-1.595,.86),(-1.625,.98),(-1.69,1.11),(-1.78,1.225),(-1.88,1.295),(-1.99,1.315),(-2.08,1.285),(-2.12,1.225)],5); b=O.lisse([(-2.055,1.205),(-2.025,1.243),(-1.965,1.262),(-1.895,1.240),(-1.83,1.172),(-1.775,1.075),(-1.748,.98),(-1.80,.83)],5)
    put('noir_piece',O.prisme([tuple(q) for q in np.vstack([a,b])],(0,0,.385),(1,0,0),(0,1,0),.016,.005),True)
    # ---- lame avant, suit le nez en plan
    zs=np.linspace(0,.895,26); xs=np.array([S.Xf(.10,z) for z in zs])+.050*np.clip((.97-zs)/.25,0,1)**.5+.005; xs=np.minimum(xs,2.33)
    pts=[(x,z) for x,z in zip(xs,zs)]+[(1.70,.955),(1.665,.955),(1.665,.86)]; pl=pts+[(1.665,-.86),(1.665,-.955),(1.70,-.955)]+[(x,-z) for x,z in pts[25:0:-1]]
    put('carbone',O.prisme(pl,(0,.050,0),(1,0,0),(0,0,1),.013,.004))
    put('carbone',O.prisme(R([(1.90,.05),(1.70,.05),(1.68,.165),(1.76,.150)],.015),(0,0,.950),(1,0,0),(0,1,0),.008,.003),True)
    # derives laterales
    for y,l in((.30,.24),(.215,.27)):
        p0=surface(x=2.02,y=y); p1=surface(x=2.02-l,y=y+.07)
        n=np.array([.35,0,.94]); g=[]
        for t in np.linspace(0,1,7):
            q=surface(x=2.02-l*t,y=y+.07*t); w=.052*math.sin(math.pi*min(1,t*1.15+.02))**.7+.008; g.append([q-n*.01,q+n*w])
        g=np.array(g); up=g+[0,.007,0]; r=np.stack([np.c_[g[i,0],g[i,1],up[i,1],up[i,0]].reshape(3,4).T for i in range(7)]); put('carbone',O.dehors(O.grille(r,ferme_v=True,bouts=True)),True)
    # ---- bas de caisse
    sk=[(.80,.865),(.74,.925),(.40,.935),(-.40,.935),(-.70,.955),(-.79,.955),(-.79,.80),(.80,.80)]
    put('carbone',O.prisme(sk,(0,.034,0),(1,0,0),(0,0,1),.012,.004),True)
    put('carbone',O.prisme(R([(-.60,.03),(-.79,.03),(-.80,.17),(-.745,.17)],.012),(0,0,.950),(1,0,0),(0,1,0),.008,.003),True)
    # ---- dessous, passages de roue
    c=[(2.20,.0),(2.10,.60),(1.72,.84),(1.70,.47),(.80,.47),(.80,.86),(-.75,.88),(-.75,.47),(-1.68,.47),(-1.70,.80),(-1.80,.70),(-1.80,0)]
    put('noir_piece',O.prisme(c[1:-1]+[(-1.80,-.70)]+[(x,-z) for x,z in c[-3:0:-1]],(0,.042,0),(1,0,0),(0,0,1),.004,0))
    for cx,cy,r in(C.AV,C.AR):
        th=np.linspace(-.62,math.pi+.62,40); rr=r+.004; g=np.array([[(cx+rr*math.cos(t),cy+rr*math.sin(t),z) for z in(.93,.80,.62,.46)] for t in th])
        for i,t in enumerate(th):   # sous la peau
            for j,z in enumerate((.93,.80)):
                pass
        put('noir_piece',O.vers(O.grille(g[:,1:]),(cx,cy,.7)),True)
        d=np.array([[(cx+q*rr*math.cos(t),cy+q*rr*math.sin(t),.46) for q in(0,1)] for t in th]); put('noir_piece',O.vers(O.grille(d),(cx,cy,2)),True)
    # ---- diffuseur et echappement
    g=np.array([[(-1.70-.50*t,.045+.17*t**1.6,z) for z in np.linspace(-.62,.62,9)] for t in np.linspace(0,1,8)]); put('noir_piece',O.vers(O.grille(g),(-3,-.6,0)))
    put('noir_piece',O.vers(O.grille(np.array([[(-2.13,y,z) for z in(-.60,.60)] for y in(.14,.36)])),(-4,.2,0)))
    for z in(.20,.34,.48): put('carbone',O.prisme(R([(-1.74,.050),(-2.24,.215),(-2.275,.205),(-2.215,.035),(-1.95,-.005)],[.01,.01,.01,.02,.03]),(0,0,z),(1,0,0),(0,1,0),.009,.003),True)
    put('carbone',O.boite((-2.185,.030,0),(.09,.012,1.02),.004,2,(0,0,14)))
    for z in(.063,):
        pr=[(.040,.20),(.0405,-.02),(.041,-.045),(.046,-.052),(.0505,-.046),(.051,-.03),(.050,.20)]
        put('inox',O.vers(O.tour([p for p in pr[3:]],(-2.235,.262,z),(1,0,0),40),(-2.25,3,3)),True); put('inox',O.vers(O.tour(pr[:4],(-2.235,.262,z),(1,0,0),40),(-3.5,.262,z)),True)
        put('noir_piece',O.vers(O.tour([(0,.14),(.0405,.14)],(-2.235,.262,z),(1,0,0),24),(-3,.26,z)),True)
    # ---- lames de la prise d'air du capot moteur
    for k in range(7):
        x=-1.412-.035*k; g=[]
        for z in np.linspace(-.335,.335,15): q=surface(x=x,z=abs(z)); g.append([(q[0]+.013,q[1]+.002,z),(q[0]-.013,q[1]-.012,z),(q[0]-.013,q[1]-.017,z),(q[0]+.013,q[1]-.003,z)])
        put('noir_piece',O.dehors(O.grille(g,ferme_v=True,bouts=True)))
    # ---- retroviseurs
    u=np.linspace(0,2*math.pi,33)[:-1]; g=[]
    for t in np.linspace(0,1,15):
        k=math.sin(math.acos(1-1*min(t*1.05,1)))**.55 if t<1 else 1; k=(1-(1-t)**2.6)**(1/2.6)
        a,bb=.108*k,.066*k; e=lambda q,p:np.sign(q)*abs(q)**p
        g.append([(.565-.115*t,.905+.004*t+bb*e(math.sin(q),.72)-.012*math.cos(q)*k,.985+a*e(math.cos(q),.78)) for q in u])
    mir=O.dehors(O.grille(g,ferme_v=True)); put('laque',mir,True); r0=np.array(g[-1]); c0=r0.mean(0)
    put('joint_piece',O.vers(O.grille([r0,c0+(r0-c0)*.93+[.003,0,0]],ferme_v=True),(-3,.9,1)),True)
    put('miroir',O.vers(O.grille([c0+(r0-c0)*.93+[.004,0,0],np.repeat(c0[None]+[.004,0,0],len(u),0)],ferme_v=True),(-3,.9,1)),True)
    p=surface(x=.52,y=.800); put('noir_piece',O.prisme(R([(.565,.785),(.455,.785),(.475,.835),(.545,.850)],.012),(0,0,.80),(1,0,0),(0,1,0),.02,.006),True)
    put('noir_piece',O.tube(O.lisse([(.512,.800,.775),(.515,.832,.850),(.515,.868,.925),(.512,.886,.965)],5),[.017]*15+[.015],12),True)
    # ---- phares : fond noir, deux projecteurs, anneau
    d,U,V=C._d,C.PH_U,C.PH_V; c=C.PH_C; c=S.project(c[None],S.F,5)[0]; oc=c-d*.045
    put('noir_piece',O.vers(O.grille([[c-d*.012+ (U*.128*math.copysign(abs(math.cos(q))**.87,math.cos(q))+V*.160*math.copysign(abs(math.sin(q))**.87,math.sin(q)))*k-d*h for q in u] for k,h in((1.0,.0),(.93,.034),(.0,.050))],ferme_v=True),c+d),True)
    for s,r in((.060,.046),(-.050,.046)):
        o=oc+V*s-d*.004
        put('chrome',O.vers(O.tour([(r+.006,-.02),(r+.006,.012),(r+.001,.016),(r-.004,.010)],o,d,36),o+d),True); put('lentille',O.vers(O.tour([(r-.004,.010),(r*.80,.020),(r*.5,.028),(r*.2,.032),(0,.0325)],o,d,36),o+d),True)
    el=[oc+U*.098*math.cos(q)+V*.126*math.sin(q)+d*.006 for q in np.linspace(0,2*math.pi,49)]; put('led',O.tube(el,.0050,8,False),True)
    # ---- poignees, essuie-glace, crochet, antenne, trappe
    p=[surface(x=x,y=.640) for x in np.linspace(-.18,-.34,6)]; g=[]
    for q in p: g.append([q+[0,-.013,-.004],q+[0,-.010,.012],q+[0,.010,.012],q+[0,.013,-.004]])
    put('laque',O.dehors(O.grille(g,ferme_v=True,bouts=True)),True)
    def vit(z,x0=1.02):
        ts=np.linspace(x0,.2,400); y=1.0
        return z
    w=[S.project(np.array([[x,S.Hg(np.array(x),np.array(abs(z)))+.0,z]]),S.F,5)[0]+np.array([.012,.012,0]) for x,z in zip(np.linspace(.800,.765,9),np.linspace(-.05,.52,9))]
    put('noir_piece',O.tube(w,.006,6)); put('noir_piece',O.tube([(.90,.80,.20),(.865,.835,.215),w[5]+[.006,.008,0]],[.009,.007,.006],6))
    put('rouge',O.prisme([(math.cos(q)*.028,math.sin(q)*.028) for q in u],(2.262,.350,.33),(0,0,1),(0,1,0),.007,.002)); put('rouge',O.boite((2.235,.350,.33),(.06,.012,.03),.003,1))
    return {k:M.join(*m) for k,m in G.items()}
