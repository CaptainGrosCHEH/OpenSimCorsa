#!/usr/bin/env python3
"""Fabrique la fiche de la Frelon WRC (voiture imaginaire, reglement WRC de 2011, reglage asphalte) et sa categorie.
Usage, depuis la racine du depot : python3 contenu/outils/wrc.py      Changer ce script, pas les .xml.

MESURE ou PUBLIE
  juwra.com, motorsport.nextgen-auto.com (dossier de presse 2010) : 1598 cm3, 82 x 75,5 mm, 300 ch a 6000 tr/min, 350 Nm a 3250, 3948 x 1820 mm, empattement 2461, voies 1618,
    boite sequentielle 6 rapports, differentiels mecaniques avant et arriere, disques 355 (asphalte) et 300 mm, jantes 8x18, reservoir 75 l, frein a main hydraulique.
  FIA, annexe J, article 255A (2012) : bride 33 mm, 2,5 bar absolus, 8500 tr/min au plus, 1200 kg, 1350 kg avec l'equipage (1360 des 2013), roue complete 650 mm au plus,
    ni ABS ni antipatinage, differentiels a glissement limite mecaniques.
  Volkswagen, dossier de presse de la Polo R WRC (meme reglement) : 0 a 100 en 3,9 s environ, 200 km/h environ selon les rapports.
ESTIME : rapports de boite, courbe entre les deux points publies, appui, repartition du poids, centre de gravite, suspension, adherence des pneus, direction.
"""
import re
src = open('contenu/outils/voitures.py', encoding='utf-8').read(); exec(src[src.index("BASE = "):src.index('\nbase = open(BASE')])
section_src = src[src.index('def section('):src.index('def lights') if 'def lights' in src else src.index('FAR = ')]; exec(section_src)

NOM, ID, CAT = 'Frelon WRC', 'wrc-frelon', 'WRC'
MASSE = 1360                       # avec l'equipage ; l'essence s'ajoute
AVANT = 0.56                       # part du poids a l'avant, estimation : moteur et boite en travers devant
RAPPORTS = (3.46, 2.58, 2.01, 1.62, 1.33, 1.10); PONT = 4.0      # 205 km/h a 7500 tr/min en 6e
COUPLE = ((0, 60), (1000, 130), (2000, 235), (2500, 295), (3250, 350), (4500, 356), (6000, 356), (6500, 328), (7000, 300), (7500, 272), (8000, 235), (8500, 190))
MU = 1.20, 1.38; APPUI = 0.20, 0.35     # total, part avant

c = Car(open(BASE, encoding='utf-8').read().replace('\r\n', '\n').replace('sc-cavallo-360', ID).replace('name="Cavallo 360"', 'name="%s"' % NOM))
c.text = section(c.text, 'data points', points(COUPLE), '\t\t')
for k, v in (('category', CAT), ('body length', 3.948), ('overall length', 3.948), ('body width', 1.82), ('overall width', 1.82), ('body height', 1.36), ('mass', MASSE), ('GC height', 0.26),
             ('front-rear weight repartition', AVANT), ('mass repartition coefficient', 0.85), ('fuel tank', 75)): c.set('Car', k, v)
c._attr('Car', 'initial fuel', lambda l: '\t\t<attnum name="initial fuel" unit="l" min="1.0" max="75.0" val="25.0"/>')
for k, v in (('Cx', 0.42), ('front area', 2.15), ('front Clift', APPUI[0] * APPUI[1]), ('rear Clift', APPUI[0] * (1 - APPUI[1]))): c.set('Aerodynamics', k, v)
c.set('Front Wing', 'xpos', 1.083); c.set('Rear Wing', 'xpos', -1.378)
for k, v in (('capacity', 1.6), ('cylinders', 4), ('shape', 'l'), ('position', 'front'), ('inertia', 0.06), ('revs maxi', 8500), ('revs limiter', 7800), ('tickover', 1500), ('turbo', 'true'),
             ('turbo rpm', 3250), ('turbo lag', 0.5), ('enable tcl', 0), ('brake coefficient', 0.05)): c.set('Engine', k, v)
