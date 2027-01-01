# Lumière : piste, ombres et image finale

Demande de Sébastien : « comment augmenter la qualité graphique du jeu ? ». Le plus vieux dans l'image est l'éclairage du décor.
Étapes 1 à 3 ensemble ou l'une après l'autre ; 4 et 5 ensuite.

Il manque deux informations, à lui demander dès le début du son : sa **carte graphique** et ses images par seconde actuelles, en
2560x1440. Sans réponse, continuer quand même, avec des réglages prudents.

## Ce qui existe

- OpenSceneGraph, OpenGL de l'époque GLSL 1.10. `Render/OsgRender.cpp` : scène, soleil (`GL_LIGHT1`), brouillard, ciel, ombres (`osgShadow`,
  le launcher propose `LSPM`). `Scenery/` : décor. `Viewer/` : vues, HUD dessiné après (`POST_RENDER`). `OsgMain.cpp` : ordre de l'image.
- **Piste, décor, roues, volant et pilote : éclairage fixe d'OpenGL**, sans shader. Carrosserie et habitacle : `car.vert` et
  `car.frag`, choisis dans `Render/OsgShader.cpp`. Matières avec relief ou brillance : `habillage/data/data/shaders/car-matiere.frag`.
- Les shaders des voitures **ne lisent pas l'ombre** (le code est en commentaire) : une voiture à l'ombre reste éclairée.
- Reflets : `Render/OsgReflectionMapping.cpp`, cube de 256 pixels.
- Aucun traitement après le rendu : pas de correction des hautes lumières, ni de halo.
- Réglages : `src/launcher/settings.cpp`, `pageDisplay()`. Anticrénelage demandé à la fenêtre (`guiscreen.cpp`).

## À faire

1. **Image finale.** Dessiner la scène dans une image à grande dynamique, puis corriger : hautes lumières, couleurs, léger
   halo autour du soleil, des phares et des flammes. HUD et instruments dessinés après, sans correction. **Piège** : l'anticrénelage
   de la fenêtre ne s'applique plus à une image intermédiaire ; il faut une image multi-échantillons (`osg::Camera::attach` avec
   `samples`), sinon tout devient crénelé. Vérifier aussi les rétroviseurs, l'écran partagé et les captures d'écran.
2. **Éclairage de la piste.** Un shader pour la piste et le décor : lumière par pixel, grain du bitume de près, reflet du
   soleil à contre-jour, route mouillée (le jeu connaît l'eau par segment, et la météo change en course). Doit respecter : matériaux
   et transparence (arbres, grillages), plusieurs images par surface dans les `.acc`, brouillard, nuit. Le relief par l'image peut suivre la même règle que
   pour les voitures : `bitume-relief.png`, `bitume-brillance.png` à côté de `bitume.png`. Sans tangentes : voir `bumped()` dans `car-matiere.frag`.
3. **Ombres.** Les voitures reçoivent l'ombre du décor ; ombres plus douces, plus fines près de la caméra ; noir léger sous les voitures et
   dans les creux. Les techniques `osgShadow` imposent leurs propres shaders : vérifier ce qu'elles font du nôtre avant de choisir.
4. **Reflets** des voitures plus nets (512 ou 1024 selon la qualité) et peinture métallisée.
5. **Herbe et arbres en volume** au bord de la piste. Le plus lourd pour le PC.

Plus tard, pour la discussion « contenu » : refaire le bitume, l'herbe, les vibreurs et les murs, circuit par circuit (presque toutes les images
font 1024 pixels ou moins). Un fichier de même nom dans `contenu/` remplace l'original.

## Règles

- **Réaliste, pas spectaculaire** : ce que verrait l'œil d'un pilote. Halo très discret, couleurs non saturées, pas de flou ajouté.
  Comparer à des photos et vidéos embarquées du vrai circuit, à la même heure et par le même temps.
- Un réglage par effet dans le launcher, page Affichage, chacun pouvant être coupé. Tout coupé : **la même image qu'aujourd'hui**.
- Si un shader ne se compile pas sur son PC, revenir à l'ancien rendu et l'écrire dans le journal. Jamais d'écran noir.
- Ne pas modifier `speed-dreams-data/` : les nouveaux fichiers vont dans `habillage/data/`, qui passe par-dessus.
- Garder lisibles : instruments du cockpit (`Car/OsgCockpit.cpp`), traces de pneus, fumée, flammes (`Render/OsgParticles.cpp`), freins rouges
  (`Car/OsgBrake.cpp`). Tous ont leur propre dessin.
- L'optimiseur d'OpenSceneGraph fusionne des objets au chargement : attacher après coup ce qui change en course.

## Vérifier

- Jarama comme circuit d'essai. `outils/essai.sh car=sc-cavallo-360 track=jarama`, puis les mêmes captures avant et après : vues E, F2, F3, F4, F6.
- Essayer de jour, à contre-jour, de nuit, sous la pluie, et un autre circuit avec beaucoup d'arbres.
- Le rendu est logiciel ici (5 à 15 images par seconde) : comparer les temps entre eux, sans rien promettre à Sébastien. Lui demander ses images par
  seconde avant et après.
