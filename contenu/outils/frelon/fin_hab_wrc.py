"""Peint la lumiere dans l'image de l'habitacle, pose les ecrans, ecrit hab.pkl et cockpit.xml.  fin_hab_wrc.py <sortie> [exposition]"""
from habitacle_wrc import *
from PIL import Image,ImageDraw,ImageFont
import cv2
OUT=sys.argv[1]; EXP=float(sys.argv[2]) if len(sys.argv)>2 else 2.6; F2='/usr/share/fonts/opentype/inter/InterDisplay-ExtraBold.otf'; W=1024; PX=4400      # points par metre d'ecran
CAD=dict(pilote=(0,0,.184,.100),rapport=(0,460,.140,.042),copilote=(0,660,.158,.076))      # coin dans l'image, taille vue
def repere(n): c,l,h,an=AFF[n]; a=math.radians(an); return np.array(c),np.array([-math.cos(a),math.sin(a),0]),np.array([math.sin(a),math.cos(a),0])
TURBO=''      # manometre de pression : nom du signal a mettre ici quand le moteur l'aura (contenu/REPONSES.md) ; la place est libre sous la vitesse
def dessin():
    k=2; im=Image.new('RGB',(W*k,W*k),(6,7,8)); d=ImageDraw.Draw(im); nu=Image.new('RGB',(W*k,W*k)); dn=ImageDraw.Draw(nu); gris,bl,am=(128,132,138),(232,234,236),(236,150,20)
    def p(n,a,b): X,Y,l,h=CAD[n]; return (X+(a+l/2)*PX)*k,(Y+(h/2-b)*PX)*k
    def t(n,a,b,s,h,c=gris): f=ImageFont.truetype(F2,int(h*PX*k)); [q.text(p(n,a,b),s,font=f,anchor='mm',fill=c) for q in(d,dn)]
    def li(n,a,b,c,e,co=(52,55,60),w=2): [q.line([p(n,a,b),p(n,c,e)],fill=co,width=w*k) for q in(d,dn)]
    for n,(X,Y,l,h) in CAD.items(): d.rounded_rectangle((X*k,Y*k,(X+l*PX)*k-1,(Y+h*PX)*k-1),14*k,fill=(7,9,11))
    for i in range(0,9): a=-.084+.168*i/8.5; t('pilote',a,.0300,str(i),.0070,(255,70,40) if i>=7 else bl)
    li('pilote',-.088,.0235,.088,.0235); li('pilote',-.022,.0200,-.022,-.046); li('pilote',.034,.0200,.034,-.046)
    t('pilote',-.056,-.0215,'km/h',.0060); t('pilote',-.056,-.0315,'TURBO bar',.0050) if TURBO else None; [t('pilote',-.001,y,s,.0050) for y,s in((.0165,'EAU °C'),(-.0050,'HUILE °C'),(-.0265,'ESSENCE L'))]; [t('pilote',.063,y,s,.0050) for y,s in((.0165,'TEMPS'),(-.0050,'MEILLEUR'),(-.0265,'TOUR'))]
    t('copilote',-.040,.030,'TEMPS',.0060,am); t('copilote',.040,.030,'DERNIER',.0060,am); t('copilote',-.040,-.008,'TOUR',.0060,am); t('copilote',.040,-.008,'km/h',.0060,am); li('copilote',0,.034,0,-.034); li('copilote',-.074,-.001,.074,-.001)
    im.resize((W,W),Image.LANCZOS).save(OUT+'cadran.png',optimize=True); Image.fromarray((np.asarray(nu.resize((W,W),Image.LANCZOS)).astype('f4')*.85).astype('uint8')).save(OUT+'cadran-nuit.png',optimize=True)
def surfaces(acc):
    for i,(n,(X,Y,l,h)) in enumerate(CAD.items()):
        c,nn,v=repere(n); o=c+nn*.0012; P=[o+np.array([0,0,a*l/2])+v*b*h/2 for a,b in((-1,-1),(1,-1),(1,1),(-1,1))]; me=bpy.data.meshes.new('q'); me.from_pydata([B(p) for p in P],[],[(0,1,2,3)]); me.update(); u=me.uv_layers.new(name='uv')
        for lo in me.loops: a,b=((0,1),(1,1),(1,0),(0,0))[lo.vertex_index]; u.data[lo.index].uv=((X+a*l*PX)/W,1-(Y+b*h*PX)/W)
        q=bpy.data.objects.new('q',me); bpy.context.collection.objects.link(q); acc.ajoute(q,'ECRAN_s_%d'%i,'cadran.png',0)
def copilote(acc,n):
    """le pilote du jeu, affine, avec son image, a la place de droite"""
    from corps import lire
    for i,(nom,t,v,f,u) in enumerate(lire(os.environ['DEPOT']+'/contenu/cars/models/sc-boxer-rs/driver.acc')):
        if not len(f): continue
        V,T,U=LI.raffiner(*LI.souder(v,np.array(f),np.array(u).reshape(-1,3,2)),n=n,lisse=0)[:3]; o=K.poser('cop',(V+[-.05,.235,DZ],T),mat('cop',(.5,)*3),.9); o.data.uv_layers.new(name='uv').data.foreach_set('uv',np.asarray(U,float).ravel()); acc.ajoute(o,'COPILOTE_s_%d'%i,'driver-wrc-frelon.png',0)
