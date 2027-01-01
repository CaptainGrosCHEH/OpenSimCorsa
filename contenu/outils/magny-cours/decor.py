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
pont(off3(37,HW+20),off3(37,-24),4.5,zz_(37)+6.2,deck=1.,rail=1.6,piles=(),bandeau=True,tex='nm-toit.png')
box(off3(37,-(HW+7.4)),a_,1.2,3,gz_(*off3(37,-(HW+7.4))),6.2+zz_(37)-gz_(*off3(37,-(HW+7.4))),'nm-structure.png','nm-structure.png',below=1)
# --- feux : section Track Lights du circuit. (coin haut gauche, coin bas droit vus par le pilote, role, rang, image allumee, image eteinte)
LUM=[]
def lampe(c,cote,l,h,role,rang,on,off): # c : centre (x,y,z) ; cote : vecteur vers la droite du pilote
    a=np.array(c)-np.r_[cote,0]*l/2+UPZ*h/2;b=np.array(c)+np.r_[cote,0]*l/2-UPZ*h/2;LUM.append((a,b,role,rang,on,off))
def droite(s): h_=axe(s)[1]-h0;return np.array([math.sin(h_),-math.cos(h_)]),np.array([math.cos(h_),math.sin(h_)])
def boitier(c,cote,av,l,h,ep=.18,ck='L',pied=None):
    """boite noire derriere les lampes ; pied : altitude du sol"""
    an=math.atan2(cote[1],cote[0]);p=np.array(c[:2])+av*(ep/2+.02);box(p,an,l,ep,c[2]-h/2,h,'nm-noir.png','nm-noir.png',chunk=ck,below=0)
    if pied is not None: box(p+av*.1,an,.09,.09,pied-.3,c[2]-h/2-pied+.3,'nm-noir.png','nm-noir.png',chunk=ck,below=0)
# cinq feux rouges sous la passerelle blanche, au-dessus du milieu de la piste (place relevee sur la video)
r_,v_=droite(37);zf=zz_(37)+5.75;cf=off3(37.,0.)-v_*2.5
boitier((*cf,zf-.34),r_,v_,4.3,1.44,ck='L37')   # deuxieme rangee (feux verts et jaunes) : supposee, la video ne montre que l'ensemble
for i in range(5): lampe((*(cf+r_*(i-2)*.82),zf),r_,.56,.56,'st_red',50-10*i,'nm-feu-rouge.png','nm-feu-eteint.png')
for i in range(5): lampe((*(cf+r_*(i-2)*.82),zf-.68),r_,.56,.56,'st_yellow' if i in(0,4) else 'st_green',i%2,'nm-feu-jaune.png' if i in(0,4) else 'nm-feu-vert.png','nm-feu-eteint.png')
for x in(-1.9,1.9): box(cf+r_*x+v_*.1,a_,.08,.08,zf+.3,.6,'nm-noir.png','nm-noir.png',chunk='L37',below=0)
# feu de sortie des stands, a droite de la voie, la ou elle rejoint la piste
r2,v2=droite(66);ps=off3(66,HW+1.3);gs_=gz_(*ps) if gz_(*ps)==gz_(*ps) else zedge(66)[0]
boitier((*ps,gs_+2.1),r2,v2,.46,1.4,ck='L66',pied=gs_)
lampe((*ps,gs_+1.66),r2,.36,.36,'pit_blue',0,'nm-feu-bleu.png','nm-feu-eteint.png')
lampe((*ps,gs_+2.54),r2,.36,.36,'pit_red',0,'nm-feu-rouge.png','nm-feu-eteint.png');lampe((*ps,gs_+2.10),r2,.36,.36,'pit_green',0,'nm-feu-vert.png','nm-feu-eteint.png')
pont(off3(1028,HW+4.7+1),off3(1028,-(HW+8)),1.4,zz_(1028)+5.8,deck=.8,rail=.9,piles=(.02,.98),bandeau=True)
pont(off3(1417,38),off3(1427,-46),3.4,zz_(1420)+5.6,piles=(.05,.93))
pont(wl(679,331),wl(822,334),3.6,max(zz_(2057),zz_(3017))+5.6,piles=(.03,.47,.97))
pont(wl(446,8),wl(552,126),9,zz_(3745)+5.4,deck=1.2,rail=1.1,piles=(.18,.72))
# --- batiments divers (repere IGN)
for x,y,l,d_,h,a in((452,171,26,17,6,.63),(478,161,15,9,5,.63),(545,120,20,11,6,.7),(480,625,62,40,9,.62),(440,640,45,25,7,.62),(400,700,75,22,8,-.05),(545,745,45,60,8,0),(548,690,42,16,6,-.1),(560,664,22,12,5,-.1),(904,772,13,13,5,.4),(890,178,12,12,5,.6),(906,160,12,12,5,.6),(396,-20,22,18,9,.9),(420,-55,24,22,11,.9),(728,83,9,14,6,0),(655,455,13,13,5,0),(560,452,14,14,5,.6),(200,420,30,18,6,.6)):
    c=wl(x,y);r=Polygon([c+[-l/2,-l/2],c+[l/2,-l/2],c+[l/2,l/2],c+[-l/2,l/2]])
    if CO.distance(Point(c))<max(l,d_)*.45: print('batiment ecarte',x,y);continue
    box(c,a-h0,l,d_,gz_(*c),h,'nm-batiment.png','nm-toit.png',uw=22)
