# Decor : arbres (d'apres la photo), herbes hautes, clotures, depart, arrivee, bouts fermes, public. Lu par build.py.
random.seed(52);rg=np.random.default_rng(52)
def box(c,ang,lx,ly,z0,h,wall,roof=None,uw=None,ch=None):
    ux=np.array([math.cos(ang),math.sin(ang),0]);uy=np.array([-math.sin(ang),math.cos(ang),0]);c=np.array([c[0],c[1],0.]);k=[c+ux*a*lx/2+uy*b*ly/2 for a,b in((-1,-1),(1,-1),(1,1),(-1,1))];ch=ch or f'D{int(c[0]//300)}_{int(c[1]//300)}'
    for i in range(4):
        a,b=k[i],k[(i+1)%4];n=max(1,round(np.hypot(*(b-a)[:2])/uw)) if uw else 1;quad(wall,ch,a+UP*z0,b+UP*z0,b+UP*(z0+h),a+UP*(z0+h),(0,0),(n,0),(n,1),(0,1),flat=True)
    quad(roof or wall,ch,*[p+UP*(z0+h) for p in k],flat=True)
ang=lambda s:axr(s)[1]-h0
def dr(s): h=ang(s);return np.array([math.sin(h),-math.cos(h)]),np.array([math.cos(h),math.sin(h)])   # droite du pilote, avant
# --- arbres
TX={'a':'lc-arbre-a_n.png','b':'lc-arbre-b_n.png','p':'lc-pin_n.png'};LA={'a':.95,'b':.85,'p':.62}
na=0
def arbre(x,y,h,k,croix=True):
    global na
    z=gz(x,y)-.3;w=h*LA[k]/2;a=rg.uniform(0,3.14);ch=f'A{int(x//220)}_{int(y//220)}'
    for r in (a,a+1.571)[:2 if croix else 1]:
        v=np.array([math.cos(r),math.sin(r),0])*w;p=np.array([x,y,z]);quad(TX[k],ch,p-v,p+v,p+v+UP*h,p-v+UP*h,(.01,.01),(.99,.01),(.99,.99),(.01,.99),two=True,flat=True)
    na+=1
CB=CO.buffer(2.7)   # les branches ne descendent pas sur la route
for pas_,r0,r1,h1,h2 in ((4.6,0,24,9,15),(8.5,24,75,11,17),(17.,75,300,13,18),(34.,300,1700,15,21)):
    x,y=np.meshgrid(np.arange(0,3800,pas_),np.arange(300,4300,pas_));P=np.c_[x.ravel(),y.ravel()];P=P+rg.uniform(-.42,.42,P.shape)*pas_;d=AX.query(P)[0];k=(d>=r0)&(d<r1)&masque(FO,P);P=P[k];pin=masque(PI_,P);L=loc(P);ok=~contains_xy(CB,L[:,0],L[:,1])
    for (x_,y_),q in zip(L[ok],pin[ok]): arbre(x_,y_,rg.uniform(h1,h2),'p' if q else ('a' if rg.random()<.62 else 'b'))
print('arbres',na)
# haies et bois inventes, loin, hors de la photo
for i in range(900):
    a=rg.uniform(0,6.283);d=rg.uniform(2100,3900);P=np.array([1900+d*math.cos(a),2200+d*math.sin(a)])
    if 0<P[0]<3800 and 300<P[1]<4300: continue
    for j in range(3):
        q=loc(P+rg.uniform(-28,28,2))[0];z=float(ground(*q))
        if z==z: arbre(*q,rg.uniform(13,20),'a' if rg.random()<.6 else 'b',False)
# --- lisiere : buissons et herbes hautes au bord de la route
nb=0
for sd in (1,-1):
    s=-10.
    while s<LR+8:
        l=lim(sd,s);p=off(s,sd*(l+rg.uniform(.1,1.2)));w=unloc(p)
        if masque(FO,w)[0] or l<HW+5:
            h=rg.uniform(1.3,3.2);z=gz(*p)-.25;v=np.r_[dr(s)[1],0]*h*.75;quad('lc-buisson_n.png',f'H{int(s//160)}{sd}',np.r_[p,z]-v,np.r_[p,z]+v,np.r_[p,z+h]+v,np.r_[p,z+h]-v,(.01,.01),(.99,.01),(.99,.99),(.01,.99),two=True,flat=True);nb+=1
        o=TR+rg.uniform(-.25,.9);a_,b_=off(s,sd*o),off(s+2.6,sd*(o+rg.uniform(-.3,.3)));z1,z2=ZS(s)-.05,ZS(s+2.6)-.05;h=rg.uniform(.22,.5)
        if rg.random()<.5 and not(SA-6<s<SA+6 or SD-6<s<SD+6): quad('lc-hautes_n.png',f'H{int(s//160)}{sd}',np.r_[a_,z1],np.r_[b_,z2],np.r_[b_,z2+h],np.r_[a_,z1+h],two=True,flat=True)
        s+=rg.uniform(2.,3.)