# Turbo : la courbe de couple est celle de la pleine pression, le moteur en retire tant que la pression n'est pas la.
# Publie : 2,5 bar absolus et bride de 33 mm (FIA 255A), couple maximal des 3250 tr/min (juwra). Estime : temps de reponse, anti-lag (1 bar garde sur 1,5).
# Sans `turbo factor`, la part du couple due a la pression est la valeur physique : 1 - 1 / 2,5.
c.text = re.sub(r'[ \t]*<attnum name="turbo factor"[^>]*/>\r?\n', '', c.text)
for k, v in (('turbo pressure', 2.5), ('turbo restrictor', 33), ('anti-lag', 0.67)): c.add('Engine', '<attnum name="%s" val="%g"/>' % (k, v))
c.add('Drivetrain', '<attstr name="handbrake clutch" in="yes,no" val="yes"/>')
c.set('Sound', 'engine sample', 'frelon.wav'); c.set('Sound', 'engine model', '2.0 TSI EA888')
c.set('Gearbox', 'shift time', 0.08)
for i, r in enumerate(RAPPORTS, 1): c.set('Gearbox/gears/%d' % i, 'ratio', r); c.set('Gearbox/gears/%d' % i, 'efficiency', 0.97)
c.set('Gearbox/gears/r', 'ratio', -3.3)
c.set('Drivetrain', 'type', '4WD')


def pont(n, typ, couple, biais, roue_libre, ratio, rendement):
    return '''\t<section name="%s Differential">
\t\t<attstr name="type" in="SPOOL,FREE,LIMITED SLIP,1.5 WAY LSD" val="%s"/>
\t\t<attnum name="locking input torque" unit="N.m" min="50" max="1500" val="%s"/>
\t\t<attnum name="max slip bias" min="0.05" max="0.9" val="%s"/>
\t\t<attnum name="coast max slip bias" min="0.05" max="0.9" val="%s"/>
\t\t<attnum name="inertia" unit="kg.m2" val="0.0488"/>
\t\t<attnum name="ratio" %sval="%s"/>
\t\t<attnum name="efficiency" val="%s"/>
\t</section>''' % (n, typ, couple, biais, roue_libre, 'min="3.0" max="5.5" ' if n == 'Central' else '', ratio, rendement)


# Pas de differentiel central : l'avant et l'arriere tournent ensemble (SPOOL), et le frein a main debraye l'arriere (handbrake clutch).
# Au lever de pied et au frein, l'arriere se bloque plus que l'avant (0,80 et 0,10) : avec le lien rigide, la voiture reste plus stable. Estimation, reglee au banc.
# Le rapport de pont est lu au centre en 4 roues motrices.
c.text = section(c.text, 'Front Differential', pont('Front', '1.5 WAY LSD', 300, 0.55, 0.10, 1.0, 0.98) + '\n\n' + pont('Central', 'SPOOL', 300, 0.5, 0.5, PONT, 0.98))
c.text = section(c.text, 'Rear Differential', pont('Rear', '1.5 WAY LSD', 300, 0.65, 0.80, 1.0, 0.98))
# Aucune aide : annexe J, article 262 (Rally1, 2024), paragraphe 20 : ABS, antipatinage, ESP et boite automatisee interdits ; 255A (2012) de meme pour l'ABS et l'antipatinage
for k in ('enable abs', 'enable tcl', 'enable esp'): c.text, n = re.subn(r'(<attstr name="%s" in="yes,no" val=")yes' % k, r'\1no', c.text); assert n == 1, k
# Inertie. Mesure : WRC de 2006, 2700 kg.m2 en lacet, centre de gravite a 0,40 m de haut et 1,10 m de l'essieu avant (M. Croft-White, these, Cranfield 2006, tableau C.1).
# Estime : ramene a cette voiture, plus courte, en proportion de masse x distances aux deux essieux : 2250. Tangage : 0,92 fois le lacet.
c.add('Car', '<attnum name="yaw rotational inertia" unit="kg.m2" val="2250"/>'); c.add('Car', '<attnum name="pitch rotational inertia" unit="kg.m2" val="2070"/>')
# Direction de la Ford Fiesta RS WRC 2011 : 12:1, un tour et demi de butee a butee (fiche technique, crash.net), donc 22,5 degres aux roues. DS3 WRC : rapport non publie.
# Choix de Sebastien : 540 degres au volant
c.set('Steer', 'steer lock', 22.5); c.set('Steer', 'steering wheel rotation', 540)
c.set('Brake System', 'max pressure', 13500); c.set('Brake System', 'front-rear brake repartition', 0.70); c.set('Brake System', 'emergency brake pressure', 13000)      # bloque l'arriere sur route en 0,16 s a 60 km/h (9000 ne suffit pas) ; estimation, reglee au banc
c.set('Front Axle', 'xpos', 1.083); c.set('Rear Axle', 'xpos', -1.378)
c.set('Front Anti-Roll Bar', 'spring', 30); c.set('Rear Anti-Roll Bar', 'spring', 8)
for w in WHEELS:
    av = w.startswith('Front'); cote = -1 if 'Right' in w else 1; s = w + ' Wheel'
    for k, v in (('ypos', cote * 0.809), ('rim diameter', 18), ('tire width', 200), ('tire height-width ratio', 0.48), ('ride height', 110), ('toe', -cote * (-0.05 if av else 0.25)),
                 ('camber', -3.0 if av else -2.0), ('mu', MU[0] if av else MU[1]), ('inertia', 1.05), ('mass', 18.5), ('operating load', 3800 if av else 3000), ('optimal temperature', 75), ('wear', 1.4)): c.set(s, k, v)
    # Jantes de 18 pouces : pas de pneu terre possible. 0,82 : pneu de route contre pneu terre, table du moteur (0,62 / 0,76 et 0,46 / 0,56)
    c.add(s, '<attnum name="loose mu factor" val="0.82"/>')
    s = w + ' Suspension'
    for k, v in (('spring', 62 if av else 50), ('suspension course', 0.19), ('slow bump', 3.4 if av else 2.9), ('slow rebound', 6.4 if av else 5.4), ('fast bump', 1.9), ('fast rebound', 3.6)): c.set(s, k, v)
    c.set(w + ' Brake', 'disk diameter', 355 if av else 300); c.set(w + ' Brake', 'enable abs', 0)
