# Équiper une voiture : instruments, son, image, options de physique

Tout est dans le dossier de la voiture (`contenu/cars/models/<voiture>/`), et ne touche aucune autre voiture.
Exemples complets : `habillage/data/cars/models/sc-cavallo-360/cockpit.xml` et `son.xml`.

## Instruments : `cockpit.xml`

Section `Cockpit Displays`, puis une section numérotée par instrument. La même chose peut aussi être écrite dans le
fichier de la voiture, sous `Graphic Objects/Cockpit Displays` : c'est alors celle-là qui compte.
Affichés seulement dans la vue pilote, sans soleil ni vernis.

Pour tous : `type`, `xpos`, `ypos`, `zpos` (centre, en mètres, mêmes axes que `Tachometer Needle`, y vers la gauche ;
se placer 1 mm devant la planche), `width`, `height`, `angle` (inclinaison autour de y, en degrés),
`color` et `background` (`#rrggbb` ou `#rrggbbaa`).

| `type` | Ce qu'il montre | Réglages en plus |
| --- | --- | --- |
| `lamp` | un voyant, avec son symbole | `signal`, `warning` (seuil) |
| `gear`, `speed` | rapport engagé, vitesse en chiffres (`height` : taille des chiffres) | |
| `text` | un chiffre | `signal` |
| `gauge` | un cadran à aiguille de diamètre `width` | `signal`, `min`, `max`, `warning`, `count` (traits), `min angle`, `max angle` (225 et -45), `face` = `no` pour l'aiguille seule |
| `bar` | une barre qui se remplit | `signal`, `min`, `max`, `warning` |
| `shift lights` | diodes de changement de rapport | `count`, `min`, `max` (parts du limiteur, 0.80 et 0.98) |
| `screen` | écran : pneus, freins, essence, tours, températures | |

