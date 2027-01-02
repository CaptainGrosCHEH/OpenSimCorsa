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
  Debattement 270 mm et disques de 300 mm : maximum de la FIA sur terre (annexe J, article 262, Rally1 2024, pris comme repere).
  Ressorts 37 et 33 N/mm : 37 a 57 sur une R5 de pointe, le plus souple pour la terre (myfocusrs.blogspot.com, 2018) ; l'arriere est estime.
  Centre de gravite a 0,42 m du sol (0,37 sur asphalte) : 0,40 m sur une WRC (Croft-White, these, Cranfield, 2006, annexe C) ; estimation pour chaque version.
    Dans le fichier, GC height se compte depuis le bas de caisse : 0,24 + 0,18 et 0,26 + 0,11.
  Estime aussi : hauteur de caisse 180 mm (110 sur asphalte), amortisseurs, barres, pont plus court, pneus de 185 mm.
  Freins : disques de 300 mm et etriers a quatre pistons aux quatre roues (fiche DS3 WRC), pistons de 36 et 42 mm comme la Ford Focus WRC terre (catalogue Brembo
    Racing 2012). Pression 8900 kPa, 68 % devant, frein a main 5500 kPa : estimations, reglees au banc. Blocage vers 85-90 % de pedale freins chauds, 60-65 % du levier.
    Sur la route, ce frein a main ne bloque pas l'arriere : prendre la version asphalte.
  Adherence sur terre : la meme aux quatre roues (1), car une WRC a quatre pneus identiques.
  Differentiel arriere, verrouillage au lever de pied : 0,80, comme la version asphalte. Estimation.
  Barres 6 et 12 kN/m, plus fermes derriere : usage en rallye (focaljet.com, forum), valeurs estimees.
  Amortisseurs refaits le 2027-01-02 avec le pneu qui s'ecrase : regles au banc sur les bosses, et pour encaisser une chute de 0,6 m (calcul).
  Sur la terre, la version asphalte garde des pneus de route : il n'y a pas de pneu terre pour ses jantes de 18 pouces.

Aides, direction, freins, inertie (les deux versions) :
  Direction 12:1, 540 degres de butee a butee, donc 22,5 aux roues : Ford Fiesta RS WRC 2011 (crash.net). Celle de la DS3 WRC n'est pas publiee.
  Ni ABS, ni antipatinage, ni ESP : interdits (FIA, annexe J, article 262, paragraphe 20, Rally1 2024).
  Inertie en lacet 2250 kg.m2 : 2700 publies par Croft-White pour une WRC plus lourde et plus longue, ramenes a cette voiture : estimation.
  Frein a main de la version asphalte, 13000 kPa : bloque l'arriere en 0,1 a 0,25 s. Pressions de frein reglees au banc : estimation.

Valeurs publiees et valeurs estimees : liste en tete de contenu/outils/wrc.py.

Comme le modele d'origine : GPL v2 ou ulterieure, ou Licence Art Libre, http://artlibre.org
