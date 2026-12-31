# Équiper une voiture : instruments, son, options de physique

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
`oil temperature`, `lap time`, `last lap`, `best lap`, `lap`, `position`, `brake bias`, `air temperature`.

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
