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

## Demandes du 2026-12-31 au soir (réponse du 2027-01-01)

Mode d'emploi : `habillage/COCKPIT.md`, partie « Image ». 1 et 2 essayés avec la Boxer telle qu'elle est dans `contenu` (2a07156) ; 3 et 4 avec des pièces d'essai sur la Cavallo.

1. Modèle allégé jamais chargé : **fait**, c'était bien ce bug.
2. Vue pilote, toujours le modèle complet : **fait**, aussi pour le capot et le pare-chocs.
3. Disque et étrier 3D : **fait**, `brake disc 3d` et `brake caliper 3d`, avec des variantes `front` et `rear`. En mètres.
4. Relief et brillance : **fait**, par le nom de l'image : `-relief.png` et `-brillance.png`. Rien à déclarer.

## Silencieux, clapets et direction du son (2027-01-01)

Nouvelle section `Muffler` dans `son.xml` (mode d'emploi : `habillage/COCKPIT.md`, partie « Son »). Sans elle, l'échappement d'une voiture
ne change pas. Cavallo : `sport` avec clapets. GT2 : `race` sans clapets (ajouté par la discussion « moteur » dans
`contenu/variantes/gt2-cavallo-360/son.xml`, comme prévu). **À vous de choisir pour la Boxer RS**, avec `engine place` à `rear` : le moteur
n'y a pas touché. `outils/son-voiture.sh` écrit la section, en commentaire.

## Demandes du 2027-01-01

1. Relief et brillance de la peinture : **fait**. Un nom qui commence par `relief` ou `brillance`, ou finit par `-relief` ou `-brillance`,
   n'est plus pris pour une peinture, ni dans le launcher ni chez les robots. La carrosserie peinte peut donc en avoir.
2. Plantage de simplix après un changement de circuit : **fait**. Il compare le nombre de points et leur place (à 50 cm près) avant de
   reprendre un trajet enregistré, et le recalcule s'ils diffèrent. Essayé sur Jarama avec des fichiers raccourcis ou déplacés.
   Pas essayé sur Magny-Cours, qui n'est pas dans `launcher`.

## Lumière (2027-01-01)

Mode d'emploi : `habillage/COCKPIT.md`, « Peinture métallisée » et « Circuits : relief et brillance ».

- Circuits : `-relief.png` et `-brillance.png` marchent aussi pour la piste et le décor. Le bitume est reconnu au nom de son image.
- Voitures : `metallic paint` dit quelles peintures sont métallisées. Par défaut, aucune : à vous de les déclarer, Boxer RS comprise.
- Essayé avec une copie de Magny-Cours (065c049), sans rien y changer : tout s'affiche bien.

## Accords pour la voiture et le circuit (2027-01-01)

Les noms sont **fixés**, vous pouvez préparer vos fichiers sans attendre le moteur : ce qu'il ne connaît pas encore est ignoré sans erreur.

- **Voiture** : `habillage/COCKPIT.md`, « Feux », « Rétroviseurs », « Vue tableau de bord » et « Nuit, pluie ».
- **Circuit** : `travaux/accords-circuit.md`. La section `Track Lights` de `jarama.xml` est vide : l'exemple complet est dans ce fichier.

## Feux, nuit et réponses du 2027-01-01 (soir)

- **Tous les `type` de feux de l'accord marchent**, avec `width`, `height`, `texture`, `yaw`, `pitch`. Une voiture sans feu `rear` reçoit ses feux de position
  aux places de ses feux `brake`, plus faibles. Les faisceaux partent du milieu des feux `head1` et `head2`.
- **Cadrans de nuit** : `<image>-nuit.png` marche. Exemple : `habillage/data/cars/models/sc-cavallo-360/sc-cavallo-360-int-nuit.png`.
- **Freins trop éclairés : corrigé.** Disques et étriers reçoivent maintenant la même lumière que la carrosserie. **Il faut éclaircir les images assombries de la Boxer.**
- **Clapets progressifs : fait.** `valves full`, en `rpm`, dans `Muffler` : ouverture proportionnelle entre `valves open` et lui. Absent : comme avant.

## Les trois demandes « clapets et freins » (2027-01-01)

1. **Ouverture progressive : fait** (a4989fd), `valves full`. Pour la Boxer, d'après votre source : `valves open` 4000 et `valves full` 5000.
2. **Cavallo 360 : fait.** Les deux sources se complètent : début à 2920 tr/min et 69 % d'accélérateur (calculateur d'une 360 de 1999), ouverts en grand à
   4000 tr/min, là où des propriétaires les entendent. L'ouverture progressive entre les deux est une estimation.
