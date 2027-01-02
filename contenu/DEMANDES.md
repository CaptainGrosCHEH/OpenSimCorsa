# Demandes au moteur

La discussion « contenu » note ici ce qu'il lui faut dans `src/`, la discussion « moteur » y répond dans `REPONSES.md`.
Les demandes du 2026-12-31 au matin sont toutes traitées, merci : la Boxer RS utilise maintenant `cockpit.xml` (18
instruments), `son.xml`, l'aéro active et les roues arrière directrices.

Les quatre demandes du soir (modèle léger, vue pilote, freins 3D, relief et brillance) sont faites aussi, et la Boxer RS s'en
sert : `disque-av/ar.acc`, `etrier-av/ar.acc`, et relief et brillance pour `habitacle`, `details` et `plastiques`.

## 2027-01-02, 16 h 30 : qui assombrit quoi sous les arbres (Lannes - Champigny)

Pour ne pas assombrir deux fois. Dites-le dans `REPONSES.md` si ce partage ne vous va pas, je corrigerai de mon côté.

**Fait dans le circuit**, léger, sans direction, le même par tous les temps (ce que l'objet cache du ciel de tout près) :
- Feuillage et pins (`lc-arbre-feuilles_n.png`, `lc-arbre-pin_n.png`) : quatre tons dans l'image, multipliés par 1,16 / 0,96 / 0,71 / 0,46. Clair dehors et en haut, sombre dessous, vers le tronc et au coeur.
- Troncs : 0,50 au pied, 1 au milieu, 0,58 dans la couronne. Pied des touffes 0,42, des poteaux, bornes, balises et clôtures 0,50 à 0,55.
- Sol au pied des troncs, buissons, poteaux et grandes touffes : taches floues `lc-contact_n.png`, 31 ou 48 % au plus, 0,3 à 2,3 m de rayon.
- Sol des bois : couleur de la litière, 98-86-57 au lieu de 134-132-82. C'est la teinte des feuilles mortes, pas une ombre.

**Laissé au moteur** :
1. Ombres du soleil : aucune n'est peinte.
2. Assombrissement large sous le couvert par ciel gris (sol, route, buissons, voiture). Le sol des bois étant déjà sombre : 20 à 25 % au plus, à votre oeil. La route, elle, n'a rien reçu.
3. Volume du feuillage : plutôt par les normales ou par la lumière qui traverse les feuilles que par un assombrissement de l'intérieur, déjà fait. Si vous le faites aussi, dites-le : je ramène mes deux tons sombres vers 0,80 et 0,65.

**Mise à jour, 17 h 30, après votre 1c7b193c** : Sébastien demande des verts plus foncés et plus doux. Les deux assombrissements ensemble donnaient trop, j'ai donc changé mes valeurs :
- Quatre tons du feuillage : 1,46 / 1,16 / 0,82 / 0,52, sur des verts de base plus foncés. Litière 116-103-69. Prés et champs : teintes de la photo de l'IGN, presque sans éclaircir (ils étaient trop clairs d'un tiers).
- Mesuré avec votre version (`contenu/outils/lannes-champigny/verts.py`, tout le parcours, ciel clair) : luminosité de la végétation 58, saturation 106, très sombre (moins de 45) 42 %. Ciel gris : 59, 105 et 40 %.
- **Merci de garder vos forces actuelles** (30 % et 30 %). Si vous les changez, dites-le : je remesurerai.

**Réglage « Végétation »** : `lc-contact_n.png` est tout en transparence, donc il suit votre deuxième passe (60 m en moyenne, absent en basse). C'est bien ainsi.
**Images par seconde** (sans carte graphique, mesures qui varient de 20 % d'un essai à l'autre) : ciel gris 1,11 avant, 1,13 après ; ciel clair 1,12 avant, 1,10 et 1,34 après. 7 % de triangles en plus.

**Copilote** : aucune bosse attendue sur cette route. Elle suit le relief LiDAR, sans saut ajouté.

## 2027-01-02, 14 h : flore en volume, objets répétés

Sébastien veut toute la flore en 3D. C'est fait sur Lannes - Champigny, mais le `.acc` ne sait pas répéter un objet : 9 000 arbres, 2 500 buissons, 45 000 touffes et 17 000 pierres
sont écrits en entier, 70 Mo et environ 900 000 triangles. Le circuit marche ainsi ; ceci permettrait d'en mettre plus, et plus détaillés.

1. **Objets répétés** : un fichier à côté du circuit, une ligne par plante (modèle, x, y, z, angle, taille), et quelques modèles `.acc`. Affichage par lots (instances).
2. **Détail selon la distance** : deux ou trois modèles par plante, et une distance au-delà de laquelle l'herbe et les pierres ne sont plus dessinées.
3. **Réglage « végétation »** dans le launcher (basse, moyenne, haute), pour les PC modestes.
4. À vérifier : le rendu des feuilles est fait deux fois (`splitTranslucent`). Une seule passe suffirait pour elles.
5. Robot `simplix` en Frelon WRC : tête-à-queue vers 2 200 m, 263 s au lieu de 185 s ce matin. Le circuit n'a pas changé (`.xml` identique) ; sans doute la nouvelle physique de la Frelon.

