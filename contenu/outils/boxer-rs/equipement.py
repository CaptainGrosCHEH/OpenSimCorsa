"""Ce que le jeu anime : feux, glaces des retroviseurs, essuie-glaces, cadrans de nuit. Accord : habillage/COCKPIT.md
python3 equipement.py <dossier de la voiture> <equipement.json>, apres retouches.py"""
import sys,json,math,numpy as np
from PIL import Image,ImageFilter
import retouches as R
from retouches import Ve
def objet(nom,tex,modele,V,T,UV):
    V=np.asarray(V,float); n=np.zeros_like(V); T=[tuple(map(int,t)) for t in T]
    for t in T:
        f=np.cross(V[t[1]]-V[t[0]],V[t[2]]-V[t[0]])
        for i in t: n[i]+=f
    n/=np.linalg.norm(n,axis=1)[:,None]+1e-12; o=R.Obj(); o.nom=nom; o.P=V; o.v=[['0']*3+['%.3f'%q for q in x] for x in n]
    o.tete=['OBJECT poly','name "%s"'%nom,'texture "%s" base'%tex]; e=[l if not l.startswith('refs') else 'refs 3' for l in modele.S[0][0]]; o.S=[(e,['%d %.5f %.5f'%(i,*UV[i]) for i in t]) for t in T]; o.fin=['kids 0']; return o
# ---- glaces
def glaces(O):
    O[:]=[o for o in O if not o.nom.startswith('retro-')]; D={o.nom:o for o in O}; out=[]
    def prend(o,f):
        k=[i for i,(e,r) in enumerate(o.S) if f(o.P[[int(x.split()[0]) for x in r]],[float(q) for q in r[0].split()[1:3]])]; T=[[int(x.split()[0]) for x in o.S[i][1]] for i in k]; o.S=[x for i,x in enumerate(o.S) if i not in set(k)]; return o.P,T
    cen=D['HABITACLE_s_1']; P,T=prend(cen,lambda P,u:abs(P[:,0]-.2344).max()<.0012 and P[:,1].min()>1.0 and abs(P[:,2]).max()<.14); out.append(('retro-centre',P,T))
    for nom,s in(('retro-gauche',-1),('retro-droit',1)):
        # la glace garde sa teinte a elle dans l'image des plastiques
        pl=D['PLASTIQUES_s_0']
        def g(P,u,s=s):
            n=np.cross(P[1]-P[0],P[2]-P[0]); c=P.mean(0); return .2<c[0]<.52 and c[1]>.76 and .74<s*c[2]<1.15 and .36<u[0]<.56 and u[1]>.95 and n[0]<-.2*np.linalg.norm(n)
        P,T=prend(pl,g); out.append((nom,P,T))
    for nom,P,T in out:
        u=sorted({i for t in T for i in t}); q=P[u].copy(); ix={a:b for b,a in enumerate(u)}; q[:,0]-=.001; lo,hi=q.min(0),q.max(0); UV=(q[:,[2,1]]-lo[[2,1]])/(hi-lo)[[2,1]]
        O.append(objet(nom,'retro.png',cen,q,[[ix[a] for a in t] for t in T],UV)); print(nom,len(T),'faces',(hi-lo).round(3),'centre',q.mean(0).round(3))