# --- postes de commissaires : 22, comme dans le reglement particulier FFSA de 2024 ; places deduites des photos et des virages.
# chacun a son panneau lumineux, tourne vers les voitures qui arrivent
np_=0
for s,sd in((250,1),(420,-1),(600,-1),(740,1),(905,1),(1230,-1),(1400,1),(1640,1),(1760,1),(1990,1),(2190,-1),(2330,1),(2520,-1),(2720,-1),(2960,1),(3170,1),(3360,1),(3480,-1),(3640,1),(3900,1),(4110,1),(4190,-1)):
    T=Z.G if sd>0 else Z.D;db=side_vals(sd,zone(T,s),s)[1]+HW;k_=0
    for e_ in(0,8,-8,16,-16,25,-25):
        p=off3(s+e_,sd*(side_vals(sd,zone(T,s+e_),s+e_)[1]+HW+3.2))
        if CO.distance(Point(p))>=1.5: k_=1;break
    if k_:
        g_=gz_(*p);box(p,ang_at(s+e_),2.4,2.2,g_+.6,2.2,'nm-structure.png','nm-asphalt-bleu.png',uw=4)
    else: print('poste sans cabane',s)
    r_,v_=droite(s);o=min(db+.5,HW+ext(sd,cv(s))+16);q_=off3(s,sd*o);zb_=gz_(*q_);zb_=zb_ if zb_==zb_ and o>db else zedge(s)[0 if sd>0 else 1]
    # vise 70 m avant le poste
    w_=off3(s-70,0)-q_;w_=w_/np.hypot(*w_);r_=np.array([-w_[1],w_[0]]);c_=(*q_,zb_+2.7);np_+=1
    boitier(c_,r_,-w_,1.76,1.28,ck=f'L{int(s)}',pied=zb_)
    # une lampe par couleur, toutes au meme endroit : le moteur n'en montre qu'une
    for ro,f_ in(('yellow','jaune'),('blue','bleu'),('green','vert'),('white','blanc'),('red','rouge')): lampe(c_,r_,1.66,1.18,'post_'+ro,np_,f'nm-panneau-{f_}.png','nm-panneau-eteint.png')