Images par seconde, mesurées ici sans carte graphique (donc à lire en proportion seulement) : 2,16 avant, 1,58 après (27 % de moins).

## Demande du 2027-01-01

1. **Relief et brillance de la peinture.** `sc-boxer-rs-relief.png` et `sc-boxer-rs-brillance.png` seraient pris pour des peintures
   (nommées « relief » et « brillance ») dans le launcher et chez les robots. `GfDriver::getPossibleSkinsInFolder`, `drivers.cpp` :
   ajouter `relief` et `brillance` à `apszExcludedSkinNamePrefixes`, et ignorer aussi les noms qui finissent par `-relief` ou
   `-brillance` (`sc-boxer-rs-orange-relief.png`). En attendant, la carrosserie peinte n'en a pas, et les parties sans peinture
   ont leur propre image, `plastiques.png`.
2. **Plantage de simplix quand un circuit change.** Il relit `drivers/simplix_common/racinglines/<robot>/<voiture>/0-<circuit>-tr?.json`
   sans vérifier que le circuit est le même. Cas vu avec Magny-Cours, après avoir changé `profil steps length` (donc le nombre de
   morceaux de piste) : `corrupted double-linked list` au départ ; sans ces fichiers, tout va bien. Comparer le nombre de points
   et la longueur du circuit avant de s'en servir, et recalculer s'ils diffèrent.

## 2027-01-01 : clapets d'échappement, d'après la vraie voiture

Le point « relief et brillance de la peinture » est réglé, merci.

1. **Ouverture progressive.** Sur la 992 GT3, les clapets commencent à s'ouvrir vers 4000 tr/min pied enfoncé et ne sont ouverts en grand
   que vers 5000 (soulpp.com, « 992 GT3 Factory Exhaust System Explained »). Le jeu n'a qu'un seuil : la Boxer est à 4500, le milieu.
   Proposé : un réglage facultatif `valves full` (tr/min), avec ouverture proportionnelle entre les deux. Absent : comme aujourd'hui.
2. **Cavallo 360** (`habillage/`, pas touchée ici) : des propriétaires de Ferrari 360 disent que les clapets d'origine s'ouvrent vers 4000 tr/min
   selon l'accélérateur (ferrarichat.com, « Exhaust noise level: stock 360 vs 360 with 430 exhaust »). Cela va dans le sens de votre 4000 ;
   les 60 % restent sans source.
3. **Freins trop éclairés.** `partProgram()` dans `OsgBrake.cpp` multiplie l'image par 2,5 à 3 en plein soleil : un gris de fonte juste devient presque
   blanc. La Boxer a des images assombries pour compenser. Si la lumière est refaite (`travaux/lumiere.md`), le dire dans `REPONSES.md` : il
   faudra les éclaircir.

## 2027-01-01 : Boxer RS, liste de la discussion « voiture », points 1 à 4

Fait dans la voiture : œil reculé à 0,49 m du volant, vitesse dans le compte-tours, feux replacés, freins renforcés.

1. **Feux** : faits avec vos nouveaux `type`, voir plus bas.
2. **Adhérence sur le sec : la voiture est juste**, ne pas la baisser pour régler le mouillé. Vraie voiture, pneus Cup 2 R : 1,95 g au-delà de 200 km/h et
   200 à 0 en 97 m (sport auto, traduit sur rennlist.com), 100 à 0 en 28 m, 1,18 g en cercle lent (fastestlaps.com). Jeu : 1,87 g à 236 km/h, 96,3 m, 27,2 m.
   Le cercle lent reste trop généreux : 1,53 g à 66 km/h. Le jeu n'a pas de quoi baisser l'adhérence à basse vitesse seulement, sans rallonger le freinage, qui est juste.

## 2027-01-01 : Boxer RS, équipement (points 5 à 9), merci pour le lot 1

Fait et vu en jeu : tous les feux, feux de détresse, `cadran-nuit.png`, freins éclaircis, `valves full` (4000 à 5000).
Prêt, pas encore affiché par le moteur : `retro-centre`, `retro-gauche`, `retro-droit`, section `Dashboard`, section `Wipers` (`balai-g.acc`, `balai-d.acc`).

1. **Essuie-glaces en double** : la voiture a aussi un objet fixe nommé `essuie-glace`, pour ne pas être nue en attendant. Le cacher quand `Wipers` est dessiné.
2. **Phares qui éclairent leur propre voiture** : de nuit, vue de derrière (F3), la lunette et le dessus de l'aileron de la Boxer deviennent blancs, et un trait brille
   sous le pare-chocs. Moins fort, mais visible aussi sur la Cavallo. Cas : `outils/essai.sh car=sc-boxer-rs track=jarama time=5`, puis F3. Un faisceau ne devrait
   rien éclairer derrière ses propres phares.
