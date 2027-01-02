Frelon WRC : voiture de rallye au reglement WRC de 2011 (1.6 turbo, quatre roues motrices), reglage asphalte. Voiture imaginaire,
sans lien avec un constructeur.

Carrosserie, coque interieure : d'apres la "RS2 FAI Dot" (rs2-fai-dot) de Speed Dreams
  Copyright (C) Xavier Bertaux (modele 3D)
  Origine : https://github.com/harlowja/speed-dreams-2 , data/cars/models/rs2-fai-dot
Pilote, copilote et ombre : "Cavallo 360" de Speed Dreams, voir son readme.txt.
Reglages (.xml) : d'apres celui de la Cavallo 360, licence GPL v2 ou ulterieure.

Modifications et creations pour OpenSimRacing, 2027 (contenu/outils/frelon/ et contenu/outils/wrc.py) : carrosserie remise aux cotes et lissee,
phares, feux, aileron, lame, ouies, diffuseur, roues, freins, habitacle, arceau, sieges, instruments, peintures, physique.
Son (son.xml) : moteur firing-order, licence MIT. Lettres : police Inter, licence SIL OFL 1.1.

Turbo, d'apres les vraies WRC de 2011 (reglages : section Engine de wrc-frelon.xml) :
  Pression : 2,5 bar absolus au plus, soit 1,5 bar au manometre (FIA, annexe J, article 255A, 2012 ; en.wikipedia.org/wiki/World_Rally_Car).
  Bride : 33 mm (juwra.com/rules_2011.html ; FIA). Elle plafonne le debit d'air : plus de puissance au-dela de 6000 tr/min environ.
  Turbo : le meme Garrett pour tous, environ 150 000 tr/min (redbull.com, turbocharging-world-rally-championship).
  Pleine pression : le couple annonce est au maximum des 3250 tr/min (juwra.com). Debut de la montee, vers 2000 tr/min : estimation.
  Couple : 350 Nm publies ; 400 Nm environ vers 4500 tr/min pour les 1.6 de ce reglement (iol.co.za, 2017, meme pression). Courbe ecrite a pleine pression.
  Anti-lag : present sur les WRC, de l'air va droit a l'echappement (fr/en.wikipedia.org, Antilag_system). Pression gardee pied leve :
    "jusqu'a la pleine pression" selon Fast Ford (pressreader.com, 2014) ; 1 bar retenu sur 1,5 (anti-lag 0.67), estimation.
  Temps de reponse : environ 1 s sans anti-lag (thedrive.com), turbo lag 0.5 dans le jeu : estimation.
  Soupape de decharge : aucune dans son.xml (bov = none), l'anti-lag en tient lieu ; a revoir si une source dit le contraire.

Version terre : variante "wrc-frelon-terre" (contenu/variantes/), categorie WRC-Terre.
  Publie : jantes 7x15, disques de 300 mm, amortisseurs a quatre reglages (dossier de presse) ; roue de 650 mm au plus (FIA).
  Estime : debattement 270 mm, ressorts 30 et 26 N/mm, hauteur de caisse 180 mm (110 sur asphalte), pont plus court, pneus de 185 mm.
    Reperes : 210 a 220 mm de debattement sur d'anciennes WRC, 26 N/mm sur une S2000 d'usine (forum specialstage.com, peu sur).
  Sur la terre, la version asphalte garde des pneus de route : il n'y a pas de pneu terre pour ses jantes de 18 pouces.

Valeurs publiees et valeurs estimees : liste en tete de contenu/outils/wrc.py.

Comme le modele d'origine : GPL v2 ou ulterieure, ou Licence Art Libre, http://artlibre.org
