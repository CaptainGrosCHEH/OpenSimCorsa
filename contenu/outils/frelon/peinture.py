"""Place de la caisse dans l'image (trois vues a plat : cotes, dessus, bouts), ombres, et peintures calculees d'apres la position de chaque point :
aucun raccord visible. Les phares et feux sont aussi peints : on les voit sur la version allegee.  peinture.py <sortie> [terre] [-o : garde les ombres deja calculees]"""
from details import *
from PIL import Image,ImageDraw,ImageFont
import cv2
N,E1,E2=2048,430.,390.; LC=1742; F1='/usr/share/fonts/opentype/inter/InterDisplay-ExtraBoldItalic.otf'; F2='/usr/share/fonts/opentype/inter/InterDisplay-ExtraBold.otf'; TERRE='terre' in sys.argv; ID='wrc-frelon-terre' if TERRE else 'wrc-frelon'
def classe(n):
    """0 gauche, 1 droite, 2 dessus, 3 avant, 4 arriere, 5 dessous"""
    a=np.abs(n); c=np.where(a[...,2]>=np.maximum(a[...,0],n[...,1]),np.where(n[...,2]>0,1,0),np.where(n[...,1]>=a[...,0],2,np.where(n[...,0]>0,3,4))); return np.where(n[...,1]<-.80,5,c)
def plan(P,c):
    x,y,z=P[...,0],P[...,1],P[...,2]; u=[(x+2.10)*E1+4]*2+[(x+2.10)*E1+4]+[LC+2+(y+.0)*E2]*2+[np.full_like(x,LC+150.)]
    v=[596-(y+.01)*E1,1196-(y+.01)*E1,1600+z*E1,372+z*E2,1112+z*E2,np.full_like(x,1900.)]
    return np.stack([np.choose(c,u),np.choose(c,v)],-1)
def uv_caisse(V,T):
    n=np.cross(V[T[:,1]]-V[T[:,0]],V[T[:,2]]-V[T[:,0]]); n/=np.linalg.norm(n,axis=1)[:,None]+1e-12; c=classe(n); p=plan(V[T],np.repeat(c[:,None],3,1)); return np.clip(np.stack([p[...,0]/N,1-p[...,1]/N],-1),.0005,.9995),c,p
def positions(V,T,c,p):
    """position de la caisse a chaque point de l'image ; le plus exterieur gagne"""
    Q=np.full((N,N,3),np.nan,'f4'); D_=np.full((N,N),-9.,'f4'); ax=[(2,-1),(2,1),(1,1),(0,1),(0,-1),(1,-1)]
    for t,k,q in zip(T,c,p):
        if k==5: continue
        a=np.floor(q.min(0)).astype(int).clip(0,N-1); b=np.ceil(q.max(0)).astype(int).clip(0,N-1); x,y=np.meshgrid(np.arange(a[0],b[0]+1),np.arange(a[1],b[1]+1)); m=np.array([q[1]-q[0],q[2]-q[0]]).T; d=np.linalg.det(m)
        if abs(d)<1e-9: continue
        w=np.linalg.solve(m,np.stack([x.ravel()+.5-q[0,0],y.ravel()+.5-q[0,1]])); l=np.stack([1-w.sum(0),*w]); ok=(l>-.25).all(0) if abs(d)<4 else (l>-.02).all(0); 
        if not ok.any(): continue
        R_=(V[t].T@l[:,ok]).T; X,Y=x.ravel()[ok],y.ravel()[ok]; h=R_[:,ax[k][0]]*ax[k][1]; g=h>D_[Y,X]; Q[Y[g],X[g]]=R_[g]; D_[Y[g],X[g]]=h[g]
    return Q
def dilate(Q,n=10):
    Q=Q.copy()
    for _ in range(n):
        m=np.isnan(Q[...,0]); q=np.where(m[...,None],0,Q); w=(~m).astype('f4'); k=np.ones((3,3),'f4'); s=cv2.filter2D(q,-1,k); c=cv2.filter2D(w,-1,k); Q=np.where((m&(c>0))[...,None],s/np.maximum(c,1)[...,None],Q)
    return Q
