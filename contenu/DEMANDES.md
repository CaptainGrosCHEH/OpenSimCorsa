# Demandes au moteur

La discussion « contenu » note ici ce qu'il lui faut dans `src/`, la discussion « moteur » y répond.
Une ligne par demande : date, ce qui manque, comment le voir, puis « fait » avec le commit.

Demandes du 2026-12-31, nées de la Boxer RS (`contenu/cars/models/sc-boxer-rs/`) et d'une vidéo de Sébastien :
6 minutes à Jarama, T300RS, boîte manuelle aux palettes, ABS, antipatinage coupé en route. Par ordre d'importance.
La discussion « contenu » n'a rien changé dans `src/`.

## 1. Coup de gaz automatique au rétrogradage

- **Vu** : à 1,5 g en virage, passage de 2e en 1re à 71 km/h. Accélérateur à 0 %, régime de 4964 à 5865 au lieu
  des 8200 imposés par la 1re : les roues arrière glissent, dérive de 0,9 à 31 degrés en 0,8 s, tête-à-queue.
- **Cause probable** : `rthumandriver.cpp`, « automatically adjust throttle when auto-shifting ». Le coup de gaz existe, mais il ne dure
  que `clutchTime`, tiré de `shift time` : 0,05 s pour cette voiture. C'est trop court pour faire monter le moteur.
- **Demande** : à la descente, avec l'embrayage automatique, garder l'embrayage ouvert et les gaz ouverts jusqu'à ce que
  le moteur soit au régime du nouveau rapport (à 5 % près, 0,35 s au plus). La montée reste à `shift time`.
- **Essai** : 2e à 71 km/h, 1,5 g, rétrograder sans toucher aux gaz : la dérive ne doit pas dépasser 5 degrés.

## 2. Rétrogradage demandé un peu trop tôt

- **Vu** : « Trop vite pour rétrograder » au moins 6 fois en 2 tours, souvent à quelques km/h près.
- **Où** : `downshiftAllowed()`, `rthumandriver.cpp`.
- **Demande** : garder la demande 0,5 s et passer le rapport dès que c'est permis. Le message ne s'affiche que si le délai est écoulé.

## 3. Le vernis de carrosserie est appliqué à l'habitacle

- **Vu** : une grande bande blanche en travers de la planche de bord quand le soleil est devant.
- **Cause** : `SDCarShader` porte sur tout `car_shaded_body`, avec `specularColor` 0.8 et `smoothness` 300 fixes. Dans `car.frag`,
  `smoothness*specularColor*pow(cosTh,smoothness)` vaut jusqu'à 240 : du blanc pur, même sur du tissu. S'y ajoutent
  30 % de reflet du ciel.
- **Demande** : tenir compte du matériau (`gl_FrontMaterial.specular` et `shininess`), ou ne pas mettre le vernis sur les
  objets dont le nom commence par `HABITACLE`, `DASH`, `INTRUBBER` ou `INTUPPER`. Les matériaux de la Boxer RS sont déjà
  justes : « tissu » (aucun reflet) et « satin » (0,22, 40).

## 4. Son de la vue capot

- **Vu** : la vue capot a le son de la vue extérieure (mêmes fréquences dans la vidéo), au même niveau.
- **Où** : `EngineSynth.cpp`, `v.studio->mic` : `Bonnet` et `Outside` donnent tous deux 0. `synth.place` est juste.
- **Demande** : un son propre au capot, selon la place du moteur (`Engine`, `position` : `front`, `mid`, `rear`...).
  Moteur arrière : échappement plus faible (environ -5 dB) et moins d'aigus, vent plus fort qu'à l'extérieur, bruit de
  roulement. Moteur avant : admission et mécanique au premier plan. Garder des niveaux différents entre les vues.

## 5. Retour de force en virage rapide