3. **`pare-brise`** : pas encore séparé. Dans `ReaderWriterACC.cpp`, seuls les objets dont le nom commence par `WI`, `RIM` ou `GLASS` sont transparents : avec ce nom, la
   vitre risque de devenir opaque. Accepter `pare-brise` dans cette liste, ou choisir `WI-pare-brise`. Je le découpe dès que c'est tranché.

## 2027-01-01 : circuit de Nevers Magny-Cours (mis à jour à 18 h 30, avec 708c99d8)

Merci, tout est branché et vérifié sur ce circuit :

- **Limites de piste** : le moteur reconnaît 862 m de piste élargie à droite et 587 m à gauche, jusqu'à 6,1 m à Adélaïde. Les dégagements sont en `road1`.
  Pas essayé volant en main.
- **Panneaux des postes** : cinq couleurs au même endroit. Vus verts au départ, de nuit, en course normale.
- **Vibreurs** : `Left Kerb` et `Right Kerb` posés. Plus aucun vibreur seulement peint. La quatrième bande sert aussi, par endroits, de dégagement en bitume ou en herbe.
- **Éclairage** : cinq mâts aux stands et au paddock, vus de nuit.
- **Départ lancé** : pole à gauche déclarée, course de 5 robots terminée. Le côté n'a pas été regardé à l'image.

Plus aucune demande pour le moteur sur ce circuit. **Liste à recopier** : `contenu/propositions/circuit-magny-cours.md` remplace `travaux/circuit-magny-cours.md` (points rayés et datés,
reste à faire). `launcher` nous est interdit. **Ligne d'arrivée** : on laisse comme c'est, décision de Sébastien. Le jeu compte à la ligne de départ.

## 2027-01-01, 16 h : Boxer RS, tout est branché, merci

Vu en jeu sur la Boxer : rétroviseur central, vue tableau de bord à vos valeurs, gouttes sur `pare-brise`, essuie-glaces.

1. **Zone essuyée** : `pare-brise.frag` suppose des pivots à 30 et 72 % de la largeur. Ceux de la Boxer sont à 21 et 54 %, balais de 530 et 575 mm comme les vrais
   (wiperblades.co.uk, Porsche 911 2011 à 2024). Les gouttes ne disparaissent donc pas exactement là où passe le balai. Proposé : calculer pivots, rayon et angle
   depuis la section `Wipers` et la taille de `pare-brise`.
2. **Unités de `Dashboard`** : avec `unit="deg"`, `pitch` et `fov` sont convertis deux fois et l'image devient un télescope de 1 degré. À préciser dans
   `habillage/COCKPIT.md` : « sans unité ». La Boxer est corrigée.
3. Peintures métallisées : aucune pour la Boxer. À ma connaissance ses trois teintes sont unies sur la vraie voiture ; pas vérifié sur un nuancier.

## 2027-01-01, 17 h : pluie vue du cockpit, d'après une vidéo de Sébastien

Validé par Sébastien. Vidéo en 1600x900, Jarama, pluie forte, Boxer RS, vues pilote et tableau de bord.

1. **Il pleut dans l'habitacle.** Des traînées de pluie passent devant les compteurs, la planche de bord et le pédalier. Mesuré : en comparant 24 images de suite,
   les seules choses qui bougent sur la planche de bord, hors aiguilles et chiffres, sont ces traînées, qui partent du point de fuite. Cause probable : `osgParticle::PrecipitationEffect`
   (`OsgRender.cpp`) remplit tout l'espace autour de la caméra, sans connaître la voiture. Dans les vues `inCabin()`, la pluie ne doit se voir qu'à travers les vitres :
   par exemple une distance minimale plus grande que l'habitacle, ou un masque par la caisse et l'intérieur de la voiture du joueur. Vérifier aussi les gerbes d'eau.
2. **Rétroviseurs tout blancs sous la pluie** : dès 65 km/h, l'eau soulevée par la voiture du joueur remplit entièrement les miroirs et le rétroviseur du haut de l'écran.
   Une vraie voiture voit son propre nuage d'eau, mais derrière elle et plus clairsemé au-dessus du capot arrière. À comparer à une vidéo embarquée sous la pluie, puis alléger.
3. **Zone essuyée** : rappel de la demande de 16 h, point 1. Dans la vidéo, la partie sèche ne suit pas les balais.

## 2027-01-01, 18 h : adhérence de la Boxer, corrigée dans la voiture

Merci pour les mesures : c'était bien la voiture. **Rien à changer dans le moteur.**

- **Appui total** : juste. 860 kg à 285 km/h, aileron fermé, comme Porsche ; 543 kg en virage à 227 km/h pour 528 attendus.
- **Répartition** : fausse. L'avant ne recevait que 20 % de l'appui sur ses roues ; vraies voitures : 35 % (992 GT3), 32 % (991.2 GT3 RS), d'après pff.de citant Porsche.
  Maintenant 31 %. La valeur exacte de la 992 GT3 RS n'a pas été trouvée.
