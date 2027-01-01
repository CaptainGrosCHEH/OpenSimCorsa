"""cockpit.xml : les instruments que le jeu dessine et anime. Axes du jeu : y vers la gauche."""
import sys,math
CX=lambda y:.4400+(y-.640)*.13; DZ=-.2924; ZE=.100; L=[]
def d(nom,**k): L.append((nom,k))
def sur(dz,y,av=.0012): return dict(xpos=CX(y)-av,ypos=-(DZ+dz),zpos=y,angle=7.4)
d('Rapport engage, dans le compte-tours',type='gear',**sur(0,.7521,.0014),width=.020,height=.021,color='#ff5a24')
d('Vitesse en chiffres, dans le compte-tours',type='speed',**sur(0,.7022,.0014),width=.045,height=.021,color='#f4f6f8')
d('Tour en cours',type='text',signal='lap time',**sur(-.102,.7555),width=.048,height=.0105,color='#96dc28')
d('Dernier tour',type='text',signal='last lap',**sur(-.102,.7285),width=.048,height=.0105,color='#f4f6f8')
d('Meilleur tour',type='text',signal='best lap',**sur(-.102,.7015),width=.048,height=.0105,color='#f4f6f8')
d('Diodes de changement de rapport',**{'type':'shift lights'},**sur(0,.8045,.0068),width=.135,height=.0080,count=10)
for (s,n),dz in zip((('handbrake','Frein a main'),('abs','ABS'),('tcs','Antipatinage'),('engine','Moteur'),('oil temperature','Huile'),('water temperature','Eau'),('fuel','Essence'),('lights','Feux'),('limiter','Limiteur'),('aero','Aileron ouvert')),(-.166,-.145,-.124,-.103,-.082,.082,.103,.124,.145,.166)):
    d('Voyant : '+n,type='lamp',signal=s,**sur(dz,.6655),width=.0165)
an=math.radians(9); n=(-math.cos(an),math.sin(an)); d('Ecran central : pneus, freins, essence, tours',type='screen',xpos=.4785+n[0]*.0080,ypos=-ZE,zpos=.752+n[1]*.0080,width=.266,height=.105,angle=9,background='#05070af8')
h=math.hypot(.93,.37); 
for s,z,a,b,n,nb,w in(('oil temperature',-1,50,170,'Jauge d huile',7,None),('water temperature',0,50,130,'Jauge d eau',9,None),('fuel',1,0,64,'Jauge d essence',9,6)):
    k=dict(type='gauge',signal=s,xpos=.600-.93/h*.0042,ypos=-(ZE+z*.082),zpos=.829+.37/h*.0042,width=.0585,angle=round(math.degrees(math.atan2(.37,.93)),1),min=a,max=b,count=nb); 
    if w: k['warning']=w
    d(n,**k)
o=['<?xml version="1.0" encoding="UTF-8"?>','<!-- Instruments du cockpit de la Boxer RS. Explications : habillage/COCKPIT.md -->','<!DOCTYPE params SYSTEM "../../../params.dtd">','<params name="Cockpit" type="template">','\t<section name="Cockpit Displays">']
for i,(nom,k) in enumerate(L,1):
    o+=['\t\t<!-- %s -->'%nom,'\t\t<section name="%d">'%i]+['\t\t\t<%s name="%s" val="%s"/>'%('attstr' if isinstance(v,str) else 'attnum',q,v if isinstance(v,str) else '%.5g'%v) for q,v in k.items()]+['\t\t</section>']
open(sys.argv[1],'w').write('\n'.join(o+['\t</section>','</params>',''])); print(len(L),'instruments')