print('buissons',nb)
# --- cloture de pature en terrain ouvert
for sd in (1,-1):
    for s in np.arange(-10,LR+8,5.):
        l1,l2=lim(sd,s),lim(sd,s+5)
        if min(l1,l2)>HW+5.5 and not (SA-40<s<SA+45):
            a_,b_=off(s,sd*l1),off(s+5,sd*l2);z1,z2=ZS(s)-.05,ZS(s+5)-.05;quad('lc-cloture_n.png',f'C{int(s//160)}{sd}',np.r_[a_,z1],np.r_[b_,z2],np.r_[b_,z2+1.15],np.r_[a_,z1+1.15],(0,0),(2,0),(2,1),(0,1),two=True,flat=True)
# --- panneaux : poteau et plaque, face aux voitures
def plaque(s,o,tex,l=.9,h=.9,z=1.1,dos='lc-gris.png'):
    r,v=dr(s);p=off(s,o);g=max(ZS(s),gz(*p))-.02;ch=f'S{int(s//160)}';c=np.r_[p,g];r3=np.r_[r,0]*l/2;v3=np.r_[v,0]*.05
    quad(tex,ch,c-r3+UP*z,c+r3+UP*z,c+r3+UP*(z+h),c-r3+UP*(z+h),flat=True);quad(dos,ch,c+r3+v3+UP*z,c-r3+v3+UP*z,c-r3+v3+UP*(z+h),c+r3+v3+UP*(z+h),flat=True);box(p+v*.09,ang(s),.06,.06,g-.3,z+h*.7+.3,'lc-bois.png',ch=ch)
bo=lambda sd,s,d=1.5:sd*min(TR+d,lim(sd,s)-.3)
for sd in (1,-1):
    plaque(SD-25,bo(sd,SD-25),'lc-p-horloge.png');plaque(SD,bo(sd,SD,1.1),'lc-p-depart.png')
    plaque(SA-100,bo(sd,SA-100),'lc-p-damier-jaune.png');plaque(SA,bo(sd,SA,1.1),'lc-p-damier-rouge.png');plaque(SA+300,bo(sd,SA+300),'lc-p-stop.png')
for i in range(1,5): plaque(SD+i*1000,bo(-1,SD+i*1000),f'lc-p-km{i}.png',.6,.45,.7)
# fleches dans les virages serres : a l'exterieur, tournees vers la voiture qui arrive
i=3
while i<len(segs)-3:
    if abs(K[i])>1/48.:
        j=i
        while j+1<len(segs)-3 and abs(K[j+1])>1/70. and K[j+1]*K[i]>0: j+=1
        sd=-1 if K[i]>0 else 1;sm=(SB[i]+SB[j+1])/2
        for s in (sm-7,sm,sm+7):
            o=sd*min(TR+2.2,lim(sd,s)-.3);p=off(s,o);w=off(s-28,0)-p;w/=np.hypot(*w);r=np.array([-w[1],w[0]]);g=max(ZS(s),gz(*p));c=np.r_[p,g];r3=np.r_[r,0]*.45
            quad('lc-p-gauche.png' if sd<0 else 'lc-p-droite.png',f'S{int(s//160)}',c-r3+UP*.7,c+r3+UP*.7,c+r3+UP*1.3,c-r3+UP*1.3,two=True,flat=True);box(p-w*.06,ang(s),.06,.06,g-.3,1.5,'lc-bois.png',ch=f'S{int(s//160)}')
        i=j
    i+=1
