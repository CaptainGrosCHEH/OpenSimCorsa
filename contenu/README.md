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
- `outils/cockpit.py` : première version de l'habitacle ; les sièges, l'arceau et les matières en viennent encore.
- `outils/magny-cours/` : fabrique le circuit de Nevers Magny-Cours à partir des relevés de l'IGN ; lire son `LISEZMOI.txt`.
  Changer les scripts, pas le `.xml` ni le `.acc` du circuit.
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
3. Il faut aussi l'image du launcher `<circuit>.jpg`, le plan `outline.png` et la ligne des robots.
4. Vérifier : `outils/course-ia.sh track=<circuit> laps=2`, le bouclage de la piste sur la ligne de
   départ, et l'entrée des stands.

Piège : simplix garde sa trajectoire dans `drivers/simplix_common/racinglines/` du dossier du joueur. Après un changement du
tracé, l'effacer, sinon le jeu peut planter au départ.

## Licences

Seulement du contenu libre (Speed Dreams, TORCS, œuvres sous licence libre) ou créé pour ce projet,
avec un `readme.txt` qui donne l'auteur, l'origine et la licence. Rien d'extrait de jeux du commerce,
et pas de vraies marques ni de vrais logos.