`signal` d'un voyant : `handbrake`, `abs`, `tcs`, `esp`, `engine`, `fuel`, `water temperature`, `oil temperature`,
`lights`, `high beam`, `limiter`, `aero`, `battery`, `alert` (dégâts).
`signal` d'un chiffre, d'un cadran ou d'une barre : `gear`, `speed`, `rpm`, `fuel`, `fuel laps`, `water temperature`,
`oil temperature`, `lap time`, `last lap`, `best lap`, `lap`, `position`, `brake bias`, `air temperature`,
`boost` (turbo, bar absolus), `boost gauge` (bar au-dessus de l'air extérieur, comme un manomètre de voiture de route),
`charge` (batterie, %), `energy lap` (MJ électriques utilisés depuis le début du tour), `electric power` (kW, négatif quand la batterie se recharge).

ABS, antipatinage et ESP : clignotent quand ils agissent, fixes quand le joueur les a coupés. Le jeu n'a pas de vrai ESP :
ce voyant suit l'antipatinage et la correction au freinage. Moteur : orange à 3000 de dégâts, rouge à 7000.

## Son : `son.xml`

`outils/son-voiture.sh` donne la liste des moteurs ; `outils/son-voiture.sh "Challenge V8" "Ma voiture" > .../son.xml`
crée le fichier. Il contient tout le moteur simulé : ordre d'allumage, échappement, admission, niveaux. Le changer ne
s'entend que dans cette voiture, et `engine model` ne sert plus. La section `Samples` peut nommer des `.wav` du dossier :
`backfire` (pétarade) et `gear change` (passage de rapport). `shiftTime` sous 0.1 : claquement au passage des rapports,
allumage coupé, à la place de la pétarade enregistrée.

Section `Afterfire`, `kind` : pétarades et flammes. `street` : voiture de série avec catalyseurs, presque rien. `sport` (valeur par
défaut) : quelques crépitements au lever franc, un claquement de temps en temps à la montée des rapports. `race` : échappement
libre, claquements et flammes. Il faut toujours un échappement très chaud, donc une ou deux secondes de plein gaz avant.
`crackle` ne sert plus qu'au claquement des boîtes rapides (`shiftTime` sous 0.1).

Section `Muffler`, facultative : le silencieux. Sans elle, l'échappement reste libre, comme avant.

| Réglage | Valeurs |
| --- | --- |
| `kind` | `street` (deux chambres, feutré), `sport` (une chambre), `race` (presque droit, juste moins criard), `none` |
| `valves` | `yes` : des clapets contournent le silencieux, le son redevient libre |
| `valves open`, en `rpm` | régime d'ouverture (4000). Ils se referment 12 % plus bas |
| `valves full`, en `rpm` | facultatif : régime où ils sont ouverts en grand. Entre les deux, ils s'ouvrent peu à peu. Sans lui, d'un coup |
| `valves throttle`, en `%` | accélérateur à partir duquel ils s'ouvrent (60). Il faut le régime **et** l'accélérateur |
| `engine place` | `front`, `middle` ou `rear` : d'où vient le bruit du moteur, vu de l'extérieur. Sans lui, deviné d'après le poids sur l'avant |

Les clapets bougent en 0,2 s et attendent 0,35 s avant de se fermer, pour ne pas battre à chaque rapport. Vu de dehors, toute voiture
sonne selon l'endroit : échappement net derrière, plus sourd devant, où l'on entend mieux l'admission et le moteur.

## Image : modèle de loin, freins, matières

Tout va dans `Graphic Objects` du fichier de la voiture, ou à côté de ses images. Rien ne change pour une voiture qui ne
déclare rien.

- **Modèle de loin** : section `Ranges`, du plus détaillé au plus léger. `threshold` : taille à l'écran, en pixels par mètre,
  sous laquelle on passe au suivant ; 0 pour le dernier. Vu de la voiture elle-même (pilote, capot, pare-chocs), c'est
  toujours le premier.
- **Freins** : `brake disc 3d` et `brake caliper 3d`, des `.acc`. En **mètres** (pas à l'échelle de la roue), faits pour la
  roue avant gauche : origine au centre de la roue, y vers l'extérieur, x vers l'avant, z vers le haut (dans le `.acc` : x, z, -y).
  Les roues de droite les reçoivent en miroir. Étrier unique : le faire en arrière de l'essieu (x négatif), il est retourné
  à l'arrière. Pour des pièces différentes : `front brake disc 3d`, `rear brake disc 3d`, `front brake caliper 3d`,
  `rear brake caliper 3d`, utilisées telles quelles. Le disque tourne avec la roue, l'étrier non. Le disque rougit dès 450
  degrés environ, sur sa partie extérieure (plus de la moitié de `disk diameter`). Image et couleur du matériau comprises.
  Donner l'un sans l'autre est possible : l'autre garde le dessin plat.
- **Relief et brillance** : pour `cuir.png`, poser à côté `cuir-relief.png` et/ou `cuir-brillance.png`, aux mêmes coordonnées.
  Relief : normal map au format OpenGL (vert vers le haut ; fond 128, 128, 255). Brillance : image grise, noir = mat,
  gris moyen = satiné, blanc = verni comme la carrosserie ; elle remplace alors `spec` et `shi`. Les peintures
  (`voiture-orange.png`) prennent celles de `voiture.png` si elles n'ont pas les leurs. Vaut pour la carrosserie et
  l'habitacle, pas pour le volant, le pilote ni les roues. Il faut « Qualité des effets » au-dessus du minimum dans le launcher.
  Des images de 1024 ou 2048 suffisent.

- **Peinture métallisée** : `metallic paint`, dans `Graphic Objects`. `yes` pour toutes les peintures, ou leurs noms séparés par `;`
  (`gris;bleu`, et `standard` pour celle qui n'a pas de nom). Sans lui, la peinture est unie, sous un vernis.

## Circuits : relief et brillance

La même règle vaut pour les images d'un circuit : à côté de `bitume.png`, poser `bitume-relief.png` et/ou `bitume-brillance.png`. Il faut
« Éclairage de la piste » dans le launcher. Le grain du bitume, le soleil rasant et la route mouillée viennent tout seuls, sur les
parties **grises et à plat** des images dont le nom contient `asphalt`, `road`, `tarmac`, `bitume` ou `concrete-pit`.

## Feux

Section `Light` de `Graphic Objects` dans le fichier de la voiture, une sous-section numérotée par feu. **Accord du 2027-01-01** : ces noms ne
changeront plus. Tout peut être écrit dès maintenant, un moteur plus ancien ignore ce qu'il ne connaît pas.

| `type` | S'allume |
| --- | --- |
| `head1` | feux de croisement. **Éclaire la route** |
| `head2` | feux de route. **Éclaire la route**, plus loin |
| `rear` | position arrière, avec les phares |
| `brake`, `brake2` | au freinage. `brake2` : troisième feu stop |
| `reverse` | en marche arrière. Blanc |
| `indicator left`, `indicator right` | clignotants et feux de détresse. Orange |
| `rain` | feu de pluie ou de brouillard arrière, voir plus bas |
| `drl` | feux de jour, toujours allumés moteur tournant |

| Réglage | Sens |
| --- | --- |
| `xpos`, `ypos`, `zpos` | centre du feu en mètres : x vers l'avant, **y vers la gauche**, z vers le haut. À la surface du verre, ou 1 cm devant |
| `size` | taille du halo, comme avant |
| `width`, `height` | facultatifs, en mètres : la partie éclairée du verre, dessinée à plat sur la carrosserie. Sans eux, un rond de taille `size` |
| `texture` | facultatif : image du dossier de la voiture, **blanche sur fond transparent**, à la forme du feu. Le moteur donne la couleur et l'intensité |
| `yaw`, `pitch` | facultatifs, en degrés : où regarde le verre. 0 : droit devant (ou droit derrière si `xpos` est négatif). `yaw` positif vers la gauche de la voiture, `pitch` vers le haut |

**Feu de pluie (`rain`)** : un réglage de plus, `mode`.

| `mode` | Pour | Effet |
| --- | --- | --- |
| `steady` (par défaut) | voiture de route : feu de brouillard arrière | fixe. 150 à 300 cd sur les vraies (ONU R38) |
| `flash` | voiture de course | 4 Hz, 0,125 s allumé puis 0,125 s éteint : règlement technique LMGT3 2025 de la FIA et de l'ACO, article 7.3.3. Plus fort : 3269 cd pour un feu FIA 8874-2019 (donnée de Lifeline) |

Le moteur fait le reste : rouge, plus fort qu'un feu stop, halo dans l'eau soulevée et la brume, visible de plus loin que la carrosserie (distances estimées). Il s'allume
seul quand il pleut fort (`rainLevel` au-dessus de 1,5) ou que la piste est détrempée, pour les robots et pour le joueur ; la touche F ou un bouton du volant prend la main.
Les feux de la section `Light` sont lus dans l'ordre, 1, 2, 3... : un numéro sauté n'est jamais lu.

L'image est vue de l'extérieur, face au feu : pas de miroir à prévoir pour un feu de gauche, `width` négatif la retourne.

## Rétroviseurs

Trois objets séparés dans le `.acc` de la voiture (et dans celui de l'habitacle s'il y en a un), nommés exactement `retro-centre`, `retro-gauche`, `retro-droit`.
Chacun n'est que la surface réfléchissante. Il manque un objet : ce rétroviseur n'affiche rien, sans erreur.

- **Coordonnées d'image de 0 à 1**, comme le pilote voit le miroir depuis son siège : u = 0 à gauche, u = 1 à droite, v = 0 en bas, v = 1 en haut. Le moteur fait
  l'inversion du miroir : ne pas la prévoir. L'image donnée dans le `.acc` est remplacée.
- Faces visibles depuis le siège du pilote, 1 mm devant la coque du rétroviseur.
- Facultatif, section `Mirrors` de `Graphic Objects`, puis `centre`, `left`, `right` : `yaw` et `pitch` en degrés (0 : droit derrière, `yaw` positif vers la gauche), et `fov`, largeur vue
  en degrés. Sans elle : 24 degrés au centre, et sur les côtés 20 degrés à partir de l'arrière vers l'extérieur (`yaw` de 10 ou -10, `fov` de 20).

## Vue tableau de bord

Section `Dashboard` du fichier de la voiture, à côté de `Driver` et `Bonnet` : `xpos`, `ypos`, `zpos`, place de l'œil en mètres, mêmes axes. Facultatifs : `pitch` (degrés, négatif vers
le bas) et `fov` (degrés, hauteur de l'image). **Écrire `pitch` et `fov` sans `unit`** :
avec `unit="deg"` ils seraient convertis deux fois. De même pour `Mirrors` et `Wipers`. Absente : la place du pilote. Le volant, les mains et le pilote ne sont pas dessinés : tout ce qu'ils cachaient doit être fini.

## Son dans l'habitacle

Section facultative `Cabin` de `son.xml` : l'air de l'habitacle bourdonne à une ou deux notes. `resonance` (Hz, 95 par défaut) et `level` (0.9), puis `resonance 2` et `level 2` (0 : aucune).
Sans mesure, prendre 343 / (2 x longueur de l'habitacle en mètres) et l'écrire comme une estimation. L'écho des murs et des stands est calculé d'après le circuit : ne rien déclarer.

`wall`, dans la même section : fréquence (Hz) à partir de laquelle la paroi de l'habitacle arrête le bruit du dehors, de 6 dB par octave (loi de masse). 400 par défaut, une
voiture ordinaire ; plus haut, moins d'isolant. Ce qui vient du moteur et de l'admission passe deux fois plus haut. Sans mesure, l'écrire comme une estimation.

## Nuit, pluie

- **Cadrans rétroéclairés** : à côté de `cadran.png`, poser `cadran-nuit.png`, aux mêmes coordonnées : ce qui s'éclaire avec les feux, en couleur sur fond **noir**. Ajouté à l'image de
  base, sans dépendre du soleil. Vaut pour toute image de l'habitacle. Sans elle, rien ne s'éclaire.
- **Pare-brise** : objet séparé nommé `pare-brise`, coordonnées d'image de 0 à 1 (u vers la droite, v vers le haut, vu du pilote). C'est là que se posent les gouttes.
- **Essuie-glaces** : section `Wipers` de `Graphic Objects`, une sous-section numérotée par balai : `model` (un `.acc` en mètres, origine sur l'axe, balai au repos), `xpos`, `ypos`, `zpos` (l'axe),
  `xaxis`, `yaxis`, `zaxis` (direction de l'axe, vers l'extérieur de la vitre) et `angle` (balayage en degrés, signe compris, sans `unit`).
  La zone essuyée de `pare-brise` est calculée d'après cette section et le point du balai le plus loin de l'axe : ne rien déclarer de plus.
- La pluie et les gerbes d'eau ne sont pas dessinées à moins de 2,5 m de l'œil dans les vues de l'habitacle.

## Physique, si la vraie voiture l'a

- Appui : `shifting aero coordinate` (avec ou sans s) est maintenant lu : les positions des ailerons partent du milieu de la
  voiture, comme celles des roues.
- Différentiels `1.5 WAY LSD` et `ELECTRONIC LSD` : ils bloquent aussi au lever de pied, réglage `coast max slip bias`.
- Section `Active Aerodynamics` : sa présence suffit. `open drag factor` (0.85), `open front lift factor`, `open rear lift factor`
  (0.6), `brake drag factor` (1.15), `brake front lift factor`, `brake rear lift factor` (1), `min throttle` (0.95),
  `min engine speed` (5500 rpm), `max lateral acceleration` (0.9, en g), `min brake speed` (100 km/h), `move time` (0.3 s).
  Avec trois modèles d'aileron (`Rear Wing Angle`), ils suivent : ouvert, normal, frein.
- Section `Steer` : `rear steer lock` (0 : pas de roues arrière directrices), `rear steer low speed` (50 km/h, à l'opposé
  en dessous), `rear steer high speed` (80 km/h, du même côté au-dessus).
- Turbo, lien rigide avant-arrière (`SPOOL` au centre) et `handbrake clutch` : `contenu/README.md`, « Moteur et transmission ». Avec `turbo pressure`, le
  sifflement du moteur simulé (`blown` = `turbo` dans `son.xml`) suit la vraie pression, et l'anti-lag claque à l'échappement (`Afterfire` : `sport` ou `race`).
- Hybride : `contenu/README.md`, « Hybride ». Le moteur électrique a son propre son (`data/sound/electrique.wav`, fait par `outils/son-electrique.py`), plus fort quand il pousse ou
  freine ; seul dans les stands, c'est tout ce qu'on entend du moteur. Batterie, puissance et énergie du tour sont aussi dans la télémétrie (touche I et fichier `.csv`).
