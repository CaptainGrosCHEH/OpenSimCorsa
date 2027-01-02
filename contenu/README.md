# Contenu

Tout ce qui est ici est copié dans les données du jeu à l'installation. Ajouter une voiture ou
un circuit, c'est ajouter son dossier : il n'y a rien à changer dans le code.

| Quoi | Où |
| --- | --- |
| Voiture | `cars/models/<voiture>/<voiture>.xml`, avec son modèle et ses images |
| Catégorie de voitures | `cars/categories/<catégorie>.xml` |
| Circuit | `tracks/<catégorie>/<circuit>/<circuit>.xml` |
| Variante d'une voiture | `variantes/<voiture>/`, avec `base.txt` et seulement ce qui change |

Le nom du dossier et celui du fichier `.xml` doivent être identiques. La catégorie d'une voiture
est indiquée dans son fichier (section `Car`, attribut `category`).

Un fichier de même nom que celui de `speed-dreams-data` le remplace.

Pour essayer sans recompiler, la page CONTENU du launcher accepte un dossier ou un `.zip`
organisé de la même façon.

## Outils

- `outils/voitures.py` : fabrique, à partir de la Cavallo 360 d'origine, sa version réglable au
  garage et la variante GT2.
- `outils/peinture.py` : dessine la peinture de la variante GT2.
- `outils/boxer-rs/` : fabrique la Boxer RS (carrosserie, roues, cockpit, instruments) avec Blender ; `fabriquer.sh` donne
  l'ordre, compter une demi-heure. `depart.acc` est la carrosserie d'origine, `outils/boxer/` sa source (Boxer 96 RSR de
  Speed Dreams). Sa physique est dans `voitures.py`.
- `outils/wrc.py` et `outils/frelon/` : la Frelon WRC (asphalte) et sa variante terre, fiches puis modèle ; `fabriquer.sh` refait tout. Peinture calculée d'après la position de chaque point : pas de raccord.
- `outils/cockpit.py` : première version de l'habitacle ; les sièges, l'arceau et les matières en viennent encore.
- `outils/banc/` : mesure une voiture avec des chiffres (accélération, freinage, appui, virages, son) et photographie ses six vues. Lire son `LISEZMOI.txt`.
- `outils/magny-cours/` : fabrique le circuit de Nevers Magny-Cours à partir des relevés de l'IGN ; lire son `LISEZMOI.txt`.
  Changer les scripts, pas le `.xml` ni le `.acc` du circuit.
- `outils/circuit/ign.py` : donne les adresses des photos, routes et altitudes de l'IGN. Marche partout en France.
- `outils/circuit/essai_ouvert.py` : petite spéciale de terre, de A à B, pour essayer le jeu. Elle n'est pas livrée au joueur.
- `outils/circuit/filmer.sh` : filme un essai, depuis la voiture ou du ciel, et en fait une planche d'images.
- `outils/apercu.py <voiture> [peinture ...]` : dessine les images d'aperçu du launcher.

Les réglages de `voitures.py` réécrivent les `.xml` de la Cavallo 360, de la GT2 et de la Boxer RS :
changer le script, pas ces fichiers.

Pièges : une image nommée `<voiture>-<mot>.png` est prise pour une peinture ; et les limites de la
catégorie (`min`, `max`) l'emportent sur le fichier de la voiture, chercher `insertParamMerge` dans le journal.

## Ajouter une voiture

1. Le plus rapide : une **variante** (`variantes/<voiture>/`), qui reprend le modèle 3D d'une autre avec
   sa peinture, ses réglages et sa catégorie. Modèle : `variantes/gt2-cavallo-360/`.
2. Une voiture complète demande son modèle `<voiture>.acc` (format AC3D ; `sd2-accc` le fabrique
   depuis un `.ac`), l'ombre `shadow.png`, la peinture `<voiture>.png`, l'image d'aperçu
   `<voiture>-preview.jpg`, les roues et les cadrans. Prendre exemple sur
   `speed-dreams-data/data/cars/models/sc-cavallo-360/`.