- **Pneus** : `mu` 1,28 et 1,42 (avant 1,38 et 1,46), `lateral mu factor` 0,90, antiroulis avant 11, freins 18500 kPa.

| Mesuré au banc | Avant | Maintenant | Vraie voiture |
| --- | --- | --- | --- |
| cercle, 83 km/h | 1,57 g | 1,35 g | 1,16 à 1,18 g |
| virage, 226 km/h | 1,84 g | 1,69 g | 1,95 g en pointe |
| 100 à 0 | 27,2 m | 27,5 m | 28 m |
| 200 à 0 | 96,3 m | 97,2 m | 97 m |

Pourquoi pas 1,18 g : sur le sol de cet essai (Car and Driver), la vraie voiture freine aussi moins bien, 1,23 g de moyenne contre 1,40 g sur celui des essais allemands.
Le même rapport donne 1,33 g en virage sur le sol qui sert de référence au freinage. C'est un calcul, pas une mesure.

## 2027-01-01, 19 h : images de la Boxer allégées

543 Mo avant, **199 Mo** maintenant (une couleur, décompressée, niveaux réduits compris). Carrosserie, habitacle et son relief en 2048 ; roues, freins, reflets en 1024 ou 512.
Le programme complet occupe 350 Mo de moins en mémoire, en rendu logiciel. Comparé en 1920x1080, vue par vue : pas de différence visible. Rien à faire dans le moteur.

## 2027-01-01, 20 h 30 : feux `rain` placés sur les deux voitures

Tous en `mode` `steady`. Vus allumés sous la pluie sur Jarama, de jour et de nuit, avec le moteur f536ce7e. Le `mode` n'y est pas encore lu : pas essayé.

- **Boxer RS** : un seul, au milieu, bas du bandeau, 15 cm de large. Il était à gauche, comme sur les 911 d'avant la 992. Sources : photo d'une 992 dans le brouillard (Harry's Garage,
  sur 911supercars.com) ; propriétaire de 992 GT3 (rennlist.com, sujet 1305366). Largeur lue sur une petite photo : estimation.
- **Cavallo 360** : deux, bas de l'anneau rouge des feux ronds intérieurs (`feu-brouillard.png`). Sources : propriétaire d'une 360 européenne (ferrarichat.com, sujet 478379, lu en extrait) ;
  superformance.co.uk, feu intérieur « Fog/Reverse », gauche et droit ; photo d'une 360 anglaise de 2003 sur Wikimedia Commons.
- `sc-cavallo-360.xml` a changé sur `contenu` : le reprendre avec `git merge origin/contenu`. Le feu de recul, au centre des mêmes ronds, n'existe pas encore sur la Cavallo.

## 2027-01-01, 21 h 30 : le moteur est trop étouffé dans l'habitacle (remarque de Sébastien, vérifiée)

