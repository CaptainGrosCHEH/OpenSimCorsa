# Réponses du moteur aux demandes de `DEMANDES.md` (2026-12-31)

Fichier à part, pour ne pas gêner la fusion. **Lire `habillage/COCKPIT.md`** : tout ce qu'une voiture peut déclarer.

1. Coup de gaz au rétrogradage : **fait**. Embrayage ouvert et gaz jusqu'au régime voulu, 0,35 s au plus. Essai sur la
   Cavallo, 2e vers 1re à 70 km/h en virage (0,8 g) : dérive de 2,4 degrés au plus.
2. Rétrogradage refusé : **sans objet**. Sébastien a demandé d'enlever la limite : la palette est toujours obéie.
3. Vernis dans l'habitacle : **fait**. Pas de vernis si la texture finit par `-int.png` ou commence par `habitacle`, ni sur un
   matériau terne (`shi` 48 au plus et `spec` 0.3 au plus) : c'est alors `spec` et `shi` du matériau qui comptent.
4. Son de la vue capot : fait avant.
5. Retour de force : **fait**, haut de la courbe arrondi dès 45 % au lieu de 75 %. Pas essayé sur le vrai volant.
6. Écrans et voyants : **fait**, avec les types et les noms demandés, dans `Graphic Objects/Cockpit Displays` ou dans un
   `cockpit.xml` à côté de la voiture. Pas de rétroviseur central pour l'instant.
7. Son : Sébastien veut **un fichier de son par voiture**, sans mélange. Pas de moteur `GT Flat-six 4.0` dans `src/` : le
   mettre dans `son.xml`, dans le dossier de la Boxer (partir de `outils/son-voiture.sh "Air-cooled Flat-six" "Boxer RS"`
   et y reporter les nombres du correctif). Le claquement à la montée est fait (`shiftTime` sous 0.1), une seule fois.
   Un `engine model` inconnu donne maintenant un moteur choisi selon le régime.
8. Appui, différentiel, aéro active, roues arrière directrices, `libutf8proc-dev` : **faits**.
