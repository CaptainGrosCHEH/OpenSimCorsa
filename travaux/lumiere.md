# Lumière : ce qui reste à faire

**Étapes 1 à 4 livrées le 2027-01-01** : image finale, éclairage de la piste, ombres, reflets et vernis. Tout part de
`src/modules/graphic/osggraph/Render/OsgEffects.cpp` (réglages, essai des shaders, décor, image finale) ; shaders dans `habillage/data/data/shaders/` :
`decor.*`, `ombres.glsl` (inséré à la place de `//@ombres`), `car.frag`, `eclat.frag` (ce qui éclaire), `image-*.frag`.

À savoir :
- L'image finale remplace le « framebuffer par défaut » du contexte OpenSceneGraph entre le début de la scène et le début du HUD. Le rétroviseur et
  les reflets n'ont donc rien de spécial. Ne pas y appeler `dirtyAllModes()` ni `glPopClientAttrib()` : le HUD disparaissait.
- La verticale vient de la lumière 0 de `SDRender`, car les modèles n'ont pas tous les mêmes axes.
- Réalisme : réflexion de l'eau et du vernis par la loi de Fresnel (indices 1,33 et 1,5). Estimations, sans mesure : force du grain, brillance du bitume sec,
  profondeur des ombres, halo.

Reste :
1. **Comparer à de vraies images** embarquées, à la même heure et par le même temps, et corriger les estimations ci-dessus.
2. **Ciel à l'aube et au crépuscule** : fait le 2027-01-01. Nuages gris à peine teintés, luminosité d'après la lumière réelle au sol (400 lux au coucher, 3,4 à la fin du crépuscule civil) ;
   ce que l'œil en compense est une estimation. Reste : un ciel plus chaud du côté du soleil (les nuages n'ont qu'une couleur). Les phares éclairent la piste depuis le lot 1.
3. **Images par seconde sur le PC de Sébastien** : 88 à 150 le 2027-01-01, avec l'enregistrement vidéo. Carte graphique inconnue.
4. **Herbe et arbres en volume** au bord de la piste. Le plus lourd pour le PC.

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

## Pluie : points noirs, reflets, ciel (2027-01-01, soir)

- **Points noirs** : prouvé. Une goutte qui naît était divisée par sa taille presque nulle (`couche()`), sa couleur très négative entrait dans l'image gardée, et la route mouillée la reprenait
  à l'image suivante. Reproduit en grossissant ce défaut. L'image gardée passe maintenant par `image-derniere.frag`, qui laisse de côté ce qui n'est pas une couleur (`a` = 0) ;
  `lireDerniere()` la lit ; `image-finale.frag` prend la couleur des voisins au lieu de noir.
- **Reflets** : le rayon avance par pas égaux à l'écran (44 pas, il saute moins de choses), bords fondus. S'il ne touche rien, on prend ce qui est très loin dans cette direction, puis le ciel.
  Flou de 0,30 hors des flaques (0,16 avant) et 0,02 dedans : estimations. Reste un peu de moucheté quand un arbre lointain se reflète dans une flaque.
- **Ciel** : un voile de la couleur de la brume couvre les nuages (`SDSkyDome::repaintVeil`), 1 - exp(-p / sin(hauteur)), p = 0,35 pluie faible, 0,9 moyenne, 1,6 forte (estimations). D'après des photos :
  GP de Zandvoort 1966, Sepang 2012, Suzuka 2010 (Wikimedia Commons). La brume ne prenait la couleur du moment que quand la pluie changeait : corrigé.

## Gerbes d'eau (2027-01-01, 20 h 45)

- À partir de 50 km/h (arXiv 2212.08558), léger à 80, épais à 150 ; dépend de l'eau sous **chaque** roue (`priv.wheel[].wet`) et de la vitesse (FHWA-HRT-15-062). Couleur de la brume, plus dense
  au ras du sol. Moitié moins de bouffées, et celles collées à l'œil ne sont pas dessinées. La forme de la courbe, la durée et l'opacité sont des estimations, pas comparées à une vidéo embarquée.
- `journal.txt` note les images par seconde : « Pictures a second : moyenne, et la seconde la plus lente ».
- Pour les juger ici : le rendu logiciel dessine le nuage une image en retard. Ralentir le jeu (touche `-`, cinq fois) avant la capture.

## Eau sous les pneus (son)

- `outils/sons-pluie.py` : bruit refait, 2 % de l'énergie au-dessus de 4 kHz (76 % avant), boucle de 13 s. Un autre échantillon, étouffé, pour l'habitacle ; chocs sourds dans les flaques, à une
  distance tirée au sort : la physique ne connaît pas les flaques, seulement l'eau de chaque endroit.
- Les sites d'enregistrements libres sont bloqués depuis ces machines. Un vrai enregistrement, avec auteur et licence, reste préférable : remplacer `pneu-eau.wav` et `pneu-eau-dedans.wav`.