for i, (lo, hi) in enumerate(((2.6, 4.2), (1.9, 3.2), (1.5, 2.5), (1.2, 2.0), (1.0, 1.7), (0.8, 1.4)), 1): c.range('Gearbox/gears/%d' % i, 'ratio', lo, hi)
for a in ('Front', 'Rear'): c.range(a + ' Anti-Roll Bar', 'spring', 0, 80)
for w in WHEELS:
    for k, lo, hi in (('ride height', 80, 180), ('toe', -1, 1), ('camber', -4.5, 0.5)): c.range(w + ' Wheel', k, lo, hi)
    c.range(w + ' Suspension', 'spring', 20, 140)
    for d in ('slow bump', 'slow rebound', 'fast bump', 'fast rebound'): c.range(w + ' Suspension', d, 0.5, 20)
import json
E = json.load(open('contenu/outils/frelon/equipement.json')); X, Y, Z, A = json.load(open('contenu/outils/frelon/volant.json'))
t = c.text.replace('\r', '')
for n in ('Speedometer Needle', 'Tachometer Needle'): t = re.sub(r'[ \t]*<section name="%s">.*?</section>\n\n?' % n, '', t, flags=re.S)      # afficheurs seulement
nb = lambda nom, L: '\n'.join(['\t\t<section name="%s">' % nom] + [l for i, q in enumerate(L, 1) for l in ['\t\t\t<section name="%d">' % i] + ['\t\t\t\t<%s name="%s" val="%s"/>' % (('attstr', k, v) if isinstance(v, str) else ('attnum', k, '%.5g' % v)) for k, v in q.items()] + ['\t\t\t</section>']] + ['\t\t</section>'])
t = section(t, 'Light', nb('Light', E['feux']), '\t\t')
t = re.sub(r'\t\t<section name="Wipers">\n.*?\n\t\t</section>\n\n?', '', t, flags=re.S); t = re.sub(r'\t<section name="Dashboard">\n.*?\n\t</section>\n\n?', '', t, flags=re.S)
t = t.replace('\t\t<section name="Steer Wheel">', nb('Wipers', E['balais']) + '\n\n\t\t<section name="Steer Wheel">', 1)
t = section(t, 'Ranges', nb('Ranges', [dict(threshold=30, car=ID + '.acc', wheels='yes'), dict(threshold=0, car=ID + '-loin.acc', wheels='yes')]), '\t\t')
t = t.replace('\t<section name="Driver">\n', '\t<section name="Dashboard">\n\t\t<attnum name="xpos" unit="m" val="0.05"/>\n\t\t<attnum name="ypos" unit="m" val="0.36"/>\n\t\t<attnum name="zpos" unit="m" val="1.03"/>\n\t\t<attnum name="pitch" val="2"/>\n\t\t<attnum name="fov" val="62"/>\n\t</section>\n\n\t<section name="Driver">\n', 1)
c.text = t
def place(sec, x, y, z):
    for k, v in zip(('xpos', 'ypos', 'zpos'), (x, y, z)): c.set(sec, k, v)