# ---- dessins a plat : 900 points par metre ; u vers la droite de celui qui regarde, v vers le haut
EP=900
class Plan:
    def __init__(s,u0,u1,v0,v1): s.b=(u0,u1,v0,v1); s.im=Image.new('L',(int((u1-u0)*EP),int((v1-v0)*EP))); s.d=ImageDraw.Draw(s.im)
    def p(s,u,v): return ((u-s.b[0])*EP,(s.b[3]-v)*EP)
    def texte(s,u,v,t,h,f=F1,an=0,c=255):
        ft=ImageFont.truetype(f,400); b=ft.getbbox(t); i=Image.new('L',(b[2]-b[0]+40,b[3]-b[1]+40)); ImageDraw.Draw(i).text((20-b[0],20-b[1]),t,font=ft,fill=255); k=h*EP/(b[3]-b[1]); i=i.resize((max(1,int(i.width*k)),max(1,int(i.height*k))),Image.LANCZOS)
        if an: i=i.rotate(an,expand=True,resample=Image.BICUBIC)
        x,y=s.p(u,v); s.im.paste(c,(int(x-i.width/2),int(y-i.height/2)),i)
    def poly(s,P,c=255): s.d.polygon([s.p(*q) for q in P],fill=c)
    def ligne(s,P,l,ferme=False,c=255): P=list(P); P=P+P[:2] if ferme else P; s.d.line([s.p(*q) for q in P],fill=c,width=int(l*EP),joint='curve')
    def lu(s,u,v):
        a=np.asarray(s.im).astype('f4')/255; a=cv2.GaussianBlur(a,(0,0),.9); return cv2.remap(a,((u-s.b[0])*EP).astype('f4'),((s.b[3]-v)*EP).astype('f4'),cv2.INTER_LINEAR,borderValue=0)
def contour(nom,ax,cond):
    V=np.vstack([v for n,t,v,f,u in PIECES if n.startswith(nom)][:1]); f=np.array([f for n,t,v,f,u in PIECES if n.startswith(nom)][0]); V,f=M.clean(V,f,2e-3); L=[V[l] for l in M.loops(f)]; L=[l for l in L if cond(l)]; return [l[:,ax] for l in L]
def joints():
    """lignes de portes, capot, hayon, trappe"""
    c=Plan(-2.1,1.95,-.05,1.4); 
    for l in contour('DOORS',[0,1],lambda l:l[:,2].mean()>0): c.ligne(l,.0052,True)
    th=np.linspace(0,2*math.pi,60); c.ligne([(-1.24+.062*np.cos(a),.765+.062*np.sin(a)) for a in th],.004,True)
    d=Plan(-.95,.95,-1.95,2.1)          # dessus : u=-z, v=-x
    for l in contour('HOOD_',[2,0],lambda l:len(l)>12): d.ligne([(-a,-b) for a,b in l],.0050,True)
    a=Plan(-.95,.95,-.05,1.4)           # arriere : u=z
    a.ligne([(-.475,.64),(-.50,.45),(-.47,.405),(.47,.405),(.50,.45),(.475,.64)],.0050); return c,d,a
def nid(x,y,r):
    """nid d'abeilles : distance au centre de la cellule (0..1 au bord) et numero de cellule"""
    a=np.array([1.5*r,0]); h=r*math.sqrt(3)/2; i=np.round(x/(1.5*r)); best=None
    for di in(-1,0,1):
        I=i+di; J=np.round((y/h-np.abs(I)%2)/2); cx=I*1.5*r; cy=(2*J+np.abs(I)%2)*h; dx,dy=abs(x-cx),abs(y-cy); d=np.maximum(dy/h,(dx*math.sqrt(3)/2+dy*.5)/h)
        if best is None: best=[d,cx,cy]
        else: m=d<best[0]; best=[np.where(m,q,b) for q,b in zip((d,cx,cy),best)]
    return best