# ---- pare-brise seul, pour les gouttes ; colonne de direction finie en noir, on la voit dans la vue sans volant
def parebrise(O,D):
    O[:]=[o for o in O if o.nom!='pare-brise']; k=next(j for j,o in enumerate(O) if o.nom=='WIVITRES_s_0'); w=O[k]; f=lambda r:r[0].split()[1:3]==['0.25000','0.75000']
    T=[[int(x.split()[0]) for x in r] for e,r in w.S if f(r)]; w.S=[q for q in w.S if not f(q[1])]; u=sorted({i for t in T for i in t}); ix={a:b for b,a in enumerate(u)}; P=w.P[u].copy(); lo,hi=P.min(0),P.max(0)
    o=objet('pare-brise','pare-brise.png',w,P,[[ix[a] for a in t] for t in T],(P[:,[2,1]]-lo[[2,1]])/(hi-lo)[[2,1]]); o.v=[w.v[i] for i in u]; O.insert(k+1,o)
    im=Image.open(D+'verre.png' if __import__('os').path.exists(D+'verre.png') else 'sortie/verre.png').convert('RGBA'); Image.new('RGBA',(8,8),im.getpixel((im.width//4,im.height//4))).save(D+'pare-brise.png')
    print('pare-brise :',len(T),'faces, pivots a',[round((z-lo[2])/(hi-lo)[2],2) for z in(-.42,.06)],'de la largeur')
def colonne(O,D):
    import cv2
    im=cv2.imread(D+'habitacle.png'); H,W=im.shape[:2]; m=np.zeros((H,W),'uint8')
    for o in O:
        if not o.nom.startswith('HABITACLE'): continue
        for e,r in o.S:
            q=[x.split() for x in r]; c=o.P[[int(x[0]) for x in q]].mean(0)
            if .34<c[0]<.40 and np.hypot(c[1]-.667,c[2]+.2924)<.036: cv2.fillPoly(m,[np.array([[float(x[1])*W,(1-float(x[2]))*H] for x in q]).round().astype(int)],255)
    m=cv2.dilate(m,np.ones((3,3),'uint8'))>0; l=im[m].mean(); im[m]=(im[m]*min(1,30/l)).astype('uint8'); cv2.imwrite(D+'habitacle.png',im,[cv2.IMWRITE_PNG_COMPRESSION,9]); p=D+'habitacle-brillance.png'; b=cv2.imread(p if __import__('os').path.exists(p) else 'sortie/habitacle-brillance.png',cv2.IMREAD_UNCHANGED); M_=cv2.resize(m.astype('uint8'),b.shape[1::-1],interpolation=cv2.INTER_NEAREST)>0; avant=b[M_].mean(0); b[M_]=np.percentile(b.reshape(-1,*b.shape[2:]),30,axis=0).astype('uint8'); cv2.imwrite(p,b,[cv2.IMWRITE_PNG_COMPRESSION,9]); print('brillance :',avant.round(),'->',b[M_][0])
    print('colonne :',int(m.sum()),'points, teinte',round(l),'-> 30')
# ---- essuie-glaces : 530 mm cote conducteur, 575 cote passager (wiperblades.co.uk, Porsche 911 2011-2024) ; deux balais, pivots devant le pare-brise, couches vers la droite au repos
ANGLE=-86.0
def axe(sol,pv,g,S_,TH):
    """direction de l'axe et hauteur du balai : au plus pres de la vitre bombee pendant tout le balayage, sans la toucher"""
    from scipy.optimize import minimize
    def tourne(n,v,t): return v*np.cos(t)+np.cross(n,v)*np.sin(t)+np.outer(v@n,n)*(1-np.cos(t))
    def jeu(q):
        n=np.array([q[0],1,q[1]]); n/=np.linalg.norm(n); H=q[2]+q[3]*S_+q[4]*S_**2; v=g-pv; v=v-(v@n)[:,None]*n+H*n; E=[]
        for t in TH:
            for p in (pv+tourne(n,v,t))[::2]: E.append((p[1]-sol(p[0],p[2])[1])*.87)
        return np.array(E),n,H
    def cout(q): e=jeu(q)[0]; return (np.clip(e,0,1)**2).mean()+40*(np.clip(.0045-e,0,1)**2).mean()+.02*np.clip(.004-e.min(),0,1)
    r=min((minimize(cout,x0,method='Nelder-Mead',options=dict(maxiter=900,xatol=1e-5,fatol=1e-9)) for x0 in((.5,0,.01,0,0),(.6,.1,.02,.01,0),(.55,-.1,.02,0,0))),key=lambda r:r.fun); e,n,H=jeu(r.x); print('balai : jeu de %.1f a %.1f mm, moyenne %.1f'%(e.min()*1e3,e.max()*1e3,e.mean()*1e3)); return n,H
def balais(O,dossier):
    import outils3d as U,maille as M
    O[:]=[o for o in O if o.nom!='essuie-glace']; D={o.nom:o for o in O}; de=D['DETAILS_s_0']; n0=len(de.S)
    if dossier: de.S=[(e,r) for e,r in de.S if not(lambda P:P[:,0].min()>.70 and P[:,0].max()<.94 and P[:,1].min()>.785 and P[:,2].min()>-.056 and P[:,2].max()<.506)(de.P[[int(x.split()[0]) for x in r]])]
    b,_=R.arbre([D['WIVITRES_s_0'],D['JOINTS_s_0'],D['CARROSSERIE_s_0']]); sol=lambda x,z:np.array(b.ray_cast(Ve((x,1.6,z)),Ve((0,-1,0)))[0]); J=[]; st=[]
    for k,(zp,r0,r1) in enumerate(((-.42,.075,.605),(.06,.045,.620))):
        bord=lambda z:.806-.23*max(0,abs(z)-.05)**2      # au repos : couche sur le joint du bas, sous la ligne de vue du pilote
        Z=np.linspace(zp+r0,zp+r1,15); pv=sol(.875,zp); g=np.array([sol(bord(z),z) for z in Z]); S_=np.linspace(0,1,15)[:,None]; TH=np.radians(ANGLE*np.linspace(0,1,15))
        nv,H=axe(sol,pv,g,S_,TH); pv=pv+nv*.022; base=pv-nv*.022; g=g-base; g=base+g-(g@nv)[:,None]*nv+H*nv; lame=U.tube(list(g),.0028,8); arma=U.tube([p+nv*.0075 for p in g[1:-1]],np.interp(np.linspace(0,1,13),[0,.5,1],[.0035,.0070,.0035]),8)
        mi=g[7]+nv*.014; bras=U.tube(U.lisse([pv,pv*.72+mi*.28+nv*.007,mi],8),np.linspace(.0085,.0055,17),10); cap=U.dehors(U.tour([(0,-.018),(.0125,-.018),(.0135,.004),(.010,.011),(0,.012)],pv,nv,20)); cl=U.boite(mi-nv*.006,(.012,.012,.040),.003,2)
        V,T=M.join(lame,arma,bras,cap,cl); st.append((V,T)); uv=np.tile((.047,.985),(len(V),1))
        if dossier: R.ecrire(dossier+'balai-%s.acc'%'gd'[k],['AC3Db']+O.tete[1:4]+['OBJECT world','kids 1'],[objet('BALAI_s_0','plastiques.png',D['JOINTS_s_0'],V-pv,T,uv)])
        J.append(dict(model='balai-%s.acc'%'gd'[k],xpos=pv[0],ypos=-pv[2],zpos=pv[1],xaxis=nv[0],yaxis=-nv[2],zaxis=nv[1],angle=ANGLE))
    V,T=M.join(*st); O.append(objet('essuie-glace','plastiques.png',D['JOINTS_s_0'],V,T,np.tile((.047,.985),(len(V),1)))); print('essuie-glaces :',n0-len(de.S),'anciennes faces retirees,',len(T),'nouvelles'); return J
# ---- feux : place et direction de chaque verre (axes du jeu : x avant, y gauche, z haut)
def feux(O):
    b,C=R.arbre([o for o in O if o.nom.startswith(('CARR','WIFEUX','WIPHARES','LAQUE','BANDEAU'))]); L=[]; r=lambda *q:[round(float(x),4) for x in q]
    def ar(y,z):
        for dz in(0,.004,-.004,.008):
            h=b.ray_cast(Ve((-4,y,z+dz)),Ve((1,0,0)))
            if h[0] and h[0].x<-1.4: return np.array(h[0])
    def verre(t,y,z0,z1,h,size,tex,s):
        A,B_=ar(y,z0),ar(y,z1); m=ar(y,(z0+z1)/2); lo,hi=ar(y-h*.4,(z0+z1)/2),ar(y+h*.4,(z0+z1)/2); n=np.cross(B_-A,hi-lo); n*=-np.sign(n[0]); n/=np.linalg.norm(n); m=m+n*.003
        L.append(dict(type=t,xpos=r(m[0])[0],ypos=r(-s*m[2])[0],zpos=r(m[1])[0],size=size,width=r(np.linalg.norm(B_-A)*1.01)[0],height=h,texture=tex,yaw=r(math.degrees(math.atan2(-s*n[2],-n[0])))[0],pitch=r(math.degrees(math.asin(n[1])))[0]))
    for s in(1,-1):
        d=np.array([.86,.34,.38]); d/=np.linalg.norm(d)
        for t,x,z,R_,size in(('head1',1.795,.632,.060,.20),('head2',1.955,.545,.040,.15)):
            p=np.array(b.ray_cast(Ve((x,1.5,z)),Ve((0,-1,0)))[0])+d*.004; k=dict(xpos=r(p[0])[0],ypos=r(-s*p[2])[0],zpos=r(p[1])[0],yaw=-s*23.8,pitch=19.9)
            L.append(dict(type=t,size=size,width=2*R_,height=2*R_,texture='feu-rond.png',**k)); L.append(dict(type='drl',size=.07,width=2*R_+.030,height=2*R_+.030,texture='feu-anneau.png',**k))
            if t=='head2': L.append(dict(type='indicator '+('right' if s>0 else 'left'),size=.10,width=2*R_+.030,height=2*R_+.030,texture='feu-anneau.png',**k))
        for z0,z1,y in((.440,.545,.583),(.545,.645,.583),(.645,.735,.588)):
            verre('rear',y,z0,z1,.040,.05,'feu-ligne.png',s); verre('brake',y,z0,z1,.115 if z1<.7 else .100,.11,'feu-diodes.png',s)
        verre('indicator '+('right' if s>0 else 'left'),.597,.742,.786,.070,.10,'feu-barre.png',s); verre('reverse',.533,.455,.515,.026,.06,'feu-barre.png',s)
    # Brouillard arriere : un seul, au milieu, dans le bas du bandeau, comme la 992 (essai sous la pluie de Harry's Garage, photo sur 911supercars.com ; rennlist.com, 992 GT3,
    # sujet 1305366). Les 911 d'avant l'avaient a gauche. Largeur lue sur la photo, a 3 cm pres : 15 cm
    verre('rain',.600,-.075,.075,.016,.10,'feu-barre.png',1); L[-1]['mode']='steady'; [verre('rear',.605,z0,z1,.022,.03,'feu-bande.png',q) for q in(1,-1) for z0,z1 in((0,.218),(.218,.434))]; L.append(dict(type='brake2',xpos=-1.625,ypos=0,zpos=.868,size=.07,width=.25,height=.028,texture='feu-diodes1.png',yaw=0,pitch=12)); return L
def images(D):
    def s(n,a): Image.fromarray(np.dstack([np.full(a.shape+(3,),255),np.clip(a,0,1)*255]).astype('uint8'),'RGBA').save(D+n,optimize=True)
    g=lambda h,w:np.mgrid[0:h,0:w]+.5; y,x=g(128,128); q=np.hypot(x-64,y-64)/64; s('feu-rond.png',np.clip((1-q)/.10,0,1)*(.55+.45*np.exp(-(q/.45)**2))); s('feu-anneau.png',np.clip(1-abs(q-.90)/.085,0,1)**.6)
    y,x=g(64,256); q=np.hypot(np.maximum(abs(x-128)-98,0),y-32); s('feu-barre.png',np.clip((30-q)/7,0,1))
    y,x=g(32,64); s('feu-bande.png',np.clip(np.minimum(y,32-y)/5,0,1))
    def diodes(n,lignes,cols,h,w,fond):
        y,x=g(h,w); u=(x/w*cols)%1-.5; v=(y/h*lignes)%1-.5; a=np.exp(-((u/.34)**4+(v/.27)**4)); bord=np.minimum(np.minimum(y,h-y)/6,1); s(n,np.maximum(a,fond)*bord)
    diodes('feu-diodes.png',3,11,128,256,.38); diodes('feu-ligne.png',1,11,48,256,.20); diodes('feu-diodes1.png',1,18,32,256,.45)
    y,x=g(64,128); c=np.where((y<34)[...,None],np.array([150,168,188])+(34-y)[...,None]*.9,np.array([66,70,70])-(y-34)[...,None]*.5); Image.fromarray(np.clip(c,0,255).astype('uint8')).save(D+'retro.png',optimize=True)
def nuit(D):
    a=np.asarray(Image.open(D+'cadran.png').convert('RGB')).astype('f4'); l=a.max(2); k=np.clip((l-62)/70,0,1); H=a.shape[0]; k[int(H*1560/2048):]=0; k[int(H*995/2048):int(H*1515/2048),:int(H*1245/2048)]=0
    Image.fromarray((a*k[...,None]*.85).astype('uint8')).save(D+'cadran-nuit.png',optimize=True); print('nuit :',int((k>.5).sum()),'points eclaires')
if __name__=='__main__':
    D=sys.argv[1].rstrip('/')+'/'; images(D); nuit(D)
    class Liste(list): pass
    t,O=R.lire(D+'sc-boxer-rs.acc'); O=Liste(O); O.tete=t; glaces(O); w=balais(O,D); parebrise(O,D); colonne(O,D); L=feux(O); R.ecrire(D+'sc-boxer-rs.acc',[('kids %d'%len(O) if l.startswith('kids') else l) for l in t],O)
    json.dump(dict(feux=L,balais=w),open(sys.argv[2],'w'),indent=1,default=float); print(len(L),'feux'); [print(q) for q in L if q['ypos']<=0]