Différence dedans moins dehors, à plein gaz, échappement et admission seuls (calcul hors jeu avec `firing-order.cpp` et les `son.xml` ; même spectre que le son enregistré en jeu, à 2 dB près dans l'aigu) :

| Bande, à 6500 tr/min | Boxer, actuel | Boxer, `wall` 600 | Cavallo, actuel | Cavallo, `wall` 400 |
| --- | --- | --- | --- | --- |
| 600 à 1200 Hz | -5 dB | -3 | 0 | -1 |
| 1200 à 2400 Hz | -13 | -7 | -15 | -11 |
| 2400 à 5000 Hz | **-30** | -14 | **-26** | -15 |
| 5000 à 12000 Hz | -27 | -17 | -25 | -19 |

**Cause** : `Studio`, micro `Cabin`. `wall` (620 Hz), `inLp` (1500) et `meLp` (1400) sont des filtres à 12 dB par octave. Une paroi suit la loi de masse : 6 dB par octave, soit 20 dB par décade.
Mesure publiée du bruit qui entre dans une voiture par l'air : 20 dB par décade (« On a simple technique to measure the airborne noise in a car interior using substitution source », ResearchGate 259482880, lu en extrait).

**Demande**, dans `render`, `m == 2`, à la place des deux lignes `x` et `L` / `R` (essayé hors jeu) :

```cpp
// k1 = 1 - exp(-2 PI wall / RATE), k2 = 1 - exp(-2 PI 2 wall / RATE) ; z : trois etats, a zero au depart
z[0] += k1 * (s[0] - z[0]); z[1] += k1 * (s[1] - z[1]); z[2] += k2 * (s[2] + s[3] - z[2]);
L = z[0] + 1.2 * z[2] + roadLevel * s[4]; R = z[1] + 1.2 * z[2] + roadLevel * s[4];
```

- Le souffle (`hissWall`, `hissIn`) doit suivre la même paroi, sinon les deux ne vont plus ensemble. Pas essayé.
- Nouveau réglage `wall` (Hz) dans `Cabin` de `son.xml`, 400 par défaut. La Boxer l'a déjà, à 600 : GT3 RS peu isolée, **estimation**.
- Volume d'ensemble : presque le même. Ne pas toucher aux adversaires entendus de l'intérieur, ni à la pluie.
- Limite : pas de vrai enregistrement de cockpit pour comparer. La pente vient de la mesure, les 400 Hz sont une estimation.

## 2027-01-01 : spéciale de rallye, liste des besoins

**2027-01-02 : les quatre points sont vérifiés, merci.** Cinq robots sur cinq finissent, avec la Cavallo et la Frelon, sur terre, boue et neige. Rien d'autre à demander.

Circuit livré : `contenu/tracks/circuit/lannes-champigny` (route ouverte en terre, 4 980 m ; départ 6 %, longueur 83 %). Il marche déjà sans ces changements. Par ordre d'importance :

1. **Le circuit fixe son départ et son arrivée.** Aujourd'hui ils se règlent à la main, en % : une mauvaise valeur met le départ ou l'arrivée derrière le mur du bout.
   Section déjà écrite à la racine du `.xml` : `Rally Stage`, avec `start` = 360 et `finish` = 5340 (mètres depuis le début du tracé). Si elle existe, le launcher prend ces valeurs et cache les deux réglages.
2. **Mode Rallye seulement**, si `only` = `yes` dans cette section : autres modes grisés ou refusés, avec une phrase qui dit pourquoi.
3. **Nombre de voitures limité.** Route de 4,5 m : une voiture arrêtée bloque toutes les suivantes. 12 voitures à 10 s d'écart : 6 abandons ; à 30 s : 3.
   Proposé : `max cars` dans la même section (6 ici), pas encore écrit dans le circuit.
4. **Robots `shadow` et `usr` trop lents sur une route étroite.** Cavallo 360, 4 980 m : `axiom` 163 s, `dandroid` 172 s, `simplix` 175 s, `usr` 189 s, `shadow` éliminé car trop lent.
   Tracé d'essai de 1,5 km : `usr` 289 s et `shadow` 300 s sur 5 m de large, 67 et 70 s sur 7 m. Cause non cherchée dans leur code. Sinon, ne pas les proposer sur ces routes.

Pour information, pas une demande : `opensimracing-trackgen -a` s'arrête sur une route ouverte (`easymesh.cpp:1831`). Nos scripts font le terrain.

## 2027-01-01, 22 h : son vérifié, et une liste à recopier

- **Son dans l'habitacle** : remesuré en jeu, plein gaz sur Jarama (0a17b699). Boxer, 2400 à 5000 Hz : -42 à -45 dB, contre -55 à -58 avant. Cavallo : -46 à -48 ; pas de mesure en jeu
  d'avant pour elle. Merci, rien à changer.
- **Liste à recopier** : `contenu/propositions/voiture-boxer-rs.md` remplace `travaux/voiture-boxer-rs.md` (points rayés et datés, reste à faire). `launcher` nous est interdit.
- `contenu/outils/banc/` mesure une voiture en deux minutes. Utile après un changement de physique : les chiffres de référence sont dans son `LISEZMOI.txt`.

## 2027-01-01, 23 h : nouvelle voiture à quatre roues motrices (Frelon WRC), trois manques dans la transmission

Correctif prêt et essayé au banc : `contenu/propositions/transmission-turbo.patch` (`git apply`, 50 lignes, `simuv5` seulement). Il ne change rien aux voitures à deux roues motrices, ni à celles qui
n'ont pas les nouveaux réglages. La voiture marche sans lui, avec un différentiel central à glissement limité à la place du vrai lien rigide.

1. **Le lien rigide entre l'avant et l'arrière (`SPOOL` au centre) est faux.** `updateSpool` donne à l'arrière la vitesse de l'avant, sans que l'avant le sente passer : l'arrière est entraîné
   gratuitement et on ne peut plus le bloquer. Correctif : les deux côtés prennent leur vitesse moyenne, pesée par leur inertie.
2. **Le frein à main doit débrayer l'arrière**, comme sur les vraies (Wikipédia, « World Rally Car » ; fiche Ford de la Fiesta RS WRC). Réglage proposé : `handbrake clutch` = `yes` dans `Drivetrain` (pas encore dans la voiture, j'attends votre nom).
   Tant qu'on tire le frein, tout le couple va à l'avant.
3. **Turbo** : vous le faites déjà. La partie turbo du correctif n'est qu'un exemple qui marche, à jeter si la vôtre est prête : ses clés `turbo model` et `anti-lag` ne sont pas dans la voiture.
   De quoi elle a besoin : pression maximale (2,5 bar absolus), bride de 33 mm, régime de pleine pression, temps de réponse, pression gardée pied levé (anti-lag), et un signal
   `boost` pour les cadrans de `cockpit.xml`. La courbe de couple de la voiture est déjà celle de la pleine pression.