def instruments():
    L=[]; f=lambda x:'%.5g'%x
    def d(nom,ec,a,b,e=.0028,**k): c,n,v=repere(ec); q=c+n*e+v*b; L.append((nom,dict(k,xpos=q[0],ypos=-(q[2]+a),zpos=q[1],angle=AFF[ec][3])))
    d('Rapport engage, sur la planche','rapport',0,-.0045,type='gear',width=.030,height=.030,color='#ffb020'); d('Diodes de changement de rapport','rapport',0,.0165,type='shift lights',width=.128,height=.0070,count=10)
    for (s,n),a in zip((('handbrake','frein a main'),('engine','moteur'),('oil temperature','huile'),('water temperature','eau'),('fuel','essence'),('lights','feux')),(-.060,-.043,-.026,.026,.043,.060)): d('Voyant : '+n,'rapport',a,-.0045,type='lamp',signal=s,width=.0125)
    d('Regime','pilote',.0045,.0405,type='bar',signal='rpm',min=0,max=8500,warning=7300,width=.1735,height=.0095); d('Vitesse','pilote',-.056,.001,type='speed',width=.062,height=.034,color='#f4f6f8')
    if TURBO: d('Pression du turbo','pilote',-.056,-.0410,type='bar',signal=TURBO,min=0,max=1.5,width=.060,height=.0070)
    for n,s,a,b,c in(('Eau','water temperature',.006,.0070,'#f4f6f8'),('Huile','oil temperature',.006,-.0145,'#f4f6f8'),('Essence','fuel',.006,-.0365,'#f4f6f8'),('Temps','lap time',.063,.0070,'#ffb020'),('Meilleur tour','best lap',.063,-.0145,'#f4f6f8'),('Tour','lap',.063,-.0365,'#f4f6f8')): d(n,'pilote',a,b,type='text',signal=s,width=.048,height=.0100,color=c)
    for n,s,a,b in(('Copilote : temps','lap time',-.040,.0130),('Copilote : dernier tour','last lap',.040,.0130),('Copilote : tour','lap',-.040,-.0240),('Copilote : vitesse','speed',.040,-.0240)): d(n,'copilote',a,b,type='text',signal=s,width=.066,height=.0140,color='#ffb020')
    o=['<?xml version="1.0" encoding="UTF-8"?>','<!-- Instruments de la Frelon WRC. Explications : habillage/COCKPIT.md. Fabrique par contenu/outils/frelon/fin_hab_wrc.py -->','<!DOCTYPE params SYSTEM "../../../params.dtd">','<!-- Manometre du turbo : sa place est libre sous la vitesse (ecran du pilote). Il attend le nom du signal. -->','<params name="Cockpit" type="template">','\t<section name="Cockpit Displays">']
    for i,(nom,k) in enumerate(L,1): o+=['\t\t<!-- %s -->'%nom,'\t\t<section name="%d">'%i]+['\t\t\t<%s name="%s" val="%s"/>'%('attstr' if isinstance(v,str) else 'attnum',q,v if isinstance(v,str) else f(v)) for q,v in k.items()]+['\t\t</section>']
    open(OUT+'cockpit.xml','w',newline='\n').write('\n'.join(o+['\t</section>','</params>',''])); print(len(L),'instruments')
if __name__=='__main__':
    bpy.ops.wm.open_mainfile(filepath=os.path.abspath('habitacle.blend')); h=bpy.data.objects['HABITACLE']; L=np.load('lum.npy'); c=np.load('coul.npy').astype('f4'); n=c.shape[0]
    g=np.log(np.clip(L[...,:3],1e-3,50)).astype('f4'); g=cv2.bilateralFilter(cv2.medianBlur(g,5),9,.7,3.5); g=np.exp(cv2.resize(g,(n,n),interpolation=cv2.INTER_CUBIC)); print('lumiere moyenne',np.median(g[g>.002])); v=c*g*EXP; v=v/(1+.35*v); im=(K.srgb(v)*255).astype('uint8'); Image.fromarray(im).resize((2048,2048),Image.BOX).save(OUT+'habitacle.png',optimize=True)
    acc=K.Acc(); noms=[m.name[2:].split('.')[0] for m in h.data.materials]; vif={'carbone','metal','metal_noir','rouge_laque','arceau','jaune','verre_noir','blanc','alu'}
    acc.ajoute(h,'HABITACLE_s_0','habitacle.png',0,garde=[i for i,q in enumerate(noms) if q not in vif]); acc.ajoute(h,'HABITACLE_s_1','habitacle.png',1,garde=[i for i,q in enumerate(noms) if q in vif]); dessin(); surfaces(acc); instruments(); copilote(acc,2)
    V_,T_=pickle.load(open('glace.pkl','rb')); lo,hi=V_.min(0),V_.max(0); o=K.poser('gl',(V_,T_),mat('gl',(.5,)*3),3); u=(V_[:,[2,1]]-lo[[2,1]])/(hi-lo)[[2,1]]; o.data.uv_layers.new(name='uv').data.foreach_set('uv',u[[l.vertex_index for l in o.data.loops]].ravel()); acc.ajoute(o,'retro-centre','retro.png',1)
    print('triangles',acc.n); K.alleger(h,.10,False); a2=K.Acc(); a2.ajoute(h,'HABITACLE_s_0','habitacle.png',0); copilote(a2,1); pickle.dump(dict(pres=acc.o,loin=a2.o),open('hab.pkl','wb')); print('loin',a2.n)