# --- arches gonflables de depart et d'arrivee
def arche(s,tex):
    r,v=dr(s);z=ZS(s);a=ang(s);d1,d2=min(TR+1.1,lim(1,s)-.2),min(TR+1.1,lim(-1,s)-.2)
    for d,sd in ((d1,1),(d2,-1)): box(off(s,sd*d),a,1.,1.,z-.3,5.1,'lc-arche.png',ch=f'S{int(s//160)}')
    c=(off(s,d1)+off(s,-d2))/2;L_=d1+d2+1;r3=np.r_[r,0]*L_/2;v3=np.r_[v,0]*.5;c=np.r_[c,z+4.4];ch=f'S{int(s//160)}'
    for g in (-1,1): a_,b_=c-r3*(-g if g>0 else 1)+v3*g,c+r3*(-g if g>0 else 1)+v3*g;quad(tex,ch,a_,b_,b_+UP*1.1,a_+UP*1.1,flat=True)
    quad('lc-arche.png',ch,c-r3-v3+UP*1.1,c+r3-v3+UP*1.1,c+r3+v3+UP*1.1,c-r3+v3+UP*1.1,flat=True);quad('lc-arche.png',ch,c-r3+v3,c+r3+v3,c+r3-v3,c-r3-v3,flat=True)
arche(SD,'lc-a-depart.png');arche(SA,'lc-a-arrivee.png')
# --- bottes de paille : elles ferment la route aux deux bouts, devant le mur du jeu
def bottes(s,av):
    r,v=dr(s);o=-lim(-1,s)-1.
    while o<lim(1,s)+1.5:
        for e,z in ((0,0.),(1.25,0.)): box(off(s+av*e,o+rg.uniform(-.05,.05)),ang(s)+rg.uniform(-.06,.06),1.15,1.2,ZS(s)+z-.05,1.25,'lc-paille.png',ch='BOUT')
        o+=1.25
    c=np.r_[off(s-av*.66,0),ZS(s)+1.15];r3=np.r_[r,0]*1.5*(1 if av>0 else -1);quad('lc-p-barree.png','BOUT',c-r3,c+r3,c+r3+UP*.8,c-r3+UP*.8,two=True,flat=True)
bottes(LR+8.3,1);bottes(-8.3,-1)
# derriere les bottes : haies serrees, on ne voit pas la suite
for s0,av in ((LR+12,1),(-12,-1)):
    for o in np.arange(-22,22.1,1.7):
        for e in (0,3): p=off(s0+av*(e+rg.uniform(0,1.5)),o);arbre(*p,rg.uniform(3.5,7),'a')
# --- public derriere la rubalise, commissaires, camionnettes
def rubalise(s1,s2,sd):
    for s in np.arange(s1,s2,3.):
        o1,o2=sd*(lim(sd,s)-.4),sd*(lim(sd,s+3)-.4);a_,b_=np.r_[off(s,o1),ZS(s)],np.r_[off(s+3,o2),ZS(s+3)];ch=f'S{int(s//160)}'
        quad('lc-rubalise.png',ch,a_+UP*.85,b_+UP*.85,b_+UP*.95,a_+UP*.95,(0,0),(6,0),(6,1),(0,1),two=True,flat=True);box(a_[:2],ang(s),.05,.05,a_[2]-.3,1.4,'lc-bois.png',ch=ch)
def public(s1,s2,sd,n):
    rubalise(s1,s2,sd)
    for i in range(n):
        s=rg.uniform(s1+.5,s2-.5);p=off(s,sd*(lim(sd,s)+rg.uniform(.6,4)));g=gz(*p);w=off(s-12,0)-p;w/=np.hypot(*w);r=np.r_[-w[1],w[0],0]*.33;c=np.r_[p,g-.03];k=int(rg.integers(0,8));h=rg.uniform(1.55,1.85)
        quad('lc-gens_n.png',f'G{int(s//160)}',c-r,c+r,c+r+UP*h,c-r+UP*h,(k/8+.004,.01),(k/8+.121,.01),(k/8+.121,.99),(k/8+.004,.99),two=True,flat=True)
def vers(x,y): return float(gs[np.argmin(np.hypot(*(GP+ORG-[x,y]).T))])
for x,y,sd,n,l in ((872790,6761110,-1,34,46),(872935,6761110,1,40,50),(874081,6759450,-1,36,40),(873757,6758925,1,55,60),(874620,6759165,1,30,50),(875185,6758975,-1,26,40)):
    s=vers(x,y);public(s-l/2,s+l/2,sd,n)