3. Dans son `.xml` : catégorie, masse, moteur (courbe de couple), boîte, aérodynamique, suspensions,
   pneus (`mu`, largeur, température idéale), freins. La physique est `simuv5` : partir du fichier de la
   Cavallo 360 et viser les chiffres de la vraie voiture (0 à 100, vitesse maximale, freinage, G).
   Les valeurs qui ont `min` et `max` deviennent réglables au garage.
4. Bruit du moteur : section `Sound`, attribut `engine model`, à choisir parmi : Muscle V8, Grand Tourer V12, Grand Prix V10, Aventador SVJ V12, Yamaha R1, 4-Rotor Wankel, Fighter-plane V12, Challenge V8, Nissan 350Z, Turbo Straight-six, Cosworth GMA V12, Aprilia RSV4, Rally Five-cylinder, Supercharged V8, Fart Engine, Flat-plane V8, Exotic V10, Air-cooled Flat-six, Hot Hatch Four, Boxer Four Turbo, Twin-rotor Rotary, 2.0 TSI EA888, VQ35 Trumpet V6, 2 AM Fart Can Civic, VW Type 1 Flat-four, 1.9 TDI, Superbike Four, Street Triple, Ducati Monster 900, KTM 790 Duke, Cruiser V-twin, Two-stroke Dirt Bike, Semi-truck Diesel, Radial Aircraft.
   Sans lui, le jeu prend le plus proche.
5. Vérifier : `outils/course-ia.sh car=<voiture> laps=2` (les robots finissent sans dégâts), puis
   `outils/essai.sh car=<voiture>` et une capture de chaque vue (F2, F3).

## Ajouter un circuit

1. Dossier `tracks/<catégorie>/<circuit>/` : `circuit`, `speedway`, `road`, `dirt`... Modèle :
   `speed-dreams-data/data/tracks/circuit/jarama/`.
2. Le `.xml` décrit le tracé par segments (droites, virages, largeur, pente, bords, vibreurs, stands).
   `sd2-trackgen -c <catégorie> -n <circuit> -a` fabrique le modèle 3D à partir de lui.
3. Il faut aussi l'image du launcher `<circuit>.jpg` et le plan `outline.png`. Les robots calculent leur trajectoire eux-mêmes.
4. Vérifier : `outils/course-ia.sh track=<circuit> laps=2`, le bouclage de la piste sur la ligne de
   départ, et l'entrée des stands.

Piège : simplix garde sa trajectoire dans `drivers/simplix_common/racinglines/` du dossier du joueur. Depuis le 2027-01-01, le jeu la
recalcule si le tracé a changé. Avec une version plus ancienne, l'effacer, sinon le jeu peut planter au départ.

## Méthode générale

Ce qui a marché pour la Boxer RS et pour Nevers Magny-Cours, dans l'ordre. Les deux chapitres au-dessus disent quels fichiers il faut ; celui-ci dit comment bien les faire.

### Pour tout contenu

1. **Lire** `CLAUDE.md`, ce fichier, et les accords avec le moteur : `habillage/COCKPIT.md` (voiture), `travaux/accords-circuit.md` (circuit). Ils évitent d'inventer des noms.
2. **Chercher les sources avant de dessiner**, et les noter tout de suite avec leur adresse et leur date.
   L'ordre de confiance : mesure officielle, règlement ou fiche technique, photo datée, vidéo embarquée, forum. Deux sources qui se contredisent : prendre la plus récente, et le dire.
3. **Tout fabriquer par script**, dans `outils/<nom>/`, avec un `LISEZMOI.txt` et une commande qui refait tout. On corrige le script, jamais le résultat.
   Y ranger aussi les relevés (chiffres, photos libres) : sans eux, personne ne peut refaire le travail. Le dossier `/tmp` disparaît.