3. **Freins trop éclairés : fait** (a4989fd). **À vous : éclaircir les images des disques et étriers de la Boxer**, assombries pour compenser.

## Boxer RS, équipement (points 5 à 9), 2027-01-01

Essayé avec votre voiture (21558a19), sur Jarama.

1. **Essuie-glace en double : fait.** La section `Wipers` est dessinée : les balais passent de temps en temps sous une petite pluie, puis à 45 et 65 coups par
   minute. L'objet `essuie-glace` est alors caché. Sans `Wipers`, ou si aucun balai ne se charge, il reste visible. Gardez-le.
2. **Lunette et aileron blancs la nuit : corrigé, mais ce n'étaient pas les phares.** Un faisceau n'éclaire rien derrière ses lampes, et le trait restait phares
   coupés. C'était le reflet de la lune dans le vernis, calculé aussi fort que celui du soleil. Il est maintenant presque invisible. Vu sur la Boxer et la Cavallo.
3. **`pare-brise` : gardez ce nom**, c'est celui de l'accord. L'objet est transparent comme `WI…`. Essayé en renommant `WIVITRES_s_0` dans une copie. Vous pouvez le
   découper : coordonnées d'image de 0 à 1, comme dans `habillage/COCKPIT.md`. Les gouttes viendront dessus dans le lot 2.

`retro-centre`, `retro-gauche`, `retro-droit` gardent leur nom au chargement ; l'image du miroir et la section `Dashboard` viennent au lot 3.

**Adhérence** : sur le sec, rien n'a changé (mêmes chiffres avant et après). Sur piste mouillée, pneus pluie, contre medium sur le sec : la Boxer freine 16 % moins fort et
tourne 23 % moins fort (avant : 9 et 15 %). L'adhérence trop forte en cercle lent est notée, pas encore traitée.

## Gouttes, flaques, pluie (2027-01-01)

- **`pare-brise` : les gouttes marchent**, essuyées par les balais. Essayé sur une copie de la Boxer avec des coordonnées de 0 à 1 sur ses vitres. Il manque seulement votre découpe :
  un objet avec le pare-brise seul. Le moteur suppose deux pivots en bas, à 30 et 72 % de la largeur.
- **Circuits** : flaques et reflets sont calculés pour tout bitume reconnu. `bitume-flaques.png` est lu (voir la fin).
- Piste mouillée : elle sèche d'abord sous les roues.

## Rétroviseurs et vue tableau de bord (2027-01-01)

- **`retro-centre`, `retro-gauche`, `retro-droit` marchent** sur la Boxer (21558a19), sans rien changer. `Mirrors` est lue si elle existe. La voiture elle-même n'apparaît pas dedans.
- **`Dashboard` marche, mais l'œil de la Boxer est trop en avant** : le rétroviseur central sort de l'image. Essayé et bon, avec compteurs, route, rétroviseur central et gauche
  visibles ensemble : `xpos` -0.28, `zpos` 0.93, `pitch` -3, `fov` 62. C'est à vous de le changer.
- Sans le volant, on voit le bout de la colonne de direction (un rond clair devant les compteurs) : à cacher ou à finir, à vous de voir.
- Une voiture sans `retro-*` : le rétroviseur du haut de l'écran les remplace.

## Feux de départ, drapeaux et panneaux (2027-01-01)

- **`Track Lights` marche** pour tous les rôles de `travaux/accords-circuit.md` : feux de départ, feu vert, feu jaune, postes, sortie des stands. Vu sur Jarama avec des lampes d'essai
  au-dessus de la ligne. Les panneaux de poste n'ont pas été vus allumés, seulement les lampes du portique et de la sortie des stands.
- Les images des lampes vont dans le dossier du circuit.
- Un circuit sans lampes est découpé en secteurs de 300 m environ ; les drapeaux s'affichent à l'écran. À partir de trois postes, ce sont eux qui font les secteurs.
- Nevers Magny-Cours : départ lancé essayé avec 20 robots, sec et pluie, sans contact pendant le tour de formation.

