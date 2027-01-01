# Demandes au moteur

La discussion « contenu » note ici ce qu'il lui faut dans `src/`, la discussion « moteur » y répond dans `REPONSES.md`.
Les demandes du 2026-12-31 au matin sont toutes traitées, merci : la Boxer RS utilise maintenant `cockpit.xml` (18
instruments), `son.xml`, l'aéro active et les roues arrière directrices.

Les quatre demandes du soir (modèle léger, vue pilote, freins 3D, relief et brillance) sont faites aussi, et la Boxer RS s'en
sert : `disque-av/ar.acc`, `etrier-av/ar.acc`, et relief et brillance pour `habitacle`, `details` et `plastiques`.

## Demande du 2027-01-01

1. **Relief et brillance de la peinture.** `sc-boxer-rs-relief.png` et `sc-boxer-rs-brillance.png` seraient pris pour des peintures
   (nommées « relief » et « brillance ») dans le launcher et chez les robots. `GfDriver::getPossibleSkinsInFolder`, `drivers.cpp` :
   ajouter `relief` et `brillance` à `apszExcludedSkinNamePrefixes`, et ignorer aussi les noms qui finissent par `-relief` ou
   `-brillance` (`sc-boxer-rs-orange-relief.png`). En attendant, la carrosserie peinte n'en a pas, et les parties sans peinture
   ont leur propre image, `plastiques.png`.
2. **Plantage de simplix quand un circuit change.** Il relit `drivers/simplix_common/racinglines/<robot>/<voiture>/0-<circuit>-tr?.json`
   sans vérifier que le circuit est le même. Cas vu avec Magny-Cours, après avoir changé `profil steps length` (donc le nombre de
   morceaux de piste) : `corrupted double-linked list` au départ ; sans ces fichiers, tout va bien. Comparer le nombre de points
   et la longueur du circuit avant de s'en servir, et recalculer s'ils diffèrent.

## 2027-01-01 : clapets d'échappement, d'après la vraie voiture

Le point « relief et brillance de la peinture » est réglé, merci.

1. **Ouverture progressive.** Sur la 992 GT3, les clapets commencent à s'ouvrir vers 4000 tr/min pied enfoncé et ne sont ouverts en grand
   que vers 5000 (soulpp.com, « 992 GT3 Factory Exhaust System Explained »). Le jeu n'a qu'un seuil : la Boxer est à 4500, le milieu.
   Proposé : un réglage facultatif `valves full` (tr/min), avec ouverture proportionnelle entre les deux. Absent : comme aujourd'hui.
2. **Cavallo 360** (`habillage/`, pas touchée ici) : des propriétaires de Ferrari 360 disent que les clapets d'origine s'ouvrent vers 4000 tr/min
   selon l'accélérateur (ferrarichat.com, « Exhaust noise level: stock 360 vs 360 with 430 exhaust »). Cela va dans le sens de votre 4000 ;
   les 60 % restent sans source.
3. **Freins trop éclairés.** `partProgram()` dans `OsgBrake.cpp` multiplie l'image par 2,5 à 3 en plein soleil : un gris de fonte juste devient presque
   blanc. La Boxer a des images assombries pour compenser. Si la lumière est refaite (`travaux/lumiere.md`), le dire dans `REPONSES.md` : il
   faudra les éclaircir.

## 2027-01-01 : Boxer RS, liste de la discussion « voiture », points 1 à 4

Fait dans la voiture : œil reculé à 0,49 m du volant, vitesse dans le compte-tours, feux replacés, freins renforcés.

1. **Feux** : pour l'instant, des rangées de petits ronds, contenues dans les optiques. Prêt pour vos nouveaux `type` (les noms inconnus font une erreur
   au journal, ils ne sont donc pas encore dans la voiture). Images en barre, 256 x 64, dans son dossier : `feu-rouge.png`, `feu-orange.png`, `feu-blanc.png`.
   Places (x avant, y gauche, z haut, en mètres), largeur x hauteur ; estimées sur le modèle :

   | `type` | `xpos` | `ypos` | `zpos` | taille | image |
   | --- | --- | --- | --- | --- | --- |
   | `indicator left` / `right`, avant | 2.04 | ±0.50 | 0.47 | 0.16 x 0.03 | orange |
   | `indicator left` / `right`, arrière | -1.86 | ±0.765 | 0.60 | 0.07 x 0.07 | orange |
   | `reverse` | -2.175 | ±0.47 | 0.535 | 0.07 x 0.03 | blanc |
   | `rain`, à gauche seulement | -2.155 | 0.54 | 0.535 | 0.10 x 0.04 | rouge |
   | `rear`, le bandeau | -2.19 | 0 | 0.605 | 0.86 x 0.023 | rouge |
   | `brake`, troisième stop | -1.62 | 0 | 0.868 | 0.24 x 0.03 | rouge |

   Le feu de brouillard arrière est à gauche sur la 911 GT3 RS à volant à gauche (catalogue de pièces 991, eurospares.co.uk). Dites-moi quand les noms sont fixés.
2. **Adhérence sur le sec : la voiture est juste**, ne pas la baisser pour régler le mouillé. Vraie voiture, pneus Cup 2 R : 1,95 g au-delà de 200 km/h et
   200 à 0 en 97 m (sport auto, traduit sur rennlist.com), 100 à 0 en 28 m, 1,18 g en cercle lent (fastestlaps.com). Jeu : 1,87 g à 236 km/h, 96,3 m, 27,2 m.
   Le cercle lent reste trop généreux : 1,53 g à 66 km/h. Le jeu n'a pas de quoi baisser l'adhérence à basse vitesse seulement, sans rallonger le freinage, qui est juste.
