# Demandes au moteur

La discussion « contenu » note ici ce qu'il lui faut dans `src/`, la discussion « moteur » y répond dans `REPONSES.md`.
Les demandes du 2026-12-31 au matin sont toutes traitées, merci : la Boxer RS utilise maintenant `cockpit.xml` (18
instruments), `son.xml`, l'aéro active et les roues arrière directrices.

## Nouvelles demandes (2026-12-31, soir), par ordre d'importance

1. **Modèle allégé jamais chargé depuis les données du jeu.** `OsgCar.cpp`, boucle `for (int i = 2, selIndex = 1; ...)` : si le
   fichier n'est pas dans le dossier du joueur, le deuxième `Load3dFile` prend `carmodel` (le modèle complet) au lieu de
   `buf`. Effet : pas de gain d'images par seconde avec plusieurs voitures. La Boxer RS a 154 000 triangles de près et
   26 000 de loin (`sc-boxer-rs-loin.acc`).
2. **Vue pilote : toujours le modèle complet.** Quand le jeu tourne à 4 images par seconde, la caméra a plusieurs mètres de
   retard sur la voiture, `getLODFactor` croit la voiture loin, et l'habitacle disparaît. Avec la caméra dans la
   voiture, prendre toujours le premier modèle.
3. **Disque et étrier de frein.** `OsgBrake.cpp` dessine un disque plat. Permettre à une voiture de donner ses modèles
   (`brake disc 3d`, `brake caliper 3d`), en gardant la couleur du disque chaud. L'étrier ne doit pas tourner.
4. **Relief et brillance par matière** dans `car.frag` : une image de relief et une de brillance à côté de l'image de couleur.