print('postes',np_)
# --- mats d'eclairage : blancs, hauts, aux stands et au paddock (places approchees d'apres la video de 2021 et la photo)
MATS=[] # tetes des mats allumes la nuit : stands et paddock seulement
def mat_(p,h=24.,lampe_=False):
    g_=gz_(*p)
    if CO.distance(Point(p))<.0 or g_!=g_: return
    if lampe_: MATS.append((p[0],p[1],g_+h-.9,h-.9))
    ck=f'M{int(p[0]//250)}';box(p,a_,.45,.45,g_-.5,h+.5,'nm-blanc.png','nm-blanc.png',chunk=ck,below=0);box(p,a_,2.6,.5,g_+h-.9,1.1,'nm-noir.png','nm-noir.png',chunk=ck,below=0);box(p,a_,.5,2.6,g_+h-2.3,1.1,'nm-noir.png','nm-noir.png',chunk=ck,below=0)
for s,o in((4291,HW+44),(4385,HW+46),(30,HW+46),(110,HW+30),(4240,HW+45)): mat_(off3(s,o),lampe_=True)
# pylones en treillis vus derriere les grillages (Nurburgring, 180)
for x,y in((700,905),(655,452)):
    c=wl(x,y)
    if CO.distance(Point(c))>2: mat_(c,18.)
# drapeaux au-dessus de la tribune principale
for s in(4350,4372,4394,4416,4438,4460,60,80):
    p=off3(s,-47.);g_=gz_(*p);z_=zedge(s)[1]+13.;box(p,a_,.1,.1,z_-1,7.,'nm-blanc.png','nm-blanc.png',chunk='DR',below=0);P_=np.r_[p,z_+6];d_=np.r_[droite(s)[1],0]*-2.4
    quad('nm-drapeau.png','DR',P_-UPZ*1.5,P_+d_-UPZ*1.7,P_+d_-UPZ*.2,P_,(0,0),(1,0),(1,1),(0,1),two=True,flat=True)
# batiment blanc et vert au toit en damier, a gauche de la chicane
c=wl(249,348);an=ang_at(4290);g_=gz_(*c)
box(c,an,35,17,g_-.3,13,'nm-facade-verre.png','nm-damier.png',uw=12);box(c,an,35.6,17.6,g_+12.7,.5,'nm-blanc.png','nm-damier.png',below=0)
# --- panneaux de freinage
def panneau(s,sd,t):
    T=Z.G if sd>0 else Z.D;z=zone(T,s);o=HW+min(side_vals(sd,z,s)[1]-1.0,4.2+ext(sd,cv(s)));p=off3(s,sd*o);zz0=zedge(s)[0 if sd>0 else 1];h_=axe(s)[1]-h0;n_=np.array([-math.sin(h_),math.cos(h_),0]);v=np.array([math.cos(h_),math.sin(h_),0]);P=np.r_[p,zz0]
    a,b=P+n_*.75,P-n_*.75 # vu dans le sens de la course : gauche puis droite
    quad(f'nm-panneau-{t}.png',f'S{int(s)}',a+UPZ*.6,b+UPZ*.6,b+UPZ*1.35,a+UPZ*1.35,(0,0),(1,0),(1,1),(0,1),flat=True)
    a,b=a+v*.04,b+v*.04;quad('nm-toit.png',f'S{int(s)}',b+UPZ*0,a+UPZ*0,a+UPZ*1.35,b+UPZ*1.35,(0,0),(.2,0),(.2,.1),(0,.1),flat=True)
def repere_(s): # grand trait blanc en travers des bas-cotes, a hauteur du panneau
    for sd in(1,-1):
        z=zone(Z.G if sd>0 else Z.D,s);d_=side_vals(sd,z,s)[1];e_=ext(sd,cv(s))+1.3
        if d_>e_+1: plat(cv(s)-.35,cv(s)+.35,*sorted((sd*(HW+e_),sd*(HW+min(d_,e_+4)))),dz=.02)