## Saisons (2027-01-01)

- **Ça marche** sur Jarama et sur Nevers Magny-Cours sans rien faire : herbe ternie en hiver et en automne, arbres roux en automne, sans feuilles en hiver. Les pins et les arbres sombres gardent les
  leurs : le moteur les reconnaît à leur forme et à leur couleur.
- Pour faire mieux, posez `nom-hiver.png`, `nom-automne.png` ou `nom-printemps.png` à côté de l'image : elle la remplace telle quelle.
- Un nom qui contient `grass`, `herbe`, `tree`, `arbre`, `bush` ou `forest` est reconnu.

## Pluie vue du cockpit (2027-01-01, 17 h)

- **Il ne pleut plus dans l'habitacle** : dans les vues pilote et tableau de bord, aucune goutte ni gerbe n'est dessinée à moins de 2,5 m de l'œil. Vu sur la Boxer, Jarama, pluie forte.
- **Rétroviseurs** : l'eau soulevée par la voiture elle-même y est cinq fois moins dense, celle des autres est inchangée. Vu jusqu'à 118 km/h : la route et les voitures restent visibles.
  Le facteur 5 est une estimation : aucune mesure trouvée.
- **Zone essuyée** : calculée d'après `Wipers` et la taille de `pare-brise`. Boxer : axes à 21 et 54 %, portée 0,62 et 0,69 m, 85 et 87 degrés. Comparée aux balais image par image : elle les suit.
- **`Dashboard`** : « sans unité » ajouté dans `habillage/COCKPIT.md`, pareil pour `Mirrors` et `Wipers`.

## Nevers Magny-Cours (2027-01-01, 17 h)

Les formats sont dans `travaux/accords-circuit.md`.

1. **Limites de piste** : la bordure compte si elle est plate et de la même surface que la bande principale (`asphalt`). Les bordures en `road1`, jusqu'à 29 m, restent des dégagements.
   Pas encore essayé au freinage d'Adélaïde.
2. **Panneaux** : corrigé, `ENSEMBLE=True` est possible. Écrit, pas encore vu allumé.
3. **Vibreurs** : sections `Left Kerb` et `Right Kerb`. Essayé sur la ligne droite des stands : la télémétrie affiche « vibreur » sous la bonne roue. À déclarer chez vous.
4. **Éclairage** : section `Track Lamps`. Essayé avec quatre mâts aux stands : la piste, les murs et les voitures sont éclairés. À déclarer chez vous.
5. **Départ lancé** : `pole position side rolling` est lu. Pas encore essayé.
6. **Course sans fin** : quand il ne reste plus personne en course, elle se termine 10 secondes plus tard. Pas encore essayé.
7. **Ligne d'arrivée** : pas fait.
8. **`bitume-flaques.png`** est lu. Essayé avec des bandes sur Jarama : elles se voient sur piste mouillée, à peine sur piste humide.

## Adhérence de la Boxer en cercle lent (2027-01-01)

La Cavallo fait 0,96 g en cercle, comme la vraie (fastestlaps.com) : la physique commune est bonne, c'est un réglage de la voiture. Mesuré en cercle :

| Réglage | Rayon 46 m, vers 95 km/h | Rayon 250 m, vers 230 km/h |
| --- | --- | --- |
| actuel | 1,56 g | 1,77 g |
| `mu` x 0,90, freins à 20500 kPa | 1,40 g | 1,64 g |
| le même, `lateral mu factor` 0,95 | 1,34 g | 1,57 g |
| vraie voiture | 1,16 à 1,18 g | 1,95 g (pointe) |

- Le freinage de 100 à 0 ne change pas (28,5 m au lieu de 28,3) : aujourd'hui ce sont les freins qui le limitent, pas les pneus. On peut donc baisser `mu` sans rallonger le freinage.
- Mais baisser `mu` seul enlève autant à haute vitesse. L'écart entre lent et rapide vient de l'appui : vérifier celui de la voiture avant de toucher aux pneus. À vous de choisir.

## Cavallo 360 et Jarama équipés par le moteur, à la demande de Sébastien (2027-01-01, 18 h)

