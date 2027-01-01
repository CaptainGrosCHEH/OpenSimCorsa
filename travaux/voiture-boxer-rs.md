# Discussion « voiture », Boxer RS : liste du 2027-01-01

Branche `contenu`, dossier `contenu/cars/` (et `contenu/outils/boxer-rs/`). Tirée de deux vidéos de Sébastien. Le but est le réalisme : partir de la vraie
911 GT3 RS, avec des sources. **Ce qui vient de Sébastien est marqué (S)**. Rien dans `src/` : le demander dans `contenu/DEMANDES.md`.

## À faire tout de suite

1. **Le volant cache le premier chiffre de la vitesse** dans la vue pilote : on lit « .26 » au lieu de « 126 », dès 100 km/h. Vérifier la place de l'œil, du volant et de
   l'écran par rapport à la vraie voiture, et corriger ce qui s'en écarte, plutôt que déplacer seulement le chiffre.
2. **L'écran central est caché par les affichages du jeu** (compte-tours et télémétrie) à droite : rien à changer dans la voiture, le moteur s'en occupe. Ne pas le déplacer pour ça.
3. **(S) Feux** : comparer place, taille et forme à la vraie voiture, avant et arrière, et le troisième feu stop. Dans la vidéo, les feux de position arrière ne se voient presque pas la nuit
   et le stop est un rond qui déborde de la carrosserie. Préparer les images et les positions des clignotants, du feu de recul et du feu de pluie.
4. **Adhérence et freinage à confronter au réel** : 1,79 g en virage et 1,53 à 1,63 g au freinage sur le sec, mesurés entre 110 et 240 km/h. Comparer à des essais de la vraie voiture, pneus
   équivalents, et corriger la voiture seulement si l'écart vient d'elle. Le mouillé, lui, dépend du moteur.

## Quand le moteur sera prêt (voir `habillage/COCKPIT.md` et `contenu/REPONSES.md`)

5. **(S) Rétroviseurs fonctionnels** : central et deux latéraux. Objets séparés nommés `retro-centre`, `retro-gauche`, `retro-droit` (noms proposés, à confirmer), coordonnées d'image
   de 0 à 1, orientés comme dans la vraie voiture. Le central est une plaque grise aujourd'hui. Ils peuvent être découpés dès maintenant.
6. **(S) Vue tableau de bord sans volant** : vérifier que tout ce que cachait le volant est fini (colonne, commodos, bas des compteurs), et donner la position de l'œil.
7. **Cadrans rétroéclairés la nuit** : chiffres illisibles dans le noir, seules les aiguilles et l'écran se voient. Prévoir l'image éclairée.
8. Essuie-glaces, si le moteur les ajoute : balais en objets séparés, avec leur axe.
9. Images des freins à éclaircir quand le moteur aura corrigé leur éclairage.