def melange(a,b,k): return a*(1-k[...,None])+np.array(b,'f4')*k[...,None]
net=lambda d,l=.0016:np.clip(.5-d/l,0,1)          # 1 dedans (d<0), bord adouci
def peindre(Q,C,ao,cls,coul,nom,jo,num='21'):
    x,y,z=Q[...,0],Q[...,1],Q[...,2]; base,noir,clair,num_=coul; img=np.broadcast_to(np.array(base,'f4'),Q.shape).copy()
    s=x+.62*(y-.45)-.16*np.abs(z)                 # coordonnee des rayures : penchee, en chevron sur le toit
    for s0,l in((-.335,.060),(-.545,.105),(-.820,.165)): img=melange(img,noir,net(np.abs(s-s0)-l/2))
    img=melange(img,noir,net(s+1.015)); img=melange(img,clair,net(np.abs(s+1.045)-.007))
    # bas de caisse : noir, qui se defait en nid d'abeilles vers le haut
    yy=y-.16-.055*np.clip((x+.2)/1.3,-1,1)**2; pl=np.where(cls>=3,z,x); d,cx,cy=nid(pl,np.where(cls==2,z,y),.030); k=np.clip(1-(cy-.10)/.20,0,1.02); bas=net((d-np.sqrt(np.clip(k,0,1))*1.02)*.026)*(cls!=2); img=melange(img,noir,np.where((cls!=2)&(s>-1.0),bas,0))
    # capot : chevron noir borde de clair ; masque noir entre les phares
    ch=np.abs(z)-(.335-.20*np.clip((1.80-x)/1.0,0,1)); cap=(x>.78)&(y>.494)&((cls==2)|(cls==3)); img=melange(img,noir,net(ch)*cap); img=melange(img,clair,net(np.abs(ch-.020)-.007)*cap)
    pare=Plan(-.95,.95,-1.95,2.1); pare.texte(0,-1.02,'FRELON',.085,F1); img=melange(img,base,pare.lu(-z,-x)*(cls==2))
    g=cls==0; u=np.where(g,-x,x); 
    def les(mot,X,Y,h,f=F1): 
        for q in(0,1):
            P=Plan(-2.1,2.1,-.05,1.4); P.texte(-X if q==0 else X,Y,mot,h,f); yield P.lu(u,y)*(cls==q)
    def poser(mot,X,Y,h,c,f=F1):
        nonlocal img
        for t in les(mot,X,Y,h,f): img=melange(img,c,t)
    for q in(0,1):                                # plaque de porte
        P=Plan(-2.1,2.1,-.05,1.4); e=-1 if q==0 else 1; R_=M.rounded([(e*a,b) for a,b in((.02,.46),(.47,.46),(.47,.70),(.02,.70))][::e],.018); P.poly(R_); t=P.lu(u,y)*(cls==q); img=melange(img,num_[0],t); P=Plan(-2.1,2.1,-.05,1.4); P.ligne(R_,.006,True); img=melange(img,(18,18,20),P.lu(u,y)*(cls==q)); P=Plan(-2.1,2.1,-.05,1.4); P.poly([(e*a,b) for a,b in((.02,.655),(.47,.655),(.47,.70),(.02,.70))]); img=melange(img,(18,18,20),P.lu(u,y)*(cls==q)*t)
    poser(num,.245,.557,.145,num_[1],F2); poser('OPENSIMRACING',.245,.677,.020,(240,240,240),F2); poser('FRELON',.245,.405,.062,(16,16,18) if sum(base)>400 else clair); poser('ESSAIM',.875,.655,.030,(16,16,18) if sum(base)>400 else clair); poser('WRC',-1.53,.60,.050,clair)
    ar=Plan(-.95,.95,-.05,1.4); ar.texte(0,.555,'FRELON',.060); img=melange(img,clair,ar.lu(z,y)*(cls==4)); ar=Plan(-.95,.95,-.05,1.4); ar.poly(M.rounded([(-.26,.283),(.26,.283),(.26,.393),(-.26,.393)],.012)); img=melange(img,(232,232,228),ar.lu(z,y)*(cls==4)); ar=Plan(-.95,.95,-.05,1.4); ar.texte(0,.338,'FR-021-WR',.062,F2); img=melange(img,(20,20,22),ar.lu(z,y)*(cls==4))
    # joints, ombres, plis
    c,d,a=jo; L=c.lu(x,y)*(cls<2)*(y<.80)+d.lu(-z,-x)*((cls==2)|(cls==3))*(x>.79)+a.lu(z,y)*(cls==4); L=np.clip(L,0,1); cl=np.roll(np.roll(L,-2,0),-1,1); img=melange(img,(5,5,6),L*.92); img=img+((np.clip(cl-L,0,1)*26)[...,None])
    img=img*np.clip(.30+.74*ao,0,1.03)[...,None]
    if TERRE:            # poussiere : bas de caisse, derriere les roues, et tout l'arriere, ou elle est aspiree
        rng=np.random.default_rng(5); b=sum(cv2.resize(rng.random((n_,n_)).astype('f4'),(N,N),interpolation=cv2.INTER_CUBIC)*a_ for n_,a_ in((40,.5),(160,.3),(700,.2))); g=lambda q:np.clip(q,0,1); s_=(z>-9)*1.
        d=.85*g(1-(y-.02)/.42)**1.5; 
        for xr in(AV,AR): d=np.maximum(d,.95*np.exp(-((x-(xr-.44))/.20)**2)*g(1-(y-.10)/.55)*(cls<2)*((x<xr-.25)))
        d=np.maximum(d,.60*(cls==4)*g(1.15-y)); d=np.maximum(d,.10); k=g(d*(.35+1.25*b))*.90; img=melange(img,(150,118,84),k)
    # phares et feux peints, caches par les vrais de pres
    fz=np.stack([np.abs(z),y],-1); dp=P2(PHARE,fz); k=net(dp,.004)*(x>1.25); img=melange(img,(14,15,17),k)
    for a_,b_,r in((.700,.642,.045),(.585,.622,.040)): img=melange(img,(214,222,232),net(np.hypot(np.abs(z)-a_,y-b_)-r,.01)*k)
    img=melange(img,(96,9,8),net(P2(FEU,fz),.004)*(x<-1.55)); img=melange(img,(9,9,10),net(P2(VENT_AR,fz),.004)*(x<-1.5)); img=melange(img,(9,9,10),net(P2(OUIE,np.stack([x,y],-1)),.004)*(cls<2))
    img=np.where(np.isnan(img),12,img).clip(0,255).astype('uint8'); al=np.full((N,N),255,'uint8'); Image.fromarray(np.dstack([img,al]),'RGBA').save(OUT+ID+nom+'.png',optimize=True)
