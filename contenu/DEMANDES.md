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