public(SD+8,SD+26,1,10);public(SA-20,SA+30,1,26);public(SA-20,SA+20,-1,16)
def camion(s,o,a=0.,t='lc-camion'):
    p=off(s,o);z=gz(*p) if not CP.contains(Point(p)) else ZS(s);A=ang(s)+a;u=np.array([math.cos(A),math.sin(A)]);n=np.array([-u[1],u[0]]);ch=f'S{int(s//160)}'
    P=lambda x,y,h:np.r_[p+u*x+n*y,z+h]
    for y,g in ((-1.,1),(1.,-1)): q=[P(-2.7*g,y,.0),P(2.7*g,y,.0),P(2.7*g,y,2.5),P(-2.7*g,y,2.5)];quad(t+'-cote_n.png',ch,*q,*(((0,0),(1,0),(1,1),(0,1)) if g>0 else ((1,0),(0,0),(0,1),(1,1))),two=True,flat=True)
    quad('lc-blanc.png',ch,P(-2.6,-1,2.45),P(1.5,-1,2.45),P(1.5,1,2.45),P(-2.6,1,2.45),flat=True);quad('lc-blanc.png',ch,P(-2.62,1,.4),P(-2.62,-1,.4),P(-2.62,-1,2.45),P(-2.62,1,2.45),two=True,flat=True)
    quad('lc-vitre.png',ch,P(1.5,-1,2.45),P(2.1,-1,1.35),P(2.1,1,1.35),P(1.5,1,2.45),two=True,flat=True);quad('lc-blanc.png',ch,P(2.1,-1,1.35),P(2.62,-1,1.1),P(2.62,1,1.1),P(2.1,1,1.35),two=True,flat=True);quad('lc-blanc.png',ch,P(2.64,-1,.35),P(2.64,1,.35),P(2.64,1,1.1),P(2.64,-1,1.1),two=True,flat=True)
camion(SA+318,-(lim(-1,SA+318)+3));camion(SA+12,lim(1,SA+12)+6.5,.3);camion(vers(872935,6761110)+14,-(lim(-1,vers(872935,6761110)+14)+3),1.2)
# --- ferme de Frenoy, bergerie, pylones : places lues sur la photo
def maison(x,y,l,w,h,a,mur='lc-mur.png'):
    c=loc(np.array([x,y])-ORG)[0];A=a-h0;z=gz(*c);box(c,A,l,w,z-1.5,h+1.5,mur,uw=8);u=np.r_[math.cos(A),math.sin(A),0];n=np.r_[-math.sin(A),math.cos(A),0];C=np.r_[c,z+h];f_=w*.32;ch=f'D{int(c[0]//300)}_{int(c[1]//300)}';e=.4
    a1,b1,a2,b2=C-u*(l/2+e)-n*(w/2+e),C+u*(l/2+e)-n*(w/2+e),C-u*(l/2+e)+n*(w/2+e),C+u*(l/2+e)+n*(w/2+e);t1,t2=C-u*(l/2+e)+UP*f_,C+u*(l/2+e)+UP*f_
    quad('lc-tuiles.png',ch,a1,b1,t2,t1,(0,0),(l/6,0),(l/6,w/9),(0,w/9),flat=True);quad('lc-tuiles.png',ch,b2,a2,t1,t2,(0,0),(l/6,0),(l/6,w/9),(0,w/9),flat=True)
    for s_ in (-1,1): g=C+u*s_*l/2;M.add(mur,ch,[g-n*w/2,g+n*w/2,g+UP*f_],[(0,1,2)],[(0,0),(1,0),(.5,.6)],True,True)
for v in ((872729,6760471,30,36,7,1.53),(872716,6760427,34,22,6,-.35),(872703,6760382,17,10,6,1.4),(872706,6760362,13,9,5,1.4),(873394,6759001,11,8,3.5,-.3),(873445,6758971,14,9,3.5,-.35)): maison(*v)
def pylone(x,y,a,h=32.):
    c=loc(np.array([x,y])-ORG)[0];z=gz(*c)-.5
    for r in (a-h0,a-h0+1.571): v=np.r_[math.cos(r),math.sin(r),0]*(9 if r==a-h0 else 4.5);p=np.r_[c,z];quad('lc-pylone_n.png',f'Y{int(c[0]//400)}',p-v,p+v,p+v+UP*h,p-v+UP*h,two=True,flat=True)
for x,y in ((872690,6761058),(872925,6761133),(873152,6761327),(872460,6760860)): pylone(x,y,-.9)
