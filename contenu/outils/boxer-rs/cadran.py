"""Image des instruments : combine, ecran central, etiquettes. Et leurs surfaces, les aiguilles, la place de chaque affichage."""
from habitacle import *
W=2048; ECH=W/(2*.232)                   # points par metre du combine
def px(dz,y): return (W/2+dz*ECH, (.830-y)*ECH*1.0084)
def dessin(path):
    k=2; img=Image.new('RGB',(W*k,W*k),(7,7,8)); d=ImageDraw.Draw(img); f=lambda t,p=F2:ImageFont.truetype(p,int(t*k)); p=lambda dz,y:tuple(q*k for q in px(dz,y)); m=ECH*k; blanc=(238,240,242); vert=(150,220,40); gris=(120,124,130)
    # fond du combine : fines rayures
    for i in range(0,int(.21*m),6): d.line([(0,i),(W*k,i)],fill=(9,9,11),width=2)
    def cad(dz,r,last,pas,petit,rouge,t,lab,fond=(13,13,15)):
        cx,cy=p(dz,.7275); R=r*m
        for q in range(50): e=q/50; rr=R*(1-e); d.ellipse((cx-rr,cy-rr,cx+rr,cy+rr),fill=tuple(int(a+e*15) for a in fond))
        for i in range(int(last/petit)+1):
            v=i*petit; a=math.radians(225-270*v/last); g=abs(v/pas-round(v/pas))<1e-6; col=(255,44,26) if rouge and v>=rouge else blanc; r0,r1=(.845 if g else .905)*R,.965*R; d.line([(cx+r0*math.cos(a),cy-r0*math.sin(a)),(cx+r1*math.cos(a),cy-r1*math.sin(a))],fill=col,width=int((7 if g else 3)*k))
            if g and lab: d.text((cx+.70*R*math.cos(a),cy-.70*R*math.sin(a)),str(lab(v)),font=f(t),anchor='mm',fill=col)
        return cx,cy,R
    cx,cy,R=cad(0,.0665,10000,1000,250,9000,50,lambda v:v//1000); d.arc((cx-R*.985,cy-R*.985,cx+R*.985,cy+R*.985),18,45,fill=(255,40,24),width=9*k)
    # la vitesse en chiffres est dans le compte-tours, comme sur la 992 : le volant cache les ecrans de cote
    d.rounded_rectangle((cx-.36*R,cy+.19*R,cx+.36*R,cy+.57*R),12*k,fill=(8,8,9),outline=(44,46,50),width=2*k); d.text((cx,cy+.66*R),'km/h',font=f(17),anchor='mm',fill=gris)
    d.rounded_rectangle((cx-.17*R,cy-.57*R,cx+.17*R,cy-.17*R),12*k,fill=(8,8,9),outline=(44,46,50),width=2*k)       # place du rapport : en haut, le moyeu du volant cache le bas
    # ecran de droite : vitesse, avec une aiguille reelle
    x0,y0=p(.1405-.0635,.7275+.0445); x1,y1=p(.1405+.0635,.7275-.0445); d.rounded_rectangle((x0,y0,x1,y1),50*k,fill=(6,8,10)); cx,cy,R=cad(.1405,.0425,350,50,10,0,33,lambda v:v,(9,12,15)); d.arc((cx-R*1.0,cy-R*1.0,cx+R*1.0,cy+R*1.0),135,45,fill=vert,width=4*k); d.text((cx,cy+.55*R),'km/h',font=f(20),anchor='mm',fill=gris)
    # ecran de gauche : en veille, reserve au jeu
    x0,y0=p(-.1405-.0635,.7275+.0445); x1,y1=p(-.1405+.0635,.7275-.0445); d.rounded_rectangle((x0,y0,x1,y1),50*k,fill=(6,8,10)); cx,cy=p(-.1405,.7275)
    for t,y in(('TOUR',.7655),('DERNIER',.7385),('MEILLEUR',.7115)): d.text(p(-.102,y),t,font=f(20),anchor='mm',fill=gris)
    for y in(.7445,.7175): d.line([p(-.128,y),p(-.082,y)],fill=(44,60,24),width=2*k)
    # ecran central
    X0,Y0,X1,Y1=[q*k for q in(0,1000,1240,1512)]; d.rectangle((X0,Y0,X1,Y1),fill=(6,8,10)); 
    for i in range(0,512*k,4): d.line([(X0,Y0+i),(X1,Y0+i)],fill=(6+int(5*i/1024),8+int(6*i/1024),10+int(8*i/1024)),width=4)
    # etiquettes de la console
    d.rectangle((1280*k,1000*k,W*k,1100*k),fill=(9,9,10))
    for i,t in enumerate(('BATT','IGN','POMPE','VENT','PHARES','PLUIE','START')): d.text(((1280+768*(i+.5)/7)*k,1050*k),t,font=f(27),anchor='mm',fill=(205,207,210))
    # plaque passager
    d.rectangle((0,1600*k,1000*k,1760*k),fill=(20,20,22)); d.text((500*k,1680*k),'BOXER RS',font=f(120,F1),anchor='mm',fill=(190,194,198)); d.rectangle((1100*k,1600*k,1200*k,1700*k),fill=(255,70,20)); d.rectangle((1300*k,1600*k,1400*k,1700*k),fill=(16,16,18))
    img.resize((W,W),Image.LANCZOS).save(path,optimize=True)
def surfaces(acc):
    def quad(name,P,uv,n=1):
        me=bpy.data.meshes.new('q'); me.from_pydata([B(p) for p in P],[],[tuple(range(len(P)))]); me.update(); u=me.uv_layers.new(name='uv'); 
        for l in me.loops: u.data[l.index].uv=(uv[l.vertex_index][0]/W,1-uv[l.vertex_index][1]/W)
        o=bpy.data.objects.new('q',me); bpy.context.collection.objects.link(o); acc.ajoute(o,name,'cadran.png',0)
    th=np.linspace(0,math.pi,41); ring=[(.217*abs(math.cos(t))**.5*math.copysign(1,math.cos(t)),.640+.174*abs(math.sin(t))**.5) for t in th]
    # vu du siege : z croissant va vers la droite ; sens des sommets vers le pilote
    P=[(CX(y),y,DZ+z) for z,y in ring]; quad('DASH_s_0',P,[px(z,y) for z,y in ring])
    an=math.radians(9); n=np.array([-math.cos(an),math.sin(an),0]); v=np.array([math.sin(an),math.cos(an),0]); c=np.array([.4785,.752,ZE])+n*.0068
    q=lambda a,b:c+[0,0,a]+v*b; quad('ECRAN_s_0',[q(-.134,-.053),q(.134,-.053),q(.134,.053),q(-.134,.053)],[(4,1508),(1236,1508),(1236,1004),(4,1004)])
    prof=PROF; 
    a,b=prof; o=a; nn,tt=b; g=o+nn*.0066-tt*.0365; quad('ETIQUETTES_s_0',[g+[0,0,-.0928]-tt*.006,g+[0,0,.0928]-tt*.006,g+[0,0,.0928]+tt*.006,g+[0,0,-.0928]+tt*.006],[(1282,1098),(2046,1098),(2046,1002),(1282,1002)])
    z0,z1=.42,.62; quad('PLAQUE_s_0',[(.5085,.712,z0),(.5085,.712,z1),(.5135,.742,z1),(.5135,.742,z0)],[(4,1758),(996,1758),(996,1602),(4,1602)])
def aiguille(path,l):
    m=('MATERIAL "aiguille" rgb 1 1 1 amb 1 1 1 emis 0.9 0.9 0.9 spec 0 0 0 shi 0 trans 0 ',); a=K.Acc(m)
    P=[(-.0016,.0022,-.006),(-.0016,-.0022,-.006),(-.0016,-.0008,l),(-.0016,.0008,l),(-.0006,.0030,-.006),(-.0006,-.0030,-.006),(-.0006,-.0012,l),(-.0006,.0012,l)]; F=[(0,1,2),(0,2,3),(0,3,7),(0,7,4),(1,6,2),(1,5,6),(2,6,7),(2,7,3),(0,4,5),(0,5,1)]
    def un(m,uv,n):
        o=K.poser('a',O.vers(m,(-1,0,.02)),mat('a',(.5,)*3),.5); o.data.uv_layers.new(name='uv'); [setattr(d,'uv',uv) for d in o.data.uv_layers.active.data]; a.ajoute(o,n,'cadran.png',0)
    un((np.array(P),np.array(F)),(1150/W,1-1650/W),'AIGUILLE_s_0'); un(O.tour([(.0085,-.0005),(.0085,-.0035),(.0070,-.0048),(0,-.0050)],(0,0,0),(1,0,0),28),(1350/W,1-1650/W),'MOYEU_s_0'); a.ecrit(path)
prof_=O.lisse([(.478,.592),(.445,.553),(.385,.497),(.30,.452),(.16,.430),(-.05,.420),(-.30,.424),(-.52,.44)],5); _t=np.gradient(prof_,axis=0); _t/=np.linalg.norm(_t,axis=1)[:,None]; _n=np.c_[_t[:,1],-_t[:,0]]
_i=lambda x,q:float(np.interp(-x,-prof_[:,0],q)); _a=np.array([_i(.392,_n[:,0]),_i(.392,_n[:,1]),0]); _a/=np.linalg.norm(_a); PROF=(np.array([.392,_i(.392,prof_[:,1]),0])+_a*.006,(_a,np.array([_a[1],-_a[0],0])))