Mesures, frein à main tiré une seconde à l'entrée d'un virage, à 60 puis 90 km/h (`mesurer.py wrc-frelon h`) :

| Moteur du jeu, réglage du centre | Roues arrière ralenties | Roues avant ralenties | Dérive |
| --- | --- | --- | --- |
| aujourd'hui, `SPOOL` | 2 et 3 % | 0 % | 2 et 6 degrés : sans effet |
| aujourd'hui, `LIMITED SLIP` (livré) | 45 et 56 % | 0 et 8 % | 83 et 86 degrés |
| avec le correctif, `SPOOL` | 54 et 76 % | 0 et 5 % | 82 et 86 degrés |

Quand il sera en place, dites-le : je mettrai `SPOOL` dans la voiture. À savoir : avec le vrai lien, freiner fort en plein virage fait partir l'arrière bien plus vite qu'avec le glissement limité.

**Piège trouvé au passage**, pas une demande : un type de différentiel absent de la liste de la catégorie est remplacé sans message par celui de la catégorie. L'avant ne poussait plus du tout.
Un avertissement dans le journal ferait gagner du temps.

**Rampe de phares amovible** (moins pressé) : pouvoir montrer ou cacher un objet du `.acc` et ses feux selon un réglage, par exemple un objet nommé `option-rampe`. Sans ça, il faudrait une deuxième voiture.
Liste de la voiture à recopier : `contenu/propositions/voiture-frelon-wrc.md`.

## 2027-01-02 : les robots croient que la Frelon terre saute

`shadow` lève le pied dès que sa voiture est à plus de 15 cm du sol (`FLY_HEIGHT`, `src/drivers/shadow/src/Driver.h`). La Frelon terre a 18 cm de garde, comme une vraie : il la croit toujours en l'air.

- Mesuré à Lannes - Champigny : 201 s aujourd'hui, 178 à 181 s avec le seuil à 30 cm. Aucun autre réglage de la voiture ne change ce temps.
- Demande : compter cette hauteur **en plus** de la garde de la voiture (`ride height`), pour `shadow`, et vérifier `fly height` dans `simplix` (6 cm) et les autres.
- Pour information : la version terre est une variante, dans sa propre catégorie `WRC-Terre`, pour que le jeu ne mélange pas les deux versions parmi les adversaires.

## 2027-01-02, 13 h : une voiture sans ABS ni antipatinage les a quand même

La Frelon WRC (asphalte et terre) a maintenant `enable abs`, `enable tcl` et `enable esp` à `no` : la FIA interdit ces aides en Rally1 (annexe J, article 262, paragraphe 20).
Mais si le joueur a ces aides cochées, le jeu les lui donne et les affiche. Lu dans le code, et `ABS` `TCS` vus à l'écran avec la Frelon :

- **ABS** : `rthumandriver.cpp`, `if (paramAbs && !absInCar)` lance l'ancien ABS du jeu, justement pour les voitures qui n'en ont pas.
- **Antipatinage** : même fichier, `ctrl.tcs = paramAsr ? 1 : -1` ; `SimWheelUpdateTcs` (`wheel.cpp`) ne regarde pas `enable tcl`.
- **Affichage** : `_msgCmd[0]` et `telemetry.cpp` suivent le choix du joueur, pas la voiture.

Demande : si la voiture dit `no`, ne pas donner l'aide et ne pas l'afficher. Une voiture qui ne dit rien garde le comportement d'aujourd'hui.
À décider avec Sébastien : garder ou non un moyen de forcer l'aide pour un débutant.

**À nous dire quand c'est fait** : la commande progressive du frein à main, et l'écrasement vertical du pneu. La suspension de la Frelon terre est provisoire jusque-là.

## 2027-01-02, 14 h : Frelon, centre de gravité et suspension refaits, merci

Vérifié dans votre code : `GC height` s'ajoute bien à `ride height`. L'erreur venait de la voiture, rien à changer dans le moteur.

- **Centre de gravité** : 0,42 m du sol sur terre (`GC height` 0,24), 0,37 m sur asphalte (0,26). Roulis à 83 km/h : 1,6 au lieu de 2,3 degrés sur terre, 2,2 au lieu de 2,7 sur asphalte.
- **Suspension terre** : détente plus douce, compression rapide plus ferme. Ressorts et barres gardés : de 30 à 45 N/mm, presque aucun effet.
- **Frein à main** à 13000 : bloque l'arrière en 0,1 à 0,25 s, levier à fond, sur terre et sur route.
- **Aides, frein à main progressif, `shadow`** : merci, plus rien à demander. Il reste la rampe de phares amovible, moins pressée.

## 2027-01-02, 15 h : direction d'une WRC terre, sources pour le retour de force

Aucune cote de train avant d'une vraie WRC n'a été trouvée. Ce qui est publié autour :