COULEURS={'':((228,98,8),(17,17,19),(246,240,224),((246,246,240),(18,18,20))),'-bleu':((226,229,232),(14,40,110),(250,120,16),((250,250,246),(16,16,18))),'-rouge':((176,14,16),(20,20,23),(240,238,232),((246,246,240),(18,18,20)))}
def monde(rayon=.5):
    """ce qui fait de l'ombre autour de la caisse : sol et roues"""
    s=bpy.context.scene; w=bpy.data.worlds.new('w'); s.world=w; w.light_settings.distance=rayon; bpy.ops.mesh.primitive_plane_add(size=9,location=(0,0,SOL))
    for cx in(AV,AR):
        for z in(-1,1): bpy.ops.mesh.primitive_cylinder_add(vertices=48,radius=.322,depth=.205,location=(cx,z*.807,YR),rotation=(math.pi/2,0,0))
if __name__=='__main__':
    OUT=sys.argv[1]; Z=pickle.load(open('details.pkl','rb')); V,T=Z['caisse']; uv,c,p=uv_caisse(V,T)
    G['feu_ar']; VL,TL=G['caisse_loin'][:2]; nL=np.cross(VL[TL[:,1]]-VL[TL[:,0]],VL[TL[:,2]]-VL[TL[:,0]]); 
    if (nL*(VL[TL].mean(1)-[0,.55,0])*[.3,1,1]).sum()<0: TL=TL[:,::-1]
    Q=positions(V,T,c,p); uvl,cl,pl=uv_caisse(VL,TL); Ql=positions(VL,TL,cl,pl); Q=np.where(np.isnan(Q),Ql,Q); Q=dilate(Q,12)
    if '-o' not in sys.argv or not os.path.exists('ao.npy'):
        reset(); g=mat('g',(.5,.5,.5),.5); o=K.poser('CAISSE',(V,T),g,.6); o.data.uv_layers.new(name='uv').data.foreach_set('uv',uv.ravel()); monde()
        for k,m in Z['pieces'].items():
            if not k.startswith('w_'): K.poser(k,m,g,.6)
        for k in('glaces','parebrise','lunette','caoutchouc','plancher','prise','grille','ouies'): K.poser(k,G[k][:2],g,.6)
        a=K.cuire(o,N,'AO',64,10); np.save('ao.npy',np.where(a[...,3]>0,a[...,0],np.nan))
    ao=np.load('ao.npy').astype('f4'); ao=dilate(np.repeat(ao[...,None],3,2),8)[...,0]; ao=np.where(np.isnan(ao),.8,ao); ao=cv2.bilateralFilter(cv2.medianBlur(ao,3),7,.12,2.5)
    cls=np.zeros((N,N),int); cls[600:1200,:LC]=1; cls[1200:,:LC]=2; cls[:742,LC:]=3; cls[742:1600,LC:]=4; cls[1600:,LC:]=5; jo=joints()
    for n,k in COULEURS.items(): peindre(Q,c,ao,cls,k,n,jo)