PAN=((1515,150),(1565,100),(1615,50),(2112,100),(2155,50),(3073,100),(3117,50),(3370,100),(3420,50),(3938,150),(3987,100),(4030,50))
for s,t in PAN: panneau(s,1 if s<2000 else -1 if s<3300 else 1,t)
# --- ligne de depart et grille
def plat(s0,s1,o0,o1,tex='nm-asphalt-ligne.png',dz=.012,n=1):
    for j in range(n):
        a=s0+(s1-s0)*j/n;b=s0+(s1-s0)*(j+1)/n;q_=[]
        for s,o in((a,o0),(b,o0),(b,o1),(a,o1)):
            p=_off3(s,o);zl,zr=_zedge(s);q_.append(np.r_[p,(zl+zr)/2+(zl-zr)/2*o/HW+dz])
        quad(tex,f'S{int(s0%LT)}',*q_,(0,0),(1,0),(1,1),(0,1))
plat(S0-.3,S0+.3,-HW-ext(-1,S0)+.2,HW-.2)
for s,t_ in PAN: 
    if s not in(3073,3117,3370,3420): repere_(s)
# ligne d'arrivee : 186 m avant la ligne de depart (briefing GT4 France 2024), visible sur la photo a cote de la tour. Le jeu, lui, compte a la ligne de depart.
plat(cv(4285.3),cv(4285.9),-HW-ext(-1,cv(4285))+.2,HW-.2)
# ilot bleu, blanc, rouge entre la chicane et l'entree des stands
for k_,tx_ in enumerate(('nm-curb.png','nm-asphalt-ligne.png','nm-asphalt-bleu.png')):
    A_,B_,C_=[wl(x,y) for x,y in((268.1,314.4),(276.,321.5),(275.,307.6))];u_=(C_-A_)/3;w_=B_-A_
    q_=[A_+u_*k_,A_+u_*(k_+1),A_+u_*(k_+1)+w_,A_+u_*k_+w_]
    if (u_[0]*w_[1]-u_[1]*w_[0])<0: q_=q_[::-1]
    ILOT=[np.r_[p,0.] for p in q_]
    for p in ILOT:
        ds=[(np.hypot(*(off3(s,0)-p[:2])),s) for s in np.arange(4215,4262,1.)];s=min(ds)[1];zl,zr=zedge(s);o=min(ds)[0];p[2]=zl+.015
    quad(tx_,'ILOT',*ILOT,(.05,.1),(.3,.1),(.3,.9),(.05,.9))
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

def feux():
    SH=globals()['SHIFT'];o=['  <section name="Track Lights">']
    for i,(a,b,ro,rg_,on,off) in enumerate(LUM,1):
        c={'st_red':(1,1,1)}.get(ro,(1,1,1));o.append(f'    <section name="{i}">\n      <attstr name="role" val="{ro}" />\n      <attnum name="index" val="{rg_}" />\n      <attstr name="texture on" val="{on}" />\n      <attstr name="texture off" val="{off}" />\n      <attnum name="red" val="1" />\n      <attnum name="green" val="1" />\n      <attnum name="blue" val="1" />')
        for nm,p in(('topleft',a),('bottomright',b)): o.append(f'      <section name="{nm}">\n'+''.join(f'        <attnum name="{k}" unit="m" val="{p["xyz".index(k)]+SH["xyz".index(k)]:.3f}" />\n' for k in 'xyz')+'      </section>')
        o.append('    </section>')
    o.append('  </section>');o.append('  <section name="Track Lamps">')
    for i,(x_,y_,z_,h_) in enumerate(MATS,1): o.append(f'    <section name="{i}">\n'+''.join(f'      <attnum name="{k}" val="{v:.2f}" />\n' for k,v in(('x',x_+SH[0]),('y',y_+SH[1]),('z',z_+SH[2]),('height',h_)))+'    </section>')
    o.append('  </section>');print('mats allumes',len(MATS));f_=f'{OUT}/{NAME}.xml';x=open(f_,encoding='utf-8').read().replace('<!--FEUX-->','\n'.join(o));open(f_,'w',encoding='utf-8').write(x);print('feux',len(LUM))
