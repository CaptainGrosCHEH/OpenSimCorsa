# les distances de ce fichier sont celles du premier releve : on les passe sur l'axe actuel
_off3,_zedge,_zone,_side_vals,_axe=off3,zedge,zone,side_vals,axe
off3=lambda s,o:_off3(cv(s),o);zedge=lambda s:_zedge(cv(s));zone=lambda T,s:_zone(T,cv(s)%LT);side_vals=lambda sd,z,s:_side_vals(sd,z,cv(s)%LT);axe=lambda s:_axe(cv(s))
import random
random.seed(7)
UPZ=np.array([0,0,1.])
def box(c,ang,lx,ly,z0,h,wall,roof,uw=8.,chunk=None,vh=None,below=2.):
    """boite : centre monde (repere du jeu), angle, longueur, profondeur"""
    ux=np.array([math.cos(ang),math.sin(ang),0]);uy=np.array([-math.sin(ang),math.cos(ang),0]);c=np.array([c[0],c[1],0.])
    k=[c+ux*a*lx/2+uy*b*ly/2 for a,b in((-1,-1),(1,-1),(1,1),(-1,1))];ck=chunk or f'D{int(c[0]//250)}_{int(c[1]//250)}'
    for i in range(4):
        a,b=k[i],k[(i+1)%4];l=np.hypot(*(b-a)[:2]);n=max(1,round(l/uw))
        if below: quad('nm-structure.png',ck,a+UPZ*(z0-below),b+UPZ*(z0-below),b+UPZ*z0,a+UPZ*z0,(0,0),(n,0),(n,.5),(0,.5),flat=True)
        quad(wall,ck,a+UPZ*z0,b+UPZ*z0,b+UPZ*(z0+h),a+UPZ*(z0+h),(0,0),(n,0),(n,vh or 1),(0,vh or 1),flat=True)
    t=[p+UPZ*(z0+h) for p in k];quad(roof,ck,*t,(0,0),(lx/8,0),(lx/8,ly/8),(0,ly/8),flat=True)
    if z0>1: 
        b_=[p+UPZ*z0 for p in k][::-1];quad(roof,ck,*b_,(0,0),(lx/8,0),(lx/8,ly/8),(0,ly/8),flat=True)
