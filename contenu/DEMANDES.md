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