4. **Livrer tôt une version qui roule**, même laide, puis l'essayer dans le jeu après chaque étape.
5. **Séparer le mesuré de l'estimé** dans le `readme.txt` et dans le message du commit.
6. **Ce que le moteur ne sait pas faire** va dans `DEMANDES.md`, avec un cas précis : fichier, place, ce qu'on voit, ce qu'on attend. Poser quand même l'objet, le moteur l'allumera ensuite.
7. **Pousser souvent** : `git pull`, puis `git push`. En cas de conflit dans `DEMANDES.md`, garder les deux textes.

### Une voiture

**Sources** : fiche technique du constructeur (masse, répartition, couple, rapports, pneus, freins, appui), essais de presse (0 à 100, 100 à 0, tenue en virage : fastestlaps.com, sport auto,
Car and Driver), forums de propriétaires pour les détails (feux, cadrans, clapets), photos de face, de profil, de dos et du poste de conduite, vidéos embarquées pour le son et la vue.

**Étapes**
1. Partir d'un modèle libre de Speed Dreams de forme voisine, ou d'une variante. Le garder intact dans les outils, avec son auteur et sa licence.
2. Physique dans `outils/voitures.py` : d'abord les chiffres connus (masse, moteur, boîte, pneus, freins, appui), ensuite seulement les réglages.
3. Mesurer avec `outils/banc/mesurer.py` et comparer à la vraie. Régler **dans cet ordre**, car chaque réglage change les suivants :
   masse et couple (100 à 200 km/h, vitesse maximale), appui total puis sa part à l'avant, pneus en virage lent, puis rapide, freins, et enfin barres antiroulis et frein en virage.
   Un bon chiffre lent et un mauvais chiffre rapide : c'est l'appui, pas les pneus.
