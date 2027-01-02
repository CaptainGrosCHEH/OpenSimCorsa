# Flore en volume et pierres de la route. Lu par decor.py. Chaque plante est un vrai objet 3D : aucun panneau qui montre un arbre entier.
# Le fichier du circuit ne sait pas repeter un objet : tout est ecrit en entier, d'ou un nombre de faces compte au plus juste selon la distance a la route.
FEU,PIN,ECO,TOU,PIE,CON,MOR='lc-arbre-feuilles_n.png','lc-arbre-pin_n.png','lc-ecorce.png','lc-herbe-touffes_n.png','lc-pierre.png','lc-contact_n.png','lc-feuilles-mortes_n.png'
class Flore:
    def __init__(s): s.o={};s.n={}
    def bloc(s,tex,x,y,pas_):
        k=(tex,int(x//pas_),int(y//pas_),pas_);b=s.o.get(k)
        if b is None: b=s.o[k]=dict(c=((k[1]+.5)*pas_,(k[2]+.5)*pas_),v=[],f=[],two=tex not in(ECO,))
        return b
    def quad(s,b,P,uv):
        i=len(b['v']);b['v']+=[tuple(p) for p in P];b['f'].append((0,[(i+j,u) for j,u in enumerate(uv)]))
    def bande(s,b,P,uv):      # suite de triangles : une seule ligne pour tout un tronc
        i=len(b['v']);b['v']+=[tuple(p) for p in P];b['f'].append((4,[(i+j,u) for j,u in enumerate(uv)]))
FL=Flore();compte={};CLE=[False]
u3=lambda v:v/math.sqrt(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]+1e-12)
def ton(uv,t): return [(u*.5+.5*(t%2),v*.5+.5*(t//2)) for u,v in uv]       # 0 clair ... 3 sombre : voir TONS dans tex.py
def clarte(s): return 0 if s>.55 else 1 if s>.05 else 2 if s>-.45 else 3
CEL=[((0,0),(.5,0),(.5,.5),(0,.5)),((.5,0),(1,0),(1,.5),(.5,.5)),((0,.5),(.5,.5),(.5,1),(0,1)),((.5,.5),(1,.5),(1,1),(.5,1))]
CELT=[[ton(c_,t_) for t_ in range(4)] for c_ in CEL]
def rameau(b,c,n,t,w,h,cel,cl=1):       # un rameau de feuilles : centre, face, direction du haut, taille
    n=u3(n);r=u3(np.cross(t,n));t=np.cross(n,r);r=r*w/2;t=t*h/2;FL.quad(b,(c-r-t,c+r-t,c+r+t,c-r+t),CELT[cel][cl])
def tige(b,p,q,r1,r2,nf,v1,v0=0):       # tronc ou branche, de p a q
    d=u3(q-p);a=u3(np.cross(d,(0,0,1.) if abs(d[2])<.9 else (1.,0,0)));c=np.cross(d,a);P=[];U=[]
    for j in range(nf+1):
        t=2*math.pi*j/nf;o=a*math.cos(t)+c*math.sin(t);P+=[p+o*r1,q+o*r2];U+=[(round(j/nf,2),v0),(round(j/nf,2),v1)]
    FL.bande(b,P,U)
OR=(1+math.sqrt(5))/2
def feuillu(x,y,z,h,niv,cel,l=1.,bas=.16):   # niv : rameaux, branches
    N,nb,nf=((46,5,5),(19,2,4),(9,0,3),(6,0,0))[niv];pas_=(110,160,260,500)[niv];b=FL.bloc(FEU,x,y,pas_);e=FL.bloc(ECO,x,y,pas_);o=np.array([x,y,z])
    rx=h*.235*l*rg.uniform(.9,1.12);zc=h*(.5+bas/2);rz=h*(1-bas)/2;pen=np.r_[rg.normal(0,.03,2)*h,0];r0=.05+h*.014
    if nf: tige(e,o-UP*.4,o+pen*.6+UP*h*.62,r0*1.25,r0*.4,nf,1)
    a0=rg.uniform(0,6.28)
    for i in range(nb):
        a=a0+i*2.4+rg.uniform(-.4,.4);zb=h*rg.uniform(.2,.5);p=o+pen*zb/h+UP*zb;tige(e,p,p+np.array([math.cos(a)*rx*.8,math.sin(a)*rx*.8,h*rg.uniform(.1,.2)]),r0*.42,r0*.1,3,1,.66)
    t=math.sqrt(4*math.pi*(rx*rx+2*rx*rz)/3/N)*(1.72,1.8,1.9,1.95)[niv];C=o+pen+UP*zc
    def pose(c,n,t,cl):
        if CLE[0] and c[2]-z<4.6 and AX.query(unloc(c)[0])[0]<TR+.35+t*.42: return         # rien sur la route sous 4,6 m
        rameau(b,c,n,np.array([0,0,1.])+rg.normal(0,.4,3),t*rg.uniform(.85,1.2),t*rg.uniform(.85,1.15),cel if rg.random()<.85 else (cel+1)%4,cl)
    if niv<2:                      # grosses branches : des bouquets separes, clairs dessus, sombres dessous et vers le tronc
        KB,ni=((9,7),(5,3))[niv];rb=(.50,.60)[niv]*rx;nb_=N//KB
        for i in range(KB):
            zz=.96-1.86*(i+.5)/KB;a=a0+2*math.pi*i/OR+rg.uniform(-.35,.35);q=math.sqrt(1-zz*zz);d=np.array([q*math.cos(a),q*math.sin(a),zz]);B_=C+np.array([d[0]*rx*.62,d[1]*rx*.62,d[2]*rz*.66])*rg.uniform(.9,1.08);a1=rg.uniform(0,6.28);rh=rb*rg.uniform(.85,1.2)
            for j in range(nb_):
                zj=.95-1.55*(j+.5)/nb_;aj=a1+2*math.pi*j/OR;qj=math.sqrt(1-zj*zj);e_=u3(np.array([qj*math.cos(aj),qj*math.sin(aj),zj])+.55*d);s_=.62*e_[2]+.38*zz+.30*float(e_@d)-.12+rg.normal(0,.12)
                pose(B_+e_*rh*np.array([.72,.72,.62]),e_+UP*.2+rg.normal(0,.22,3),rh*1.62,clarte(s_))
        for i in range(ni):        # fond sombre au coeur de la couronne
            a=a0+i*2.4;d=np.array([math.cos(a),math.sin(a),0]);pose(C+d*rx*.22+UP*rz*rg.uniform(-.6,.45),d+rg.normal(0,.2,3),rx*1.15,3)
    else:
        for i in range(N):
            zz=1-2*(i+.5)/N;a=a0+2*math.pi*i/OR+rg.uniform(-.3,.3);q=math.sqrt(1-zz*zz);g_=rg.uniform(.72,1.04);d=np.array([q*math.cos(a),q*math.sin(a),zz]);pose(C+np.array([d[0]*rx,d[1]*rx,d[2]*rz])*g_,np.array([d[0],d[1],d[2]*rx/rz])+UP*.25+rg.normal(0,.28,3),t,clarte(.9*zz+.1+rg.normal(0,.25)))
    compte[niv]=compte.get(niv,0)+1
def pin(x,y,z,h,niv):              # etages de branches qui retombent
    E_,nb=((9,6),(5,5),(4,4),(3,3))[niv];pas_=(110,160,260,500)[niv];b=FL.bloc(PIN,x,y,pas_);o=np.array([x,y,z]);r0=.05+h*.011
    if niv<3: tige(FL.bloc(ECO,x,y,pas_),o-UP*.4,o+UP*h*.93,r0*1.2,.03,(5,4,3)[niv],1)
    for i in range(E_):
        f=i/(E_-1);zb=h*(.24+.66*f);R_=h*(.20*(1-f)**.8+.045)*rg.uniform(.85,1.15);a0=rg.uniform(0,6.28);la=R_*(1.25,1.5,1.8,2.2)[niv]
        for j in range(nb):
            a=a0+2*math.pi*j/nb+rg.uniform(-.2,.2);d=np.array([math.cos(a),math.sin(a),0]);s=np.array([-d[1],d[0],0])*la/2;p=o+UP*(zb+R_*.22);q=o+d*R_*1.12+UP*(zb-R_*.28);k=int(rg.integers(0,2))*.5;g=UP*rg.uniform(-.25,.25)*la/2;cl=clarte(1.3*f-.45+rg.normal(0,.25))
            FL.quad(b,(p-s*.5-g,q-s-g,q+s+g,p+s*.5+g),ton(((k,0),(k,1),(k+.5,1),(k+.5,0)),cl))
    p=o+UP*h*.84
    for a in (0,1.57): d=np.array([math.cos(a),math.sin(a),0])*h*.05;FL.quad(b,(p-d,p+d,p+d*.4+UP*h*.17,p-d*.4+UP*h*.17),ton(((0,0),(.5,0),(.5,1),(0,1)),0))
    compte['pin%d'%niv]=compte.get('pin%d'%niv,0)+1
def buisson(x,y,z,h,N=10):
    b=FL.bloc(FEU,x,y,110);rx=h*rg.uniform(.5,.72);o=np.array([x,y,z]);a0=rg.uniform(0,6.28);t=rx*1.5*math.sqrt(10/N);cel=int(rg.integers(0,4))
    for i in range(N):
        zz=(i+.5)/N;a=a0+2*math.pi*i/OR;q=math.sqrt(1-zz*zz*.9);d=np.array([q*math.cos(a),q*math.sin(a),zz]);c=o+np.array([d[0]*rx*.72,d[1]*rx*.72,h*(.18+.62*zz)]);rameau(b,c,d+UP*.15+rg.normal(0,.3,3),UP+rg.normal(0,.35,3),t*rg.uniform(.8,1.1),h*rg.uniform(.5,.72),cel,clarte(1.5*zz-.72+rg.normal(0,.15)))
    compte['buissons']=compte.get('buissons',0)+1
def touffe(x,y,z,h,sec):           # trois gerbes qui s'ouvrent vers l'exterieur
    b=FL.bloc(TOU,x,y,80);a=rg.uniform(0,6.28);w=h*rg.uniform(1.2,1.9);v=(.75 if rg.random()<.5 else .5) if sec else (.25 if rg.random()<.5 else 0)
    for j in range(3):
        t=a+j*2.094+rg.uniform(-.3,.3);s=np.array([math.cos(t),math.sin(t),0]);d=np.array([-s[1],s[0],0]);p=np.array([x,y,z])+d*.05*w;q=p+d*h*rg.uniform(.15,.45)+UP*h*rg.uniform(.8,1.1);FL.quad(b,(p-s*w*.42,p+s*w*.42,q+s*w*.58,q-s*w*.58),((v,0),(v+.25,0),(v+.25,1),(v,1)))
    compte['touffes']=compte.get('touffes',0)+1
def contact(x,y,r,fort=False,h=.03): # assombrit le sol au pied d'un objet, sans direction
    b=FL.bloc(CON,x,y,110);u=.5 if fort else 0;FL.quad(b,[(x+a*r,y+c*r,gz(x+a*r,y+c*r)+h) for a,c in ((-1,-1),(1,-1),(1,1),(-1,1))],((u,0),(u+.5,0),(u+.5,1),(u,1)));compte['contacts']=compte.get('contacts',0)+1
def mortes(x,y,r,h=.02):             # feuilles mortes posees au bord de la route
    b=FL.bloc(MOR,x,y,110);a=rg.uniform(0,6.28);k=[(r*1.41*math.cos(a+j*1.571),r*1.41*math.sin(a+j*1.571)) for j in range(4)];FL.quad(b,[(x+p,y+q,gz(x+p,y+q)+h) for p,q in k],((0,0),(1,0),(1,1),(0,1)));compte['feuilles mortes']=compte.get('feuilles mortes',0)+1
def pierre(x,y,z,r):               # eclat de calcaire a trois faces
    b=FL.bloc(PIE,x,y,120);a=rg.uniform(0,6.28);P=[]
    for j in range(3): t=a+j*2.094+rg.uniform(-.5,.5);q=r*rg.uniform(.75,1.3);P.append((x+q*math.cos(t),y+q*math.sin(t),z-.01))
    P.append((x+rg.uniform(-.3,.3)*r,y+rg.uniform(-.3,.3)*r,z+r*rg.uniform(.55,.95)));u=rg.integers(0,8)/8;U=[(u,0),(u+.12,0),(u+.06,1),(u,.5),(u+.12,0)]
    i=len(b['v']);b['v']+=P;b['f'].append((4,[(i+j,U[n]) for n,j in enumerate((0,1,3,2,0))]));compte['pierres']=compte.get('pierres',0)+1
def ecrire_flore(f):               # coordonnees au centimetre autour du centre de chaque bloc : fichier trois fois plus petit
    for k_ in [k_ for k_,b_ in FL.o.items() if not b_["f"]]: del FL.o[k_]
    nq=0;g=lambda v:('%.3f'%v).rstrip('0').rstrip('.').lstrip('0') or '0'
    c2=lambda v:('%.2f'%v).rstrip('0').rstrip('.') or '0'
    for j,((tex,*k),b) in enumerate(sorted(((k_,b_) for k_,b_ in FL.o.items()),key=lambda x:(x[0][0].endswith('_n.png'),str(x[0])))):
        cx,cy=b['c'];cz=b['v'][0][2];fl=0x30 if b['two'] else 0x10
        f.write(f'OBJECT poly\nname "FL{j}"\nloc {cx+SH[0]:.3f} {cz+SH[2]:.3f} {-(cy+SH[1]):.3f}\ntexture "{tex}"\nnumvert {len(b["v"])}\n'+''.join(f'{c2(x-cx)} {c2(z-cz)} {c2(cy-y)}\n' for x,y,z in b['v'])+f'numsurf {len(b["f"])}\n')
        for t,R in b['f']: f.write(f'SURF 0x{fl|t:x}\nmat 0\nrefs {len(R)}\n'+''.join(f'{i} {g(u)} {g(v)}\n' for i,(u,v) in R));nq+=len(R)-2
        f.write('kids 0\n')
    return nq
