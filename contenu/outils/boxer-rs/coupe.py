"""Decoupe de la coque : chaque ouverture est une fonction negative dedans. Renvoie des pieces {matiere: maillage}, demi-voiture z>0."""
import numpy as np, maille as M, forme as S
from forme import smax,Wg,H
P=M.psdf; R=M.rounded
AV,AR=(1.249,.270,.385),(-1.208,.287,.402)
def v(p,i,j): return np.stack([p[...,i],p[...,j]],-1)
def cote(poly,zmin=.45): return lambda p: np.maximum(P(poly,v(p,0,1)),zmin-p[...,2])
def dessus(poly,ymin=.5): return lambda p: np.maximum(P(poly,v(p,0,2)),ymin-p[...,1])
def face(poly,x): return lambda p: np.maximum(P(poly,v(p,2,1)),x-p[...,0])
def dos(poly,x): return lambda p: np.maximum(P(poly,v(p,2,1)),p[...,0]-x)
def arche(c): return lambda p: np.maximum(np.hypot(p[...,0]-c[0],p[...,1]-c[1])-c[2],.5-p[...,2])
VITRE=M.smoothpoly([(.548,.812),(.462,.866),(.295,.953),(.095,1.030),(-.12,1.078),(-.36,1.078),(-.60,1.045),(-.84,.975),(-1.02,.895),(-1.115,.838),(-1.09,.815),(-.95,.806),(-.5,.803),(0,.802),(.38,.803)],12)
def vitre(p): return np.maximum(P(VITRE,v(p,0,1)),.35-p[...,2])
def parebrise(p):
    x,y,z=p[...,0],p[...,1],p[...,2]
    a=smax(.265-.10*z*z-x, H.ev(np.clip(x,-2.4,2.4),np.clip(z,0,1))+.030-y,.03)
    return np.maximum(smax(a,z-(Wg(x,y)-.112),.07),-x)
def lunette(p):
    x,y,z=p[...,0],p[...,1],p[...,2]
    a=smax(x+.60+.12*z*z,-1.27-.0*z-x,.03)
    return np.maximum(np.maximum(smax(a,z-(.475+.10*(x+.9)),.09),x+.4),.8-y)
# phares : ovales, dans un plan qui regarde vers l'avant, un peu vers le haut et l'exterieur
PH_C=np.array([1.925,.560,.690]); _d=np.array([.80,.47,.37]); _d/=np.linalg.norm(_d)
PH_U=np.cross([0,1,0],_d); PH_U/=np.linalg.norm(PH_U); PH_V=np.cross(_d,PH_U)
def phare(p,k=1.0):
    q=p-PH_C; a,b=q@PH_U,q@PH_V
    r=((abs(a)/(.118*k))**2.3+(abs(b)/(.150*k))**2.3)**(1/2.3)
    return np.maximum((r-1)*.13,1.45-p[...,0])
GRILLE=R([(-.5,.262),(.395,.262),(.350,.075),(-.5,.075)],.03)
LATERALE=R([(.465,.300),(.800,.345),(.835,.250),(.790,.095),(.440,.080)],[.03,.02,.04,.04,.03])
DRL=R([(.470,.352),(.790,.402),(.796,.382),(.474,.330)],.008)
NASEAU=R([(1.76,.080),(1.72,.300),(1.60,.405),(1.42,.420),(1.36,.340),(1.42,.080)],[.03,.05,.05,.04,.04,.03])
OUIES=[R([(1.500-k*.082,.665),(1.470-k*.082,.660),(1.462-k*.082,.800),(1.492-k*.082,.810)],.010) for k in range(6)]
SORTIE=R([(.795,.560),(.690,.600),(.640,.480),(.628,.130),(.800,.105)],[.02,.03,.05,.03,.02])
ENTREE=R([(-.470,.585),(-.640,.640),(-.690,.600),(-.655,.370),(-.560,.330)],[.03,.03,.02,.03,.04])
FEU=R([(-.5,.690),(.52,.690),(.93,.706),(.93,.650),(.52,.664),(-.5,.664)],.004)
VENT_AR=R([(.610,.470),(.790,.500),(.812,.300),(.655,.270)],[.02,.03,.03,.02])
DIFF=R([(-.5,.330),(.155,.330),(.200,.225),(.500,.215),(.600,.120),(.640,-.2),(-.5,-.2)],[.01,.03,.03,.05,.03,.01,.01])
CAPOTAR=R([(-1.385,-.4),(-1.385,.300),(-1.420,.360),(-1.640,.330),(-1.655,.290),(-1.655,-.4)],.02)
def bas(p):   # bas de caisse, plus haut devant et derriere
    x=p[...,0]; return (.030+.035*np.clip((abs(x)-1.7)/.5,0,1)**2)-p[...,1]
def faire(coque):
    V,T=coque; out={}
    def put(k,*m): out.setdefault(k,[]).extend(m)
    f=S.F; hors=lambda P: P[:,2]>1e-5
    def cut(V,T,g):
        a,b=M.clip(V,T,g,f); return a,b
    def ouvre(m,g,prof,paroi,fond,etapes=2,bord=None):
        nonlocal V,T
        a,b=cut(V,T,g); V,T=b
        if not len(a[0]): print('vide',paroi); return a
        w=M.wall(*a,[(lambda P,N,k=k:P-N*prof*k/etapes) for k in range(1,etapes+1)],keep=hors)
        put(paroi,(w[0],w[1]))
        if fond:
            N=M.normals(*a); put(fond,(a[0]-N*prof,a[1]))
        return a
    (V,T),_=cut(V,T,bas)
    for c in(AV,AR):
        a,(V,T)=cut(V,T,arche(c))
        # retour de l'aile vers l'interieur, puis bavette
        w=M.wall(*a,[lambda P,N:P+[0,0,-.012]*np.ones_like(P)-N*.004,lambda P,N,c=c:P+[0,0,-.045]*np.ones_like(P)],keep=lambda P:P[:,1]>.0)
        put('peinture',w)
    for g,t in((vitre,'joint'),(parebrise,'joint'),(lunette,'joint')):
        a=ouvre(None,lambda p,g=g:g(p)-.014,.005,'joint',None,1)
        A=(a[0]-M.normals(*a)*.005,a[1])
        gl,cad=M.clip(*A,lambda p,g=g:g(p)+.004,None)
        put('vitre_'+g.__name__,gl); put('joint',cad)
    out['phare']=[ouvre(None,phare,.012,'joint',None,1)]
    ouvre(None,face(GRILLE,1.7),.05,'noir','grille'); ouvre(None,face(LATERALE,1.5),.07,'noir','grille'); ouvre(None,face(DRL,1.5),.006,'joint','feu_jour',1)
    ouvre(None,dessus(NASEAU),.055,'carbone','grille')
    for o in OUIES: ouvre(None,dessus(o,.62),.030,'noir','noir')
    ouvre(None,cote(SORTIE,.6),.045,'noir','noir'); ouvre(None,cote(ENTREE,.6),.060,'peinture','grille')
    ouvre(None,lambda p:np.maximum(P(FEU,v(p,2,1)),p[...,0]+1.80),.006,'joint','feu_ar',1)
    ouvre(None,dos(VENT_AR,-1.7),.05,'noir','grille'); out['diff_trou']=[ouvre(None,dos(DIFF,-1.85),.02,'noir',None)]
    ouvre(None,dessus(CAPOTAR,.6),.030,'noir','noir')
    put('peinture',(V,T))
    return {k:M.join(*m) for k,m in out.items()}