4. Carrosserie, roues, freins, puis habitacle (`outils/boxer-rs/fabriquer.sh` montre l'ordre). Objets séparés pour tout ce qui bouge ou s'allume : volant, balais, glaces, feux, aiguilles.
5. Instruments (`cockpit.xml`), son (`son.xml`), feux, essuie-glaces, rétroviseurs, cadrans de nuit : `habillage/COCKPIT.md`.
   Calculer la place des feux et des balais sur la carrosserie elle-même (`outils/boxer-rs/equipement.py` envoie un rayon et lit la surface), pas à l'œil.
   Son : partir d'un moteur de la bibliothèque (`outils/son-voiture.sh`), puis cylindres, allumage, échappement, silencieux et clapets de la vraie. Le mesurer avec `outils/banc/son.py`.
6. Peintures, images du launcher, modèle de loin.

**Pièges**
- Une image nommée `<voiture>-<mot>.png` est prise pour une peinture.
- Les limites de la catégorie (`min`, `max`) l'emportent sur la voiture : chercher `insertParamMerge` dans le journal.
- Les images sont décompressées dans la carte graphique : 85 Mo pour une image de 4096 x 4096, 21 Mo en 2048. La Boxer est passée de 543 à 199 Mo sans différence visible (`alleger.py`).
- Changer la place de l'œil montre des défauts cachés : montants, bords noirs, colonne de direction. Regarder toutes les vues après.
- Le volant cache des chiffres : vérifier la vitesse à trois chiffres, et le rapport engagé.
- Ne pas régler au goût : si Sébastien trouve un défaut, chercher d'abord la vraie valeur.
- **Un chiffre de magazine dépend du sol.** La GT3 RS tient 1,16 à 1,18 g sur un essai américain où elle freine aussi moins bien que dans un essai allemand. Ne pas mélanger les deux : régler
  le virage et le freinage d'après le même essai, ou corriger l'écart et le dire.
- **Une vraie voiture ressemblante n'est pas la bonne** : le feu de brouillard est à gauche sur les anciennes 911, au centre sur la 992. Vérifier la génération exacte de chaque source.
- `pitch`, `fov` et les angles s'écrivent **sans `unit`** : avec `unit="deg"`, ils sont convertis deux fois.
- `voitures.py` réécrit aussi la Cavallo 360 : la discussion « moteur » y ajoute des sections (`Dashboard`, `Wipers`). Regarder `git diff` avant chaque commit, rien ne doit disparaître.
- Un son calculé hors du jeu peut mentir : comparer au moins une fois son spectre à celui du jeu (`outils/essai.sh` enregistre dans `.travail/son.raw`).
- La vue de départ d'un essai est celle du précédent : regarder une capture avant de croire une mesure « dans l'habitacle ».
- `opensimracing-game` ne recharge pas les fichiers : les copier, puis relancer.

**Vérifications**
1. `outils/banc/mesurer.py <voiture>` : tableau « mesuré, vrai, source » dans le message du commit.
2. `outils/course-ia.sh car=<voiture> laps=2 number=6`, au sec puis avec `rain=2` : les robots finissent. Comparer les dégâts et les temps avec la version d'avant.
3. `outils/banc/vues.sh` de jour, de nuit (`time=5`) et sous la pluie (`rain=2`) ; F3 et F4 pour l'extérieur. Regarder en taille réelle, pas seulement la planche.
4. `outils/banc/son.py`, puis `outils/niveau-son.py` après un essai.
5. Le volant, la fluidité, l'écoute et Windows ne se vérifient que chez Sébastien : le lui dire.

### Un circuit ou une route

**Sources, en France** (gratuites, Licence Ouverte 2.0) : l'IGN donne presque tout. `outils/circuit/ign.py` écrit les adresses.

| Donnée | Pour quoi | Précision |
| --- | --- | --- |
| BD TOPO | axe des routes, largeur, bâtiments, bords de piste | 1 à 3 m ; la largeur est arrondie, parfois fausse |
| BD ORTHO (photo, 20 cm) | vraie largeur, lignes, vibreurs, bacs, peintures, arbres, couleur du sol | 0,2 à 0,5 m |
| LiDAR HD (50 cm) | **altitude et dévers** | quelques centimètres entre deux points voisins |
| RGE ALTI | terrain autour et horizon jusqu'à 15 km | largement suffisant |

À compléter par : règlement particulier et présentation aux pilotes (postes, pole, entrée des stands, temps intermédiaires), fiche du circuit, et une vidéo embarquée pour tout ce que l'on ne voit pas d'en haut
(hauteurs, murs, panneaux, feux). Comparer les dates : à Magny-Cours, les peintures ont changé de couleur entre la vidéo et la photo.

**Étapes**
1. **Axe** : prendre les deux bords, ou l'axe de la BD TOPO, puis le recaler sur la photo. Le transformer en droites et en arcs (`fit2.py`) et **lisser** : un axe trop fidèle au pixel fait sortir les robots.
2. **Largeur** : la mesurer sur la photo tous les mètres (`bords_photo.py`). Le jeu n'a qu'une largeur principale fixe : le reste va en bordure plate, de la même surface `asphalt`.
3. **Altitude et dévers** : LiDAR HD, à gauche et à droite de l'axe, tous les 50 m ou moins. Ne pas deviner le dévers : une route penche souvent, même en ligne droite.
4. **Bas-côtés** : vibreurs, bacs, dégagements, barrières, en mètres le long de l'axe, dans une table à part (`zones.py`). `strip.py` déroule la photo le long de la piste : on lit les mètres dessus.
5. **Modèle 3D** : le fabriquer avec les mêmes pas que le jeu, puis l'aligner avec `opensimracing-trackgen` (`cale.sh`). L'écart entre ce qu'on voit et ce qu'on roule doit rester sous 1 cm.
6. **Décor** : bâtiments et arbres relevés sur la photo, hauteurs d'après la vidéo. Horizon calculé depuis le vrai relief (`fond.py`), teinte du sol tirée de la photo (`sol.py`).
7. **Images** : bitume long et varié, usure sur la trajectoire, puis `-relief.png`, `-brillance.png` et saisons (`-hiver`, `-automne`, `-printemps`).
8. **Course** : grille, stands, secteurs, feux, panneaux, mâts : `travaux/accords-circuit.md`.

**Pièges**
- Le terminal n'atteint pas l'IGN : ouvrir l'adresse dans le navigateur de la discussion. Une photo est enregistrée, des chiffres sont à recopier dans un fichier. 150 points par demande au plus.
- Une virgule ou un point de trop dans un relevé décale tout le reste : compter les valeurs avant de s'en servir.
- La boucle doit se refermer : répartir l'écart sur toute la longueur, pas sur le dernier virage. Au-delà de 5 km de rayon, mettre une droite.
- Relief du bitume trop fort : on croit rouler sur des cailloux. Le moteur ajoute déjà son grain.
- Le moteur reconnaît le bitume à son nom (`asphalt`, `road`, `tarmac`, `bitume`) et à sa couleur grise : sans cela, ni grain ni sol mouillé.
- Un dégagement en bitume ne doit pas être en `asphalt`, mais en `road1`, sinon il compte comme piste.
- Une `background-sky.png` dans le dossier du circuit remplace l'horizon commun : sans elle, on roule au milieu des montagnes d'un autre pays.
- Longueur différente de l'officielle : mesurer aussi au bord intérieur. À Magny-Cours, 4 445 m au milieu et environ 4 411 m à l'intérieur.
- Anciennes versions du jeu : simplix garde sa trajectoire, voir plus haut.

**Vérifications**
1. `outils/course-ia.sh track=<circuit> number=3 laps=10` : tous au bout, sans gros dégâts. Comparer avec la version d'avant, et avec Jarama, avant d'accuser le circuit.
2. Arrêts aux stands : `laps=28 fuel=300 tyres=300`, et chercher `entering in pit slot` dans `.travail/course.txt`.
3. Départ à feux (`start type=0`), puis lancé (`start type=2`) avec 8 voitures.
4. `outils/circuit/filmer.sh` en vue F2 et F10 : sec, pluie, nuit, hiver. Comparer image par image avec la vidéo du vrai lieu.
5. Essayer le zip depuis le dossier du joueur. Le volant, la fluidité et les vibrations ne se vérifient que chez Sébastien : le lui dire.

### Une spéciale de rallye

Route **ouverte**, de A à B, essayée le 2027-01-01 avec `outils/circuit/essai_ouvert.py` : 2,5 km de terre, 5 m de large, la fin à 1,8 km du début. Le jeu l'accepte.

- **Ordre du tracé** : mur de départ, attente (40 m + 12 m par voiture, 150 m conseillés), départ, spéciale, arrivée, 400 à 500 m pour s'arrêter, mur de fin.
  Cacher les deux bouts par un virage et du décor.
- **Mur en travers de la route** : le jeu n'arrête une voiture que sur les côtés. Après la route, le tracé continue donc en cachette : 30 m, un virage de 270 degrés, et il repasse en travers
  avec une bordure de style `wall`, du côté d'où viennent les voitures. La même chose, à l'envers, avant l'attente. Ne pas dessiner cette queue : mettre à sa place des bottes, un talus ou un camion.
  Essayé avec la voiture du joueur : arrêtée net à 88 km/h, et toujours bloquée après une minute plein gaz ; en marche arrière au départ, bloquée aussi.
- **Départ et arrivée** : section `Rally Stage`, à la racine du `.xml`. `start` et `finish` en mètres depuis le début du tracé, queues comprises. Le launcher cache alors ses deux réglages.
- **Traces de roues** : avec `cars before`, la physique balaie deux bandes à 78 cm du milieu et pousse le gravier à 1,75 m. Les dessiner au même endroit dans l'image de la route (voir `tex.py` de Lannes - Champigny).
  Sans cette section, ils se règlent en % dans la page Course.
- **Mode Rallye obligatoire** : `only` = `yes` dans la même section. Les autres modes sont grisés, avec une phrase qui dit pourquoi.
- **Nombre de voitures** : `max cars` dans la même section, celle du joueur comprise (0 ou absent : pas de limite).
- **Exemple complet** : `outils/lannes-champigny` (Haute-Marne, 4,98 km). Ses scripts se reprennent pour une autre spéciale : axe de la BD TOPO calé sur la photo, altitudes LiDAR, bois lus sur la photo.
- **Peu de voitures** : sur 4,5 m de large, on ne double pas. Conseiller 5 adversaires et 30 s d'écart.
- **Terrain** : `opensimracing-trackgen -a` plante sur une route ouverte. Il fabrique bien la route seule (sans `-a`) ; le terrain se fait par script, comme `outils/magny-cours/build.py`.
- **Terre, neige, glace** : voir « Sols meubles », juste en dessous.
- **Robots** : tous vont bien sur 4,5 m de large depuis le 2027-01-01 (`shadow` se traînait : ses trajectoires pour doubler n'avaient pas la place de la voiture).
- **Axe, largeur, altitudes** : BD TOPO (chemins compris), recalée sur la photo, et LiDAR HD tous les 10 à 20 m. Les bosses et les cassures de pente font le caractère d'une route.

### Sols meubles : terre, gravier, boue, neige, glace

Le **nom** de la matière dit au moteur de quoi il s'agit. Le reste se règle dans `Surfaces`, matière par matière.

| Nom contenant | Sol |
| --- | --- |
| `dirt` | terre dure, avec un peu de gravier dessus |
| `grav` ou `sand`, pour la route elle-même | route de gravier. En dehors de la route : bac à gravier, qui freine beaucoup |
| `snow` | neige ; tassée ou profonde selon `loose depth` |
| `ice` | glace |
| `grass` | herbe |

La **boue** vient toute seule quand il pleut sur la terre.

| Réglage | Sens | Sans lui |
| --- | --- | --- |
| `friction` | 0,80 : adhérence normale de ce sol. Plus ou moins : en proportion | |
| `roughness`, en m | hauteur des bosses (moyenne quadratique). 0,004 : terre lisse ; 0,008 : bonne route ; 0,013 : route abîmée ; 0,040 au plus | 0,002 |
| `loose depth`, en m | épaisseur de gravier ou de neige qui bouge sous le pneu. Dès 0,03 de gravier ou 0,12 de neige, le pneu ne touche plus le dur | terre 0,012 ; gravier 0,030 ; neige 0,02 |
| `roughness wavelength` | ne sert plus sur ces sols : les bosses sont irrégulières, de 60 cm à 10 m, toujours les mêmes au même endroit | |
| `cars before`, dans `Rally Stage` | nombre de voitures déjà passées : deux traces balayées, du gravier au milieu et sur les bords | 0 : route intacte |

Pendant la course, chaque roue balaie le gravier (6 % par passage, estimation), en repousse sur les côtés et creuse des ornières, surtout dans la boue et la neige.

**Adhérence du moteur** (frottement, pneu conseillé par le jeu ; la gomme de la voiture ne compte presque pas) :

| Sol | Pneu de route | Pneu terre | Pneu neige clouté |
| --- | --- | --- | --- |
| terre dure | 0,62 | 0,76 | 0,62 |
| gravier épais | 0,46 | 0,56 | 0,50 |
| boue | 0,34 | 0,52 | 0,46 |
| neige tassée | 0,26 | 0,36 | 0,48 |
| neige profonde | 0,22 | 0,31 | 0,40 |
| glace | 0,08 | 0,10 | 0,30 |

Sources : J. Y. Wong, *Theory of Ground Vehicles* ; essais ESV 98-S2-W-36 et SAE 1999-01-1287 pour le gravier ; Svendenius (Lund) et VTI pour la neige et les clous.
**Estimations** : les pneus terre, la boue avec ces pneus, la neige profonde et les clous de rallye. Une roue bloquée ou en grand angle pousse le gravier devant elle et freine mieux : sur la terre, l'ABS allonge le freinage.

**Écrasement du pneu.** La roue est une vraie masse entre la suspension et un pneu qui s'écrase, et les bosses sont prises sur toute la longueur du contact. Le moteur calcule la raideur avec la pression,
la largeur, le flanc et la jante (formule de Rhyne, *Tire Science and Technology* 33, 2005) : 209 kN/m pour un pneu terre de 15 pouces à 2 bar. On peut la donner, pour chaque roue :
`tyre stiffness` en N/m, `tyre damping` en N.s/m (environ 300 par défaut) et `unsprung mass` en kg (sans lui : `mass` + 15 kg pour le moyeu, l'étrier et la moitié des bras, estimation).

**Dans le fichier de la voiture**, pour chaque roue : `loose mu factor` (pneus meilleurs ou moins bons que la normale sur sol meuble, 1 par défaut) et `studs factor` (clous, 1 : clous de rallye ; environ 0,5 : clous de route).

## Moteur et transmission

Réglages du fichier de la voiture. Sans eux, rien ne change.

### Turbo (section `Engine`)

**Règle : la courbe de couple d'une voiture est donnée à pleine pression.** Le turbo enlève du couple tant que la pression n'est pas là ; il n'en ajoute jamais au-dessus de la courbe.

| Réglage | Sens | Sans lui |
| --- | --- | --- |
| `turbo pressure` | pression maximale, en bar **absolus** (air ambiant = 1). C'est lui qui met le turbo dans la physique | pas de turbo dans la physique |
| `turbo` | `false` : coupé. `true` seul ne change que le son, comme avant | |
| `turbo rpm`, en `rpm` | régime à partir duquel la pleine pression est possible | environ 2900 |
| `turbo lag` | secondes pour avoir 90 % de la pression, pied au plancher, à `turbo rpm`. Plus long en dessous (comme le carré du régime), plus court au-dessus | 0,8 |
| `turbo factor` | part du couple qui vient de la pression, 0 à 0,9 | 1 - 1 / pression : 0,60 à 2,5 bar |
| `turbo restrictor` | bride d'admission, diamètre en mm **sans `unit`**. Demande aussi `capacity` (cylindrée en litres). Elle fait baisser la pression à haut régime ; la courbe de couple doit déjà en tenir compte | pas de bride |
| `anti-lag` | part de la pression gardée pied levé, 0 à 1. Brûle de l'essence, chauffe l'échappement et claque | 0 |

Exemple, WRC 1.6 de 2011 à 2016 : `turbo pressure` 2.5, `turbo restrictor` 33 (règlement FIA) ; `turbo rpm` 3500, `turbo lag` 0.5 et `anti-lag` 0.7 sont des estimations.
Mesuré sur une copie de la Frelon, en 3e : 0,45 s à 3000 tr/min, 0,18 s à 4000 ; un gros turbo ancien (`turbo lag` 1.5, `turbo rpm` 4500) : 1,75 s et 0,9 s.
La pédale reste progressive : le manque ne se sent que si on demande plus que ce que la pression permet.
Source des temps : Honda R&D Technical Review 21-2, figure 3. Bride : débit sonique de l'air, moteur rempli à 95 % et air à 50 degrés (estimations).

### Transmission (section `Drivetrain` et différentiels)

- `SPOOL` dans `Central Differential` : vrai lien rigide entre l'avant et l'arrière. Avant le 2027-01-02, l'arrière était entraîné gratuitement et on ne pouvait pas le bloquer.
- `handbrake clutch` = `yes` dans `Drivetrain` (quatre roues motrices) : le frein à main débraye l'arrière, tout le couple va à l'avant.
- `mechanical trail` dans `Steer` (mm, 20 si absent) : chasse au sol, le poids du volant quand les pneus glissent. Environ rayon de la roue x tangente de l'angle de chasse. Frelon terre : 27 (5 degrés).
- **Plantes** d'un circuit : les objets du `.acc` nommés `FL` suivi d'un numéro, un par bloc d'environ 100 m et par texture. Le réglage « Végétation » du launcher ne dessine les petites (herbe, pierres : côtés de moins de 1 m) que jusqu'à 40, 100 ou 220 m.
- **Copilote** : ses notes viennent de l'axe, de la largeur et des hauteurs du circuit, rien à écrire. La liste est dans le journal du jeu, lignes `Co-driver`.
- `GC height` dans `Car` se compte depuis le bas de caisse : le jeu y ajoute `ride height`. Centre de gravité au-dessus du sol = les deux ensemble.
- `emergency brake pressure` dans `Brake System` : pression du frein à main **levier tiré à fond**. Elle suit le levier, donc viser un peu plus que ce qui bloque l'arrière sur le sol le plus accrocheur. L'ABS n'y touche pas.
- ABS : il n'agit que si `enable abs` vaut `yes` dans `Features` **et** 1 dans le frein de chaque roue. Sinon le jeu affiche « pas d'ABS », et la touche A propose l'aide au freinage (coupée au départ).
- Un `type` de différentiel absent de la liste de la catégorie est remplacé sans message par celui de la catégorie : vérifier `contenu/cars/categories`.

### Hybride (section `Hybrid`)

Une voiture sans `motor power` n'a rien de tout ça. Les valeurs sont **sans `unit`**, sauf les deux vitesses.

| Réglage | Sens | Sans lui |
| --- | --- | --- |
| `motor` | où pousse le moteur : `front`, `rear` ou `gearbox` (à l'entrée de la boîte) | `rear` |
| `motor power` | kW tirés de la batterie, au plus | pas d'hybride |
| `recovery power` | kW rendus à la batterie au freinage, au plus | `motor power` |
| `motor torque` | N.m à l'axe du moteur, au plus | pleine puissance dès le quart du régime maximal |
| `motor ratio` | tours du moteur pour un tour de roue (ou de l'entrée de boîte pour `gearbox`) | 8 (1 pour `gearbox`) |
| `motor max speed`, `unit="rpm"` | régime maximal, au-dessus il ne pousse plus | 25 000 |
| `motor efficiency`, `battery efficiency` | rendements | 0,95 et 0,97, estimations |
| `min speed`, `unit="km/h"` | pas de poussée en dessous, sauf dans les stands | 0 |
| `battery capacity` | kWh utilisables | 1,35 |
| `start charge` | charge au départ, 0 à 1 | 0,8 |
| `battery reserve` | part gardée pour les stands. En dessous, plus de poussée jusqu'à 5 % de plus | 0,10 |
| `energy per lap` | MJ que le moteur peut utiliser par tour | 0 : pas de limite |
| `total power` | kW, moteurs thermique et électrique ensemble. Le thermique laisse sa place à l'électrique | 0 : pas de limite |
| `brake recovery` | `no` : pas de récupération au freinage | `yes` |
| `lift recovery` | kW rendus pied levé, sans frein. Il ralentit la voiture | 0 |
| `electric pits` | `no` : garde le moteur thermique dans les stands | `yes` |

**Freinage** : la pédale donne toujours le même couple. Le moteur en fait une partie, les disques le reste, et ils chauffent moins. Mesuré : 200 à 0 km/h en 139,4 m avec ou sans récupération.

**Stands** : le moteur thermique s'arrête dans la zone à vitesse limitée et redémarre à la sortie, ou si la batterie est vide.

Valeurs des règlements :

| | LMH, moteur à l'avant | LMDh |
| --- | --- | --- |
| `motor` | `front` | `gearbox` |
| `motor power` | 200 (règlement FIA/ACO 2027, article 5.3.2) | 50 (système commun Bosch) |
| `recovery power` | 200 | 200 |
| `min speed` | fixée par la BoP, environ 190 km/h pour Ferrari et Toyota en 2026 | 0 |
| `motor max speed` | 25 000 | estimation |
| `total power` | 500, avec 480 à 520 selon la BoP (annexe 4b) | 500, même courbe (article 5.1.2) |
| `battery capacity` | non trouvée : estimation | 1,35 (WAE) |

Les deux règlements limitent aussi la puissance selon le régime : 246 kW sous 55 % du régime maximal. C'est à mettre dans la courbe de couple du moteur.
Non simulé : les limites d'énergie par relais de la BoP, et les 20 kW au plus sous voiture de sécurité.

## Licences

Seulement du contenu libre (Speed Dreams, TORCS, œuvres sous licence libre) ou créé pour ce projet,
avec un `readme.txt` qui donne l'auteur, l'origine et la licence. Rien d'extrait de jeux du commerce,
et pas de vraies marques ni de vrais logos.