place('Driver', -0.42, 0.36, 0.955); place('Bonnet', 0.95, 0, 0.98); place('Graphic Objects/Steer Wheel', X, -Z, Y); c.set('Graphic Objects/Steer Wheel', 'angle', A); c.set('Graphic Objects', 'speedometer max value', 350)
c.text = re.sub(r'(<attstr name="driver" val="driver\w*\.acc"/>\s*<attnum name="xpos" val=")[^"]*("/>\s*<attnum name="ypos" val=")[^"]*("/>\s*<attnum name="zpos" val=")[^"]*', r'\g<1>-0.05\g<2>0.36\g<3>0.235', c.text)
c.add('Graphic Objects', '<attstr name="3d wheel" val="roue-fr"/>')
for e, n in (('front', 'av'), ('rear', 'ar')): c.add('Graphic Objects', '<attstr name="%s brake disc 3d" val="disque-%s.acc"/>' % (e, n)); c.add('Graphic Objects', '<attstr name="%s brake caliper 3d" val="etrier-%s.acc"/>' % (e, n))
import os
os.makedirs('contenu/cars/models/' + ID, exist_ok=True)
write(c, 'contenu/cars/models/%s/%s.xml' % (ID, ID))

# ---- version terre : une variante (contenu/variantes/) qui reprend le modele de la version asphalte ; ne change que ce qui suit
# PUBLIE : jantes 7x15, disques de 300 mm, amortisseurs a quatre reglages (dossier de presse 2010) ; roue complete 650 mm au plus (FIA 255A).
# 270 mm de debattement et 300 mm de disque au plus sur terre : annexe J, article 262 (Rally1, 2024), paragraphes 700 et 803, repris comme repere.
# Ressorts : 37 a 57 N/mm sur une R5 de pointe, le plus souple pour la terre (myfocusrs.blogspot.com, 2018). Centre de gravite : 0,40 m mesure sur une WRC (Croft-White, 2006).
# `GC height` se compte depuis le bas de caisse : le jeu ajoute `ride height`. 0,24 + 0,18 = 0,42 m du sol ; asphalte 0,26 + 0,11 = 0,37 m.
# ESTIME : centre de gravite a 0,42 m (caisse plus haute que sur asphalte), ressort arriere, barres, hauteur, pont, pneus, amortisseurs.
# Amortisseurs, avec le pneu qui s'ecrase (banc, essai u, et speciale Lannes - Champigny) : detente plus douce qu'avant, la charge des roues varie moins ;
# compression rapide plus ferme, pour encaisser une chute de 0,6 m sans talonner (calcul d'un quart de voiture). Ressorts de 30 a 45 N/mm et barres : presque sans effet.
# Differentiel arriere au lever de pied : de 0,2 a 0,8, l'appel-contre-appel ne change que de 1 a 2 degres (banc, essai c) ; 0,6 garde.
IDT = ID + '-terre'; PONT_TERRE = 4.3
c.text = c.text.replace(ID, IDT).replace('name="%s"' % NOM, 'name="%s Terre"' % NOM)
c.set('Car', 'category', CAT + '-Terre')      # a part : sinon le jeu mele les deux versions parmi les adversaires
# Chasse au sol : 27 mm, soit 5 degres sur un rayon de 0,31 m sous charge. Voitures de course 3 a 6 degres (ds3wrc.over-blog.com), C3 de route 3,95. Terre seulement. ESTIMATION
c.add('Steer', '<attnum name="mechanical trail" unit="mm" val="27"/>')
c.set('Car', 'GC height', 0.24); c.set('Central Differential', 'ratio', PONT_TERRE)
# PUBLIE : disques de 300 mm et etriers a quatre pistons aux quatre roues (fiche de la DS3 WRC ; C3 WRC) ; pistons de 36 et 42 mm sur la Ford Focus WRC terre
# (catalogue Brembo Racing 2012), soit 48,1 cm2 par etrier. L'etrier AP Racing CP6840, fait pour les WRC et S2000, a 45,9 cm2.
# ESTIME : aucune pression de freinage de WRC trouvee. 8900 kPa au plus : blocage vers 85 % de pedale, freins chauds, de 80 a 150 km/h (banc, essai b).
# Repartition 68 % devant : la charge sur l'avant en freinant a 0,7 g (calcul, 67 a 68 %). Frein a main : blocage de l'arriere vers 60 a 65 % du levier sur terre
# (banc, essai m). A fond, il ne bloque plus l'arriere sur route : il faudrait le double de pression
c.set('Brake System', 'max pressure', 8900); c.set('Brake System', 'front-rear brake repartition', 0.68); c.set('Brake System', 'emergency brake pressure', 5500)
c.set('Front Differential', 'coast max slip bias', 0.15); c.set('Rear Differential', 'coast max slip bias', 0.60)
# Barres : l'arriere plus ferme que l'avant aide a tourner (usage en rallye, focaljet.com, forum) ; valeurs estimees. Petit effet au banc
c.set('Front Anti-Roll Bar', 'spring', 6); c.set('Rear Anti-Roll Bar', 'spring', 12)
for w in WHEELS:
    av = w.startswith('Front'); cote = -1 if 'Right' in w else 1; s = w + ' Wheel'
    for k, v in (('rim diameter', 15), ('tire width', 185), ('tire height-width ratio', 0.727), ('camber', -1.5 if av else -1.0), ('mass', 20), ('inertia', 1.15), ('wear', 0.9)): c.set(s, k, v)
    # Les quatre pneus sont identiques sur la vraie : 1 partout serait juste, mais l'arriere part trop vite en freinant dans un virage. 0,98 et 1,02 : ESTIMATION,
    # reglee au banc avec le moteur (essais i et r). Avant le 2027-01-02, 0,96 et 1,04 : ca sous-virait trop
    c.set(s, 'loose mu factor', 0.98 if av else 1.02)
    c.range(s, 'ride height', 120, 220); c.set(s, 'ride height', 180); c.range(w + ' Suspension', 'spring', 15, 80)
    s = w + ' Suspension'
    for k, v in (('spring', 37 if av else 33), ('suspension course', 0.27), ('slow bump', 3.2 if av else 2.8), ('slow rebound', 4.3 if av else 3.8), ('fast bump', 3.3 if av else 2.9), ('fast rebound', 2.7 if av else 2.4)): c.set(s, k, v)
    c.set(w + ' Brake', 'disk diameter', 300); c.set(w + ' Brake', 'piston area', 48.1)