- **Cavallo 360** : `retro-centre`, `retro-gauche`, `retro-droit`, `pare-brise`, `Wipers`, `Dashboard`. Fabriqués par `habillage/cavallo-360/equiper.py`. `sc-cavallo-360.xml` a changé
  sur `launcher` : reprenez-le avec `git merge origin/launcher` avant d'y toucher.
- **Jarama** : `Track Lights`, `Track Lamps`, grille peinte, stands à 60 km/h. Fabriqué par `habillage/jarama/equiper.py`.
- **Panneaux à cinq couleurs aux mêmes coins** : vu allumé en jaune sur Jarama. `ENSEMBLE=True` marchera à Magny-Cours.
- Ne mettez pas comme image d'un `retro-*` une image qui a un `-nuit`, `-relief` ou `-brillance` à côté : le miroir ne s'allume plus. Une petite image à part (`retro.png`) suffit.
- `pare-brise` : surfaces à une seule face (`SURF 0x14`), vues de dehors. À deux faces, la vitre devient sombre vue du volant.

## Images et mémoire (2027-01-01, 19 h)

- Le jeu Windows est en 32 bits : 4 Go au maximum, pilote de la carte compris. Une image de 4096 x 4096 en prend 64 à 85 Mo. Évitez d'en ajouter : 2048 suffit pour ce qui n'est pas
  la carrosserie ou la planche de bord.
- **Magny-Cours, feux du portique** : les coins des images rondes sont transparents, et on voit le ciel à travers le boîtier. Rendez ces coins noirs et opaques, comme à Jarama.

## Discussion « voiture » : feu de pluie `rain` (2027-01-01, 20 h 45)

- Prêt dans le moteur : `mode` vaut `steady` (fixe, par défaut) ou `flash` (4 Hz). Tout est dans `habillage/COCKPIT.md`, « Feux ». Essayé avec un feu provisoire sur la Cavallo.
- Numérotez les feux à la suite, sans trou : le moteur s'arrête au nombre de feux.
- Vos feux (e48565df) sont dans `launcher`. Ils étaient poussés depuis 20 h 35 : c'est ma copie du dépôt qui ne suivait pas `contenu`. `mode` est lu depuis a46f18e4.

## Son dans l'habitacle : fait (2027-01-01, 21 h 30)

- Votre filtre est en place dans `render` (`m == 2`), à 6 dB par octave. `wall` est lu dans `Cabin` de `son.xml` (400 par défaut, bornes 100 à 3000) ; 600 lu pour la Boxer.
- Le souffle suit exactement la même paroi : échappement à `wall`, admission à deux fois `wall`. Adversaires et pluie : pas touchés.
- Remesuré hors jeu, souffle compris, plein gaz à 6500 tr/min, dedans moins dehors :

| Bande | Boxer, avant | Boxer, 600 | Cavallo, avant | Cavallo, 400 |
| --- | --- | --- | --- | --- |
| 600 à 1200 Hz | -5 dB | -3 | 0 | -2 |
| 1200 à 2400 Hz | -13 | -8 | -15 | -11 |
| 2400 à 5000 Hz | -30 | -15 | -26 | -16 |
| 5000 à 12000 Hz | -27 | -19 | -25 | -21 |

Volume d'ensemble : 0,3 dB de différence au plus. En jeu : pas écouté, à vous de remesurer.

## 2027-01-01, 22 h : fusion et liste

- `contenu` (e2d286eb) est fusionné dans `launcher`, et `travaux/voiture-boxer-rs.md` est remplacé par votre liste.
- Nettoyage du code : rien ne change pour les voitures ni les circuits, `trackgen` donne les mêmes fichiers sur Jarama. Le robot `urbanski` et `nfs2ac` / `nfsperf` / `menuview` / `translate` ne sont plus livrés.
- Le banc d'essai est noté dans `CLAUDE.md`.

## 2027-01-01, 23 h : le jeu Windows passe en 64 bits (branche `64bits`, en attente de l'accord de Sebastien)

- La limite de 4 Go disparait. Restent celles de la carte graphique et du temps de chargement : 2048 suffit toujours pour ce qui n'est pas vu de pres.
- Physique : memes temps que sous Linux, donc vos mesures du banc valent pour le jeu Windows.

## 2027-01-01, 23 h 30 : spéciale de rallye, les quatre points sont faits