def stand(c,ang,lx,ly,h,tex='nm-tribune.png',h0=1.6,roof=False):
    """tribune : 'ang' est la direction de sa longueur, elle regarde vers -uy (cote bas)"""
    ux=np.array([math.cos(ang),math.sin(ang),0]);uy=np.array([-math.sin(ang),math.cos(ang),0]);c=np.array([c[0],c[1],0.]);ck=f'D{int(c[0]//250)}_{int(c[1]//250)}'
    k=[c+ux*a*lx/2+uy*b*ly/2 for a,b in((-1,-1),(1,-1),(1,1),(-1,1))]
    g0=np.mean([gz_(*p[:2]) for p in k[:2]]);lo=min(gz_(*p[:2]) for p in k)-1.5
    n=max(1,round(lx/32));rows=max(1,round(ly/13))*1.
    # gradins : 6 paliers
    ns=8
    for i in range(ns):
        f0,f1=i/ns,(i+1)/ns;z_=g0+h0+h*f0;z2=g0+h0+h*f1
        a,b=k[0]+(k[3]-k[0])*f0,k[1]+(k[2]-k[1])*f0;d_,c_=k[0]+(k[3]-k[0])*f1,k[1]+(k[2]-k[1])*f1
        quad(tex,ck,a+UPZ*z_,b+UPZ*z_,c_+UPZ*z2,d_+UPZ*z2,(0,rows*f0),(n,rows*f0),(n,rows*f1),(0,rows*f1),flat=True)
    S='nm-structure.png'
    quad(S,ck,k[0]+UPZ*lo,k[1]+UPZ*lo,k[1]+UPZ*(g0+h0),k[0]+UPZ*(g0+h0),(0,0),(lx/8,0),(lx/8,.6),(0,.6),flat=True)
    quad(S,ck,k[2]+UPZ*lo,k[3]+UPZ*lo,k[3]+UPZ*(g0+h0+h),k[2]+UPZ*(g0+h0+h),(0,0),(lx/8,0),(lx/8,1.5),(0,1.5),flat=True)
    for a,b in((k[1],k[2]),(k[0],k[3])):
        quad(S,ck,a+UPZ*lo,b+UPZ*lo,b+UPZ*(g0+h0+h),a+UPZ*(g0+h0),(0,0),(ly/8,0),(ly/8,1.5),(0,.5),two=True,flat=True)
    if roof:
        zt=g0+h0+h+4.5
        r=[k[0]+uy*2+UPZ*(zt+1),k[1]+uy*2+UPZ*(zt+1),k[2]+UPZ*zt,k[3]+UPZ*zt];quad('nm-toit.png',ck,*r,(0,0),(lx/8,0),(lx/8,ly/8),(0,ly/8),two=True,flat=True)
        m_=int(lx//12)
        for j in range(m_+1):
            p=k[3]+(k[2]-k[3])*j/m_-uy*.5;box(p,ang,.4,.4,g0+h0+h-1,5.5,S,S,chunk=ck,below=0)
def ang_at(s): return axe(s)[1]-h0
def wl(x,y): return loc((x,y))[0]
def along(s0,s1,off0,off1): # rectangle le long d'une ligne droite
    a,b=off3(s0,(off0+off1)/2),off3(s1,(off0+off1)/2);c=(a+b)/2;return c,math.atan2(*(b-a)[::-1]),np.hypot(*(b-a)),abs(off1-off0)
# --- tribunes de la ligne droite (a droite : elles regardent a gauche)
def standR(s0,s1,o0,o1,h,**k): c,a,l,d_=along(s0,s1,-o0,-o1);stand(c,a+math.pi,l,d_,h,**k)
def standL(s0,s1,o0,o1,h,**k): c,a,l,d_=along(s0,s1,o0,o1);stand(c,a,l,d_,h,**k)
standR(4338,4452+28,23.5,46,11,tex='nm-tribune-principale.png',h0=2.2,roof=False)
standR(44,98,23.5,46,11,tex='nm-tribune-principale.png',h0=2.2)
standR(166,236,26.5,48,8)
# --- autres tribunes : rectangles mesures sur les photos (centre, longueur, profondeur, direction du regard)
def standW(x,y,l,d_,look,h=6.5,**k):
    c=wl(x,y);v=wl(x+look[0],y+look[1])-c;a=math.atan2(v[1],v[0])+math.pi/2;stand(c,a,l,d_,h,**k)
for y0,y1 in((419,355),(336,280)): standW(671.5,(y0+y1)/2,y0-y1,19.5,(1,0))
standW(664,233,61,20,(1,-.07));standW(631,168,56,23,(.78,-.62));standW(595,100,60,22,(.97,-.2))
for x,y,l in((570,893,28),(568,863,28),(571,828,41),(585,784,26),(594,757,27)): standW(x-4,y,l,11,(1,-.12),h=4.5)
standW(781,-134,40,14,(-.1,1),h=5)
# --- stands : garages, etage vitre, toit, tour
zp=max(zedge(s)[0] for s in (4300,4400,30))
c_,a_,l_,d_=along(4298,4452+46,HW+20.15,HW+42);zp=max(gz_(*off3(s,HW+22)) for s in(4310,4380,4440,40))
box(c_,a_,l_,d_,zp-.2,4.6,'nm-garages.png','nm-toit.png',uw=21)
c2_,a_,l2_,d2_=along(4298,4452+46,HW+22.5,HW+40);box(c2_,a_,l2_,d2_,zp+4.4,8.,'nm-facade-verre.png','nm-toit.png',uw=16,below=0)
c3_,_,l3_,d3_=along(4296,4452+48,HW+18.6,HW+41);box(c3_,a_,l3_,d3_,zp+12.4,.5,'nm-toit.png','nm-toit.png',below=0)
ct=off3(4278,HW+34);box(ct,a_,20,20,gz_(*ct),17,'nm-facade-verre.png','nm-toit.png',uw=14,vh=1.3);box(ct,a_,23,23,gz_(*ct)+17,.6,'nm-toit.png','nm-toit.png',below=0)
# --- passerelles et ponts
def pont(a,b,w,z0,deck=.9,rail=1.3,piles=(),tex='nm-structure.png',bandeau=False):
    c=(a+b)/2;v=b-a;an=math.atan2(v[1],v[0]);l=np.hypot(*v);ck=f'P{int(c[0])}'
    box(c,an,l,w,z0,deck,tex,'nm-structure.png',uw=6,chunk=ck,below=0)
    u=v/l;n_=np.array([-u[1],u[0]])
    for sd in(1,-1):
        p,q_=[np.r_[e+n_*sd*w/2,z0+deck] for e in(a,b)]
        quad('nm-barrier-rail.png' if not bandeau else 'nm-bandeau.png',ck,*( (p,q_) if sd<0 else (q_,p)),*((q_+UPZ*rail,p+UPZ*rail) if sd<0 else (p+UPZ*rail,q_+UPZ*rail)),*(((0,0),(l/4,0),(l/4,1),(0,1)) if not bandeau else ((0,0),(round(l/12),0),(round(l/12),1),(0,1))),two=True,flat=True)
    for t in piles:
        p=a+v*t;g_=ground(*p);box(p,an,.9,w*.8,float(g_)-1,z0-float(g_)+1,tex,tex,uw=4,chunk=ck,below=0)
zz_=lambda s:max(zedge(s))
pont(off3(37,HW+20),off3(37,-24),4.5,zz_(37)+6.2,deck=1.,rail=1.6,piles=(),bandeau=True)
box(off3(37,-(HW+7.4)),a_,1.2,3,gz_(*off3(37,-(HW+7.4))),6.2+zz_(37)-gz_(*off3(37,-(HW+7.4))),'nm-structure.png','nm-structure.png',below=1)
pont(off3(1028,HW+4.7+1),off3(1028,-(HW+8)),1.4,zz_(1028)+5.8,deck=.8,rail=.9,piles=(.02,.98),bandeau=True)
pont(off3(1417,38),off3(1427,-46),3.4,zz_(1420)+5.6,piles=(.05,.93))
pont(wl(679,331),wl(822,334),3.6,max(zz_(2057),zz_(3017))+5.6,piles=(.03,.47,.97))
pont(wl(446,8),wl(552,126),9,zz_(3745)+5.4,deck=1.2,rail=1.1,piles=(.18,.72))
# --- batiments divers (repere IGN)
for x,y,l,d_,h,a in((452,171,26,17,6,.63),(478,161,15,9,5,.63),(545,120,20,11,6,.7),(480,625,62,40,9,.62),(440,640,45,25,7,.62),(400,700,75,22,8,-.05),(545,745,45,60,8,0),(548,690,42,16,6,-.1),(560,664,22,12,5,-.1),(904,772,13,13,5,.4),(890,178,12,12,5,.6),(906,160,12,12,5,.6),(396,-20,22,18,9,.9),(420,-55,24,22,11,.9),(728,83,9,14,6,0),(655,455,13,13,5,0),(560,452,14,14,5,.6),(200,420,30,18,6,.6)):
    c=wl(x,y);r=Polygon([c+[-l/2,-l/2],c+[l/2,-l/2],c+[l/2,l/2],c+[-l/2,l/2]])
    if CO.distance(Point(c))<max(l,d_)*.45: print('batiment ecarte',x,y);continue
    box(c,a-h0,l,d_,gz_(*c),h,'nm-batiment.png','nm-toit.png',uw=22)
# --- postes de commissaires
for s,sd in((250,1),(420,-1),(700,1),(905,1),(1230,-1),(1400,1),(1640,1),(1760,1),(1990,1),(2190,-1),(2330,1),(2520,-1),(2720,-1),(2960,1),(3170,1),(3360,1),(3480,-1),(3640,1),(3900,1),(4110,1),(4190,1)):
    T=Z.G if sd>0 else Z.D;o=side_vals(sd,zone(T,s),s)[1]+HW+3.2;p=off3(s,sd*o)
    if CO.distance(Point(p))<1.5: continue
    g_=gz_(*p);box(p,ang_at(s),2.4,2.2,g_+.6,2.2,'nm-structure.png','nm-asphalt-bleu.png',uw=4)
# --- panneaux de freinage
def panneau(s,sd,t):
    T=Z.G if sd>0 else Z.D;z=zone(T,s);o=HW+min(side_vals(sd,z,s)[1]-1.0,4.2+ext(sd,cv(s)));p=off3(s,sd*o);zz0=zedge(s)[0 if sd>0 else 1];h_=axe(s)[1]-h0;n_=np.array([-math.sin(h_),math.cos(h_),0]);v=np.array([math.cos(h_),math.sin(h_),0]);P=np.r_[p,zz0]
    a,b=P+n_*.75,P-n_*.75 # vu dans le sens de la course : gauche puis droite
    quad(f'nm-panneau-{t}.png',f'S{int(s)}',a+UPZ*.6,b+UPZ*.6,b+UPZ*1.35,a+UPZ*1.35,(0,0),(1,0),(1,1),(0,1),flat=True)
    a,b=a+v*.04,b+v*.04;quad('nm-toit.png',f'S{int(s)}',b+UPZ*0,a+UPZ*0,a+UPZ*1.35,b+UPZ*1.35,(0,0),(.2,0),(.2,.1),(0,.1),flat=True)
for s,t in((1515,150),(1565,100),(1615,50),(2115,100),(2157,50),(3073,100),(3117,50),(3370,100),(3420,50),(3938,150),(3987,100),(4030,50)): panneau(s,1 if s<2000 else -1 if s<3300 else 1,t)
# --- ligne de depart et grille
def plat(s0,s1,o0,o1,tex='nm-asphalt-ligne.png',dz=.012,n=1):
    for j in range(n):
        a=s0+(s1-s0)*j/n;b=s0+(s1-s0)*(j+1)/n;q_=[]
        for s,o in((a,o0),(b,o0),(b,o1),(a,o1)):
            p=_off3(s,o);zl,zr=_zedge(s);q_.append(np.r_[p,(zl+zr)/2+(zl-zr)/2*o/HW+dz])
        quad(tex,f'S{int(s0%LT)}',*q_,(0,0),(1,0),(1,1),(0,1))
plat(S0-.3,S0+.3,-HW-ext(-1,S0)+.2,HW-.2)
for j in range(22):
    s=S0-8-8*j+2.7;o=-HW/2 if j%2==0 else HW/2   # nez de la voiture
    plat(s,s+.15,o-1.3,o+1.3);plat(s-1.,s,o+1.15,o+1.3);plat(s-1.,s,o-1.3,o-1.15)
# --- arbres : releves sur les photos, plus haies et bois autour
occ=unary_union([CO.buffer(2.5)])
OCC=prepared.prep(occ)
kept=[tuple(p) for p in np.load('arbres.npy')]   # releves sur les photos de l'IGN
def tree(x,y,h,kind):
    z=gz_(x,y)
    if not z==z: return
    ck=f'A{int(x//200)}_{int(y//200)}';w=h*({'a':.95,'b':.85,'c':.55,'d':.95}[kind]);a=random.random()*3.14
    for r in(a,a+1.571):
        v=np.array([math.cos(r),math.sin(r),0])*w/2;p=np.array([x,y,z-.25]);quad(f'nm-tree-{kind}_n.png',ck,p-v,p+v,p+v+UPZ*h,p-v+UPZ*h,(0.01,0.01),(.99,.01),(.99,.99),(.01,.99),two=True,flat=True)
nt=0
for x,y in kept:
    p=wl(x,y)
    if OCC.contains(Point(p)): continue
    tree(*p,random.uniform(6,11),random.choice('aaabbcd'));nt+=1
# bois et haies hors des photos
for x0,y0,x1,y1,n in((920,430,925,900,26),(960,-60,990,420,30),(870,880,900,1010,30),(1010,300,1180,560,40),(1180,560,1200,900,28),(380,980,820,1040,60),(130,480,380,900,55),(120,60,330,150,40),(380,-160,620,-230,45),(640,-190,1000,-230,45),(-150,-300,100,400,60),(-200,900,300,1250,60),(1100,-300,1280,1200,70),(200,-480,1100,-420,60)):
    for j in range(n):
        x=random.uniform(x0,x1);y=random.uniform(y0,y1);p=wl(x,y)
        if not OCC.contains(Point(p)): tree(*p,random.uniform(7,14),random.choice('aabbcd'));nt+=1
for r in range(330): # horizon
    a=random.uniform(0,6.283);d_=random.uniform(950,1500);p=wl(530+d_*math.cos(a)*.95,400+d_*math.sin(a));x_,y_=p
    if ground(x_,y_)==ground(x_,y_): tree(x_,y_,random.uniform(12,20),random.choice('aab'));nt+=1
print('arbres',nt)