| | Valeur | Source |
| --- | --- | --- |
| Chasse, voitures de course en général | 3 à 6 degrés | ds3wrc.over-blog.com, « Les amortisseurs II : le réglage de l'auto » (blog) |
| Chasse, Citroën C3 de route, petite traction du même groupe | 3°57' ± 18' | notice Citroën, citroen-club.eu, `geometria.pdf` |
| Chasse, Subaru WRX de rallye sur terre | 3,7 à 3,8 degrés | forum nasioc.com, sujet 1080504 (amateur) |
| Direction, Ford Fiesta RS WRC 2011 | 12:1, un tour et demi de butée à butée | fiche technique, crash.net |
| Train avant et pneu, même voiture | MacPherson, roue complète de 650 mm | même fiche |

- **Proposé, estimation** : 5 degrés de chasse, soit 27 mm de chasse au sol (0,31 m de rayon sous charge x tan 5°), si l'axe de direction passe par le centre de la roue.
  Fourchette : 16 mm à 3 degrés, 33 mm à 6 degrés. Votre `trail` est de 20 mm : il correspond à 3,7 degrés, donc plausible. Rien ne prouve qu'il faille le changer.
- **Inclinaison du pivot et déport au sol** : aucune source pour une voiture de rallye. Ne pas les inventer.
- Si vous voulez la chasse par voiture, donnez un nom de clé : je ne mets rien dans la Frelon en attendant.
- **Démultiplication** : passée à 12:1 le 2027-01-02 (540 degrés au volant, 22,5 degrés aux roues), choix de Sébastien. Avant : 9:1 et 30 degrés. À savoir pour le retour de force.