- **Vu** : 85 à 98 % de la force maximale entre 1,3 et 1,6 g. On sent mal venir la limite.
- **Demande** : pour une même force générale, laisser environ 15 % de marge à la charge maximale des pneus avant (la
  Boxer RS a 409 kg d'appui à 200 km/h), par exemple en arrondissant le haut de la courbe au lieu de le couper.

## 6. Écrans et voyants du cockpit

Aujourd'hui, seuls le volant et deux aiguilles peuvent bouger. L'habitacle est prêt : il manque de quoi dessiner dessus.

**Demande** : une section `Graphic Objects/Cockpit Displays` dans le fichier de la voiture, lue par `OsgCar.cpp`, avec pour
chaque affichage : `type`, `xpos`, `ypos`, `zpos` (centre, mêmes axes que `Tachometer Needle` : y vers la gauche),
`width`, `height`, `angle` (inclinaison autour de l'axe y), couleur, et `min` / `max` si besoin. Texte en `osgText`,
voyants en petits rectangles. Affichés seulement dans la vue pilote, hors du vernis (voir 3).

| Affichage | Type proposé | xpos | ypos | zpos | Taille (m) |
| --- | --- | --- | --- | --- | --- |
| Rapport engagé, bas du compte-tours | `gear` | 0.446 | 0.292 | 0.700 | 0.022 |
| Vitesse en chiffres, cadran de gauche | `speed` | 0.446 | 0.413 | 0.728 | 0.060 x 0.024 |
| Barre de 10 diodes au-dessus du compte-tours | `shift lights` | 0.455 | 0.292 | 0.804 | 0.110 x 0.006 |
| Écran central | `screen` | 0.452 | 0.000 | 0.706 | 0.256 x 0.104, incliné de 7 degrés |
| Voyants, sous les cadrans, un tous les 2 cm | `lamp` | 0.438 | de 0.352 à 0.232 | 0.650 | 0.012 x 0.010 |

- **Écran central** : température (bande et cœur) et pression des 4 pneus, température des 4 freins, essence en litres et en
  tours, tour en cours, dernier et meilleur, usure.
- **Diodes** : vertes, jaunes puis rouges de 80 à 98 % du limiteur, clignotement bleu au-delà.
- **Voyants** :
  - ABS et antipatinage : éteints en temps normal, orange clignotant quand ils agissent (`brake.ABS` < 1,
    `tcsFactor` < 1), orange fixe quand le joueur les a coupés ;
  - frein à main : rouge ; essence : orange sous 5 litres ; limiteur : rouge ;
  - moteur : orange si les dégâts dépassent 3000, rouge au-delà de 7000 ;
  - phares : vert.
- Quand c'est fait, le dire ici : la discussion « contenu » ajoutera la section au fichier et enlèvera le logo fixe du
  cadran de gauche et de l'écran.

**En plus, si c'est simple** : un vrai rétroviseur central. La glace est dans l'objet `HABITACLE_s_1`, centre
x 0.191, y 0, z 1.062, taille 0.216 x 0.052.

## 7. Son du moteur et claquement au passage des rapports

`git apply contenu/propositions/son-boxer-rs.patch` (`firing-order` reste
intact). Il ajoute deux choses, essayées en jeu :
1. le moteur `GT Flat-six 4.0` : le six à plat existant est refroidi par air, 3,6 L, coupé à 7600 tr/min ;
2. le claquement à la montée des rapports : allumage coupé 60 ms, gaz ouverts, et le mélange non brûlé explose à
   l'échappement. Pour toutes les voitures dont le moteur a `shiftTime` sous 0,1 s.
Une fois fait, mettre `GT Flat-six 4.0` dans `contenu/outils/voitures.py` (réglage `engine model`) et relancer
ce script. Pas avant : un nom inconnu donne le Muscle V8.

Sébastien l'a essayé : « on est pas mal ». Le correctif est aussi recopié à la fin du fichier qu'il transmet.

## 8. Physique et outils

- **appui mal placé sur toutes les voitures.** Le code cherche « shifting aero coordinates »
  (`PRM_AEROTOCG`, car.h), les voitures et les catégories écrivent « shifting aero coordinate », sans s. L'option
  n'est donc jamais active, et l'appui s'applique environ 20 cm trop en arrière. Accepter les deux noms. La Boxer RS
  a déjà le bon. Effet sur la Cavallo 360 et la GT2 : plus de charge à l'avant à haute vitesse, à revérifier.
- différentiel « 1.5 WAY LSD » et « ELECTRONIC LSD », `SimDifferentialUpdate` : au lâcher de gaz
  (`DrTq` négatif), le biais va à la mauvaise roue, il augmente l'écart de vitesse au lieu de le réduire. La Boxer RS
  reste donc en « LIMITED SLIP », sans blocage au frein moteur.
- **aéro active** (Boxer RS). La vraie ouvre son aileron en ligne droite et le redresse au
  freinage. Il faudrait : traînée et appui réduits quand les gaz sont à plus de 95 %, le régime au-dessus de
  5500 tr/min et l'accélération latérale sous 0,9 g ; traînée augmentée au freinage à plus de 100 km/h.
- **roues arrière directrices** (Boxer RS) : environ 2 degrés, à l'opposé de l'avant sous 50 km/h,
  dans le même sens au-dessus de 80 km/h.
- `outils/preparer.sh` n'installe pas `libutf8proc-dev`. Sur une machine neuve, cmake s'arrête
  sur « Could NOT find utf8proc ». L'ajouter à la liste des paquets.