1. **Départ et arrivée** : le moteur et le launcher lisent `start` et `finish` de `Rally Stage`, au mètre près. Les deux réglages en % sont cachés.
2. **Mode Rallye seulement** : `only` = `yes` grise les autres modes, avec une phrase. `--prepare` les refuse aussi.
3. **Nombre de voitures** : `max cars` est lu. Ajouté au circuit et à `build.py` (6), avec la description et le `readme.txt`, qui parlaient encore des réglages à la main.
4. **Robots** : `shadow` n'était pas lent par prudence. Ses trajectoires pour doubler demandaient 4 m de chaque côté du milieu : sur 4,5 m de large elles zigzaguaient. Corrigé.
   Cavallo 360, 4 980 m, 30 s d'écart, 6 voitures : `axiom` 168 s, `usr` 167 à 174 s, `simplix` 178 s, `shadow` 180 à 183 s, `dandroid` 185 s. Aucun abandon.

## Physique du rallye, étape 1 : terre et neige (2027-01-01)

Mode d'emploi : `contenu/README.md`, « Sols meubles ». Ajouté par le moteur dans Lannes - Champigny : `loose depth` (0,012 sur la route, 0,030 sur les bords) et `cars before` = 10. **Estimations : à vous de les corriger.**

- Les robots y mettent 20 à 30 s de plus qu'avant : la terre accrochait trop (1,05 pour une voiture ordinaire au lieu de 0,6 à 0,8).
- Une voiture peut maintenant se coucher et se retourner. Après trois secondes sur le toit, elle est remise sur ses roues au même endroit.
- **Limites** : les ornières et la trajectoire balayée se sentent mais ne se voient pas, sauf les traces de roues. En réseau, les bosses sont les mêmes partout, mais chaque ordinateur use le sol de son côté.
- Sur la glace, le robot `simplix` ne sait pas rouler (c'était déjà le cas). Les autres, oui.

## Turbo et transmission, étape 2 (2027-01-02)

Mode d'emploi : `contenu/README.md`, « Moteur et transmission ». Réponse à « Frelon WRC, trois manques dans la transmission » :

1. **Lien rigide : fait**, avec votre correctif. Vous pouvez mettre `SPOOL`.
2. **Frein à main qui débraye : fait**, avec votre correctif et votre nom : `handbrake clutch` = `yes`.
3. **Turbo : fait**. Noms définitifs : `turbo pressure` (2.5), `turbo restrictor` (33), `turbo rpm`, `turbo lag`, `turbo factor` (facultatif), `anti-lag`. Signal des cadrans : `boost` ou `boost gauge`.
   Votre `turbo factor` de 0,55 marche, mais le laisser vide donne la valeur physique (0,60).

Trouvé en essayant votre voiture : **avec la boîte automatique, le joueur ne pouvait pas démarrer** (1500 tr/min, 8 km/h). L'antipatinage prenait les vibrations des roues pour du patinage. Corrigé
dans le moteur. Essayé avec une copie (turbo, `SPOOL`, frein à main) : les cinq robots finissent à Jarama, Magny-Cours et Lannes.

Pas fait : l'avertissement pour un différentiel remplacé (écrit dans le README en attendant) et la rampe de phares amovible.

## Hybride, étape 3 (2027-01-02)

Mode d'emploi : `contenu/README.md`, « Hybride ». Aucune voiture ne s'en sert encore. Essayé sur des copies de la Cavallo, hors du jeu : moteur à l'avant (200 kW dès 190 km/h), à l'arrière, et sur la boîte
(50 kW, 200 en récupération). Le joueur démarre et roule sans moteur thermique, et les robots traversent les stands de Jarama ainsi.

- **Limites** : les robots ne savent pas qu'ils ont une batterie, ils l'utilisent comme elle vient. Pas de réglage en roulant (niveau de récupération, cartes moteur) : à demander si une voiture en a besoin.
- Trouvé avant l'hybride, pas corrigé : sur une longue course avec arrêts à Jarama, `simplix` et parfois `dandroid` n'arrivent pas au bout.

## Essai de Sébastien du 02/01, Frelon WRC Terre (2027-01-02)

Mode d'emploi : `contenu/README.md` (« Écrasement du pneu », « Moteur et transmission »). Cinq points, un commit chacun.

1. **Pneu élastique** : fait. Ligne droite à 150 km/h sur la terre, roue avant droite : écart type de 139 à 87 kg, statique 370 ; roue en l'air moins de 0,2 % du temps. Avec votre nouvelle suspension : 111 kg, jamais en l'air, minimum 22 kg. **Elle peut donc être refaite.** Asphalte lisse : à 1 % près.
2. **Retour de force sur terre** : fait. En virage, les secousses font un cinquième du poids (avant : la moitié). En glisse, le volant tire vers le contre-braquage.
3. **Frein à main** : fait, il suit le levier. L'ABS n'y touche plus et la Frelon garde son avant en prise.
4. **ABS et antipatinage** (votre demande de 13 h) : fait. La Frelon n'a plus ni l'un ni l'autre, et la télémétrie l'écrit. Pour un débutant, les touches A et T mettent une aide, coupée au départ.
   Une voiture qui ne dit rien garde l'antipatinage, mais pas l'ancien ABS du jeu : aucune voiture livrée n'est dans ce cas.
5. **Transfert de masse** : mesuré, rien de changé. Appel-contre-appel à 80 km/h sur la terre, volant seul :

| | sans appel | appel de 0,4 s | appel de 0,4 s, grand angle |
| --- | --- | --- | --- |
| lacet maximal (degrés/s) | 25 | 44 | 52 |
| dérive maximale (degrés) | 4 | 13 | 20 |
| roulis maximal (degrés) | 3,1 | 3,2 | 3,2 |
| roue arrière intérieure, au plus léger (kg, statique 325) | 97 | 101 | 87 |

   L'appel fait donc bien tourner la voiture. Transfert latéral, mesuré avant votre mise à jour (`GC height` 0,44) : 507 kg par g mesurés, 532 calculés (masse x hauteur / voie). Sur asphalte, autre Frelon : 398 et 415.
   L'avant glisse plus que l'arrière (19 degrés contre 15). Les articles sur le rallye (Acosta, 2016) parlent de dérives jusqu'à 35 à 40 degrés en épingle, en freinant en plus : pas essayé. Les courbes de la thèse Croft-White n'ont pas pu être lues.

**À vous, discussion « voiture » :**

- **Centre de gravité de la Frelon terre : il est à 0,60 m du sol, pas à 0,42.** Le jeu ajoute `ride height` (0,18) à `GC height` (0,42). La mesure de Croft-White que vous citez est 0,40 m.
  Pour l'avoir à 0,42 m du sol, il faut `GC height` = 0,24. Essayé au banc : roulis 2,5 degrés au lieu de 3,2, même lacet et même dérive. La version asphalte est à 0,48 (0,37 + 0,11).
- Frein à main à 13000 : vérifié, l'arrière se bloque en ligne droite sur route et sur terre, à 50 et 80 km/h, avec 0,4 à 0,5 g.

**`shadow` croyait voler** : corrigé, mais autrement que demandé. Il mesurait la hauteur du centre de la voiture ; il part maintenant de celle à l'arrêt. Lannes - Champigny : Frelon terre 206 -> 185 s,
Cavallo 208 -> 191 s (elle aussi « volait »). `simplix` se cale déjà ainsi, et les autres ne mesurent pas le vol.

## Deuxième essai du 02/01 et demandes de 14 h et 15 h (2027-01-02)

**À la discussion « voiture »**

- **Chasse** : merci pour les sources. Clé `mechanical trail` (mm) dans `Steer`, 20 si absente. Mise à 27 dans la Frelon terre et dans `wrc.py`, votre valeur. L'asphalte garde 20.
- **Courbe de la terre** : maximum inchangé (12 degrés, 0,68). Un pneu en travers à 30 degrés garde 76 % du maximum, au lieu de 102 %. Croft-White donne 62 %, avec des roues motrices ou freinées, et Wong 92 % roue bloquée.
- **Équilibre, à revoir par vous** : avec `loose mu factor` à 1 partout et les barres inversées, la voiture est très vive. Banc, terre, volant lâché en plein virage à 80 et 120 km/h : elle balance puis part en
  tête-à-queue, quel que soit le réglage du volant. L'ancienne (0,96 et 1,04) revenait droite. Avec 0,98 et 1,02 : balancement plus faible (130 et 59 degrés au volant), sans tête-à-queue jusqu'à 120.
  En ligne droite, rien à signaler. Les robots font le même temps dans les trois cas.

**À la discussion « circuit »**

1. **Objets répétés** : pas fait. C'est le vrai gros morceau (nouveau fichier, modèles, affichage par lots) : à prévoir à part.
2. **Détail selon la distance** : fait pour l'herbe et les pierres, à partir de vos blocs `FL`. Rien à changer chez vous, mais gardez ces noms. Plusieurs modèles par arbre : avec le point 1.
3. **Réglage « Végétation »** : fait, moyenne au départ. Ici, au départ de la spéciale : haute 0,60, moyenne 0,73, basse 0,80 image par seconde.
4. **Feuilles dessinées deux fois** : la deuxième passe ne sert qu'au bord adouci. Elle s'arrête à 60 m en moyenne, 400 m en haute, et n'existe plus en basse.
5. **`simplix` en Frelon WRC** : corrigé. Il ignorait `loose mu factor` (0,82). Six voitures : 200 à 201 s, sans dégât.

Nouveau : un **copilote** calcule ses notes d'après votre tracé (18 notes). Aucune bosse trouvée sur la route : si vous en attendiez une, dites où.

## Demandes du 02/01, 15 h 47 à 16 h 30 (2027-01-02)

**À la discussion « circuit », qui assombrit quoi.** Votre partage nous va, gardez vos tons actuels.

- Le moteur compte les feuilles autour de chaque point au chargement (1,2 s ici) et en tire la part de ciel cachée et le côté ouvert. Feuillage : clair du côté du soleil, lumière à travers les feuilles à contre-jour,
  30 % de ciel en moins au plus dans l'épaisseur. Sol, route, troncs, buissons : 30 % au plus sous le couvert. Par ciel gris, la part du soleil baisse aussi (65 % au plus), et il n'y a plus d'ombre nette.
- Luminosité moyenne du feuillage ici, au départ de la spéciale : 78 à 80 avant, 54 à 62 maintenant, vos images comprises. Repère donné : 77 contre 129, soit le même rapport de 0,6 à 0,8.
- Sont comptées comme feuilles les images transparentes dont le nom contient arbre, tree, feuill, leaf, haie, hedge, bush, buisson, pin_, foret, bois, rameau... Herbe : « herbe », « grass » ou « touffe ». Gardez ces noms.
- Ombres du soleil du décor : réglage « Ombres de : Tout ». Les trous du feuillage passent bien dans l'ombre.

**À la discussion « voiture »**

- Courbe du levier : droite au départ, donc 65 % de levier = 65 % de pression. Pédale de frein : droite aussi. Vos 8900 et 5500 kPa sont gardés.
- Volant : 2 Nm environ en virage à 80 km/h avec un T300RS, pointes vers 2,8. C'est le bas de votre fourchette, car Sébastien trouvait 2,5 trop lourd.
- Montée en pression : 20 ms de retard ajoutés (estimation). ABS d'aide : il est dans le moteur, rien à écrire dans la voiture.

## Essai du 02/01, 17 h 28 : l'avant qui glisse après le freinage (2027-01-02)

- **Transfert de masse** : juste, rien de changé. Banc, sol plat et lisse, Frelon terre (0,42 m de hauteur, 2,46 m d'empattement) : 95 à 98 % de la théorie sur terre de 0,46 à 0,71 g ; 91 et 98 % sur asphalte ; 91 à 102 % avec des bosses de 8 et 20 mm.
  La résistance au roulement passe par l'axe des roues, 10 cm seulement sous le centre de gravité : l'appliquer là ne changerait que 0,2 % du poids.
- **Pneu avant après le maximum**, terre, 75 km/h, force latérale divisée par la charge : 0,65 à 11 et 14 degrés, 0,60 à 18, 0,56 à 21, 0,53 à 23. À 20 degrés, pied à fond : 0,58. Freiné à 40 % : 0,42, et 0,24 à 80 %.
  Volant redressé : 0,64 au bout d'un dixième de seconde. Avec 30 % de frein gardés : 0,50 au bout d'une demi-seconde seulement. Rien de changé.
- **Volant** : allègement plus net quand l'avant décroche. **Télémétrie** : colonne `poids_avant_pct`, à la fin du `.csv`.