c.text = c.text.replace('val="roue-fr"', 'val="roue-te"')
os.makedirs('contenu/variantes/' + IDT, exist_ok=True); write(c, 'contenu/variantes/%s/%s.xml' % (IDT, IDT))
open('contenu/variantes/%s/base.txt' % IDT, 'w', newline='\n').write(ID + '\n')

# Categorie : limites larges du jeu, sans aucune aide electronique
k = open('contenu/cars/categories/Supercars-RS.xml', encoding='utf-8').read().replace('Supercars-RS', CAT)
for a in ('abs', 'tcl', 'esp'): k = re.sub(r'(name="enable %s" in="yes,no" val=")yes' % a, r'\1no', k)
# 1.5 WAY LSD : absent des autres categories. Un type hors de la liste est remplace sans rien dire par celui de la categorie (NONE : l'avant ne pousse plus)
for n, v in (('Front', '1.5 WAY LSD'), ('Central', 'SPOOL'), ('Rear', '1.5 WAY LSD')):
    k, q = re.subn(r'(<section name="%s Differential">.*?<attstr name="type" in=")[^"]*(" val=")[^"]*' % n, r'\1SPOOL,FREE,LIMITED SLIP,VISCOUS COUPLER,1.5 WAY LSD\g<2>%s' % v, k, count=1, flags=re.S); assert q == 1
open('contenu/cars/categories/%s.xml' % CAT, 'w', encoding='utf-8', newline='\n').write(k)
open('contenu/cars/categories/%s-Terre.xml' % CAT, 'w', encoding='utf-8', newline='\n').write(k.replace(CAT, CAT + '-Terre'))
print(ID, 'et', IDT, 'ecrites')