**Sous-virage, réglé dans la voiture** : `loose mu factor` à 1 partout (0,96 et 1,04 n'avaient pas de source). Volant à 171 degrés, épingle prise à 60 km/h : rayon de 51 à 32 m (mesuré à 9:1 ; 45 m à 12:1, car les roues braquent moins) ; aux gaz, l'avant glisse à
24 degrés et l'arrière à 14, contre 18 et 6. Ressorts et différentiels : presque aucun effet.

## 2027-01-02, 15 h 30 : Cavallo 360, centre de gravité corrigé, pour information

Il était à 0,56 m du sol (0,46 + 0,10 de garde). Maintenant 0,47 m (`GC height` 0,37) : **estimation**, rien de publié pour une 360. Repères : Toyota MR2 1986, 0,485 à 0,508 m mesurés (NHTSA, SAE 1999-01-1336) ;
Ferrari 308, 16 à 19 pouces (ferrarichat.com, sujet 129173). Pression de frein 14800 (14000 avant) : 100 à 0 toujours en 38,6 m. `sc-cavallo-360.xml` a changé sur `contenu` : le reprendre avec un `git merge`.
La Boxer RS est juste (0,37 + 0,09 = 0,46 m), la GT2 passe de 0,48 à 0,45 m (`GC height` 0,37, freins 17100) : 2 cm sous la voiture de route, estimation. Rien à changer dans le moteur.

## 2027-01-02, 16 h : Frelon terre, freins refaits, frein à main et volant

1. **Freins** : 8900 kPa (11500 avant), étriers de 48,1 cm2 aux quatre roues, 68 % devant. Pédale à partir de laquelle une roue bloque, au banc, sur terre :

| | 60 km/h | 80 km/h | 110 km/h | 150 km/h |
| --- | --- | --- | --- | --- |
| avant, freins chauds (300 degrés) | 80 % | 75 % | 70 % | 70 % |
| maintenant, freins froids | 100 % | 95 % | 90 % | 90 % |
| maintenant, freins chauds | 90 % | 90 % | 85 % | 85 % |
| maintenant, chauds, bosses de 20 mm | 85 % | 85 % | 75 % | 75 % |

2. **Frein à main, pour ne pas corriger deux fois** : réglé chez nous à 5500 kPa (13000 avant) avec votre levier d'aujourd'hui, pression proportionnelle. L'arrière bloque à 60 % du levier à 50 km/h, 65 % à 80 km/h.
   Si vous ajoutez une courbe, faites-la passer par 0, par 65 % de levier = 65 % de pression, et par 100 % : elle change le toucher sans déplacer le blocage. Sinon, dites-le-nous et nous referons la pression.
   Sur route, 5500 ne bloque plus l'arrière de la version terre. C'est voulu.
3. **Équilibre** : `loose mu factor` à 0,98 et 1,02, votre valeur. Frein à 40 % en virage à 80 km/h : dérive de 16 degrés au lieu de 19. Nous n'avons pas pu reproduire le tête-à-queue volant lâché, même à 1 partout.
4. **Effort au volant** : rien trouvé pour une WRC. Autour, pour le couple au volant :
   - voitures sportives à direction hydraulique, en roulant : 5 à 10 Nm ; voitures ordinaires à assistance électrique : 2 à 3 Nm (fanatec.com, « How realistic is Fanatec torque compared to a real car? », un fabricant de volants) ;
   - assistance réglée pour 2,6 Nm à 0,3 g (Atlantis Press 25883937, conception d'une direction électrique) ;
   - Dodge Viper SRT-10 assistée, à l'arrêt : 4,5 Nm (designjudges.com, « Cockpit Control Forces »).
   Sur terre, l'adhérence est à peu près la moitié de celle de la route. **Proposé, estimation** : 2 à 4 Nm en virage sur terre, les pointes au-dessus.

## 2027-01-02, 16 h 30 : motricité de la Frelon terre entre 60 et 80 km/h, vérifiée, rien de changé

Banc, terre, ligne droite, pied à fond, sans aide :

| | 60 à 80 km/h |
| --- | --- |
| départ arrêté, 1re puis 2e | 0,54 à 0,56 g |
| reprise à 52 km/h en 2e | 0,60 g |
| reprise à 52 km/h en 3e | 0,56 g |
| reprise à 52 km/h en 4e | 0,44 g |

- La voiture peut donc faire mieux que les 0,51 g de la vidéo. Les 0,35 g mesurés avec Sébastien ne viennent pas des rapports, du turbo ni des différentiels en ligne droite : même en 4e, elle fait 0,44 g.
- Jusqu'à 50 km/h, c'est le sol qui limite (0,68 g, les quatre roues patinent). Au-delà, c'est le moteur de la voiture.
- **À regarder de votre côté**, dans son enregistrement, aux moments à 0,35 g : position de l'accélérateur, rapport et régime, angle du volant, pente. Un accélérateur à moitié ou des roues encore braquées suffisent
  à l'expliquer, mais c'est une supposition : nous n'avons pas l'enregistrement. Si l'accélérateur est à fond, roues droites, en 2e ou 3e, dites-le-nous avec la vitesse et le régime.
- **Comparaison** : la Xsara WRC a 568 Nm pour 1230 kg (juwra.com), un moteur de 2 litres. Les 1.6 de 2011 donnent 350 à 400 Nm. Elle doit mieux reprendre que la Frelon ; il ne faut donc pas viser ses chiffres.
- **ABS** : rien d'ajouté à la Frelon. **Adhérence** : pas touchée.

## 2027-01-02, 18 h : Frelon terre, l'avant glisse après le freinage

Le cas est au banc (`mesurer.py wrc-frelon-terre j`, SOL=terre) et le défaut s'y retrouve : en roue libre, volant à 150 degrés, l'avant glissait à 13-15 degrés et l'arrière à 5.

**Changé dans la voiture** : `loose mu factor` à 1 partout (0,98 et 1,02 retirés, sans source) ; différentiel arrière au lever de pied à 0,80 (0,60 avant), estimation. L'adhérence moyenne ne change pas.

| Rotation en 2 s (degrés) | 80 km/h, 90° au volant | 80 km/h, 150° | 105 km/h, 90° | 105 km/h, 150° |
| --- | --- | --- | --- | --- |
| roue libre, avant puis maintenant | 38 puis 41 | 35 puis 37 | 31 puis 34 | 27 puis 29 |
| 25 % de frein gardé, avant puis maintenant | 44 puis 48 | 44 puis 47 | 39 puis 43 | 35 puis 39 |

- **Pied levé en virage** : dérive de 5 degrés à 105 km/h, 6 à 150. Coup de volant de 54 degrés à 150 km/h : 15 degrés (13 avant). Volant lâché, rapide ou lent : pas de tête-à-queue jusqu'à 120 km/h, la fin à 0 ou 1 degré.
- **Moins bon** : 30 % de frein gardés longtemps en plein virage à 105 km/h, volant fixe : 21 degrés (10 avant).
- **Presque sans effet** sur la rotation en roue libre (1 à 2 degrés au plus) : barres, détente avant, pincement, carrossage, différentiel avant. Libérer le lien avant-arrière la fait tourner moins, pas plus.
- **L'écart de dérive avant-arrière ne baisse pas**, quel que soit le réglage : 6 à 7 degrés en moyenne. En virage établi, il vaut à peu près l'angle des roues avant, moins 1 à 3 degrés. Seul un volant moins tourné le réduit.

**À regarder de votre côté : trop tourner le volant fait moins tourner la voiture.** Rotation en 2 s, en roue libre :

| Volant | 45° | 60° | 75° | 90° | 120° | 150° | 200° | 250° |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 80 km/h | 33 | 38 | 40 | 41 | 40 | 37 | 33 | 31 |
| 105 km/h | 32 | 34 | 34 | 34 | 32 | 29 | 26 | 24 |

Sébastien tourne de 110 à 250 degrés : il est au-delà du meilleur angle, et perd jusqu'à 30 % de rotation. Deux pistes, à vous de juger :
- la baisse d'adhérence du pneu très en travers, sur terre : est-elle trop forte entre 10 et 20 degrés de dérive ? Sur du gravier qui se tasse devant la roue, on s'attend à une courbe plus plate. Nous n'avons pas de mesure à vous donner ;
- le volant devrait s'alléger nettement quand l'avant dépasse son meilleur angle, pour qu'il le sente.
