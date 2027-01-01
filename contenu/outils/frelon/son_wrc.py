"""Ecrit son.xml de la Frelon WRC, depuis la racine du depot.  Point de depart : "2.0 TSI EA888" et "Rally Five-cylinder" (firing-order, licence MIT).
Publie : 1598 cm3, 82 x 75,5 mm, bride 33 mm, 2,5 bar absolus au plus, 8500 tr/min au plus, catalyseur obligatoire, boite a pignons droits. Le reste est estime."""
import re
M='contenu/cars/models/'; s=open(M+'sc-boxer-rs/son.xml',encoding='utf-8').read(); s=re.sub(r'<!--.*?-->\n?','',s,flags=re.S)
V=dict(name='Frelon WRC',blown='turbo',bov='none',litres=1.598,boreStroke=1.0861,compression=10.5,rodRatio=1.8,idle=1500,redline=7800,inertia=.06,breath=.85,evo=118,evc=386,ivo=336,ivc=592,burnVar=.045,headerDia=.040,steep=1.2,exNoise=1.15,
    plenum=5,runnerLen=.20,ductLen=.60,boostBar=1.5,spool=.55,whistle=1.9,turboHiss=1.4,crackle=1.0,brakeCrackle=1.4,catalyst=.5,inLevel=.42,mechLevel=.30,gearWhine=1.5,dryClutch=.35,mass=1360,vmax=216,spread=3.15,shiftTime=.05,grip=1.25,gears=6,startLoud=1.6,startHiss=.15,hissBack=5,startFlare=.6)
for k,v in V.items():
    s,n=re.subn(r'(name="%s"[^>]*val=")[^"]*'%k,lambda m:m[1]+str(v),s,count=1); assert n,k
T='\t\t\t'
def bloc(nom,L): return '\t\t<section name="%s">\n'%nom+''.join(T+'<section name="%d">\n'%i+''.join(T+'\t<attnum name="%s" val="%s"/>\n'%q for q in l)+T+'</section>\n' for i,l in enumerate(L,1))+'\t\t</section>'
cyl=bloc('Cylinders',[(('fireDeg',d),('bank',0),('headerLen',l),('header',-1)) for d,l in((0,.30),(180,.27),(360,.30),(540,.27))])
ex=bloc('Exhaust',[tuple(zip(('len','dia','lossHz','gain'),q)) for q in((.15,.050,4200,.86),(1.75,.070,8500,.97),(.40,.120,5200,.95),(.55,.070,10000,.98))])
for nom,b in(('Cylinders',cyl),('Exhaust',ex)): i=s.index('\t\t<section name="%s">'%nom); j=s.index('\n\t\t</section>',i)+len('\n\t\t</section>'); s=s[:i]+b+s[j:]
i=s.index('\t<section name="Muffler">'); s=s[:i]+'''	<!-- Silencieux : presque droit ; la FIA limite le bruit des WRC et impose un catalyseur. Moteur devant -->
	<section name="Muffler">
		<attstr name="kind" in="street,sport,race,none" val="race"/>
		<attstr name="engine place" in="front,middle,rear" val="front"/>
	</section>

	<!-- Anti-lag : claquements et flammes au lever de pied -->
	<section name="Afterfire">
		<attstr name="kind" in="street,sport,race" val="race"/>
	</section>

	<!-- Coque nue, sans isolant, vitres en plastique : la paroi n'arrete que les aigus. Estimation. Resonance : 343 / (2 x 2,1 m), estimation -->
	<section name="Cabin">
		<attnum name="wall" val="1100"/>
		<attnum name="resonance" val="82"/>
	</section>

</params>
'''
s=s.replace('<!DOCTYPE','<!-- Son de la Frelon WRC : quatre cylindres 1.6 turbo bride. Fabrique par contenu/outils/frelon/son_wrc.py ; publie : cotes, bride, regime. Estime : tubulures, niveaux, sifflement, pignons -->\n<!DOCTYPE',1)
open(M+'wrc-frelon/son.xml','w',encoding='utf-8',newline='\n').write(s); print('son.xml')
