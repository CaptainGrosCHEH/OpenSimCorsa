# Discussion « moteur du jeu » : liste du 2027-01-01

Branche `launcher`, dossier `src/` (et `habillage/`, `ci/`). Tirée des remarques de Sébastien et de deux vidéos analysées (Boxer RS, Magny-Cours,
en 1600x900 enregistré, 88 à 150 images par seconde : il reste de la marge). Le but est le réalisme : chercher des sources, les citer.
**Ce qui vient de Sébastien est marqué (S)** ; le reste a été vu dans les vidéos ou le code.

Livrer un zip par lot. Ne modifier ni la Boxer, ni Magny-Cours : leurs discussions s'en chargent, voir « Accords » à la fin.

## Lot 1 : voir et être vu

1. ~~**(S) Feux visibles à travers les voitures**, et même devant les compteurs. Cause probable : `PolygonOffset(-10000, -10000)` dans `Car/OsgCarLight.cpp`, `loadStates()`, qui les fait passer devant tout. Les décoller un peu vers la caméra suffit.~~ (2027-01-01)
2. ~~**(S) Les phares n'éclairent rien**, ni ceux du joueur ni ceux des robots (qui les ont allumés en permanence) : ce sont seulement des images. Ajouter un vrai faisceau sur la piste, le décor et les voitures : code et route, portée et coupure réalistes. Tenir compte du nombre de voitures : au plus près, éclairage complet ; au loin, le halo suffit.~~ (2027-01-01)
3. ~~**(S) Meilleurs feux** : forme du phare au lieu d'un rond, feux de position arrière visibles (presque invisibles aujourd'hui), stop nettement plus fort, clignotants, feu de recul, feu de pluie arrière. Il n'existe que `RM_LIGHT_HEAD1` et `HEAD2` dans `car.h`.~~ (2027-01-01)
4. ~~Phares allumés seuls la nuit et sous la pluie, avec le bouton pour les couper.~~ (2027-01-01)
5. ~~Nuit trop noire : lune, étoiles, horizon. Voir aussi `lumiere.md`.~~ (2027-01-01)
6. ~~Cadrans rétroéclairés quand les feux sont allumés : les chiffres sont illisibles la nuit, seules les aiguilles et l'écran se voient.~~ (2027-01-01)

Reste du lot 1 : les faisceaux n'ont pas d'ombres (un phare éclaire à travers une voiture), ils n'éclairent ni les roues, ni la pluie, ni la fumée, et demandent l'option
« Éclairage de la piste ». Intensités et adaptation de l'œil : estimées, à comparer à de vraies vidéos de nuit.

## Lot 2 : pluie et adhérence

7. ~~**(S) Pas de pluie malgré le réglage.** « Averses » commence toujours au sec : `wanted()` dans `raceweather.cpp`, pluie entre 30 et 65 % d'un cycle de 240 s au moins. Sur 10 minutes, elle arrive à 72 s puis monte en 40 s par niveau ; il avait roulé 73 s. Commencer plus tôt, ou parfois sous la pluie, et annoncer dans le launcher quand elle arrive. Vérifier aussi « Stable » avec pluie, visible dès le départ.~~ (2027-01-01)
8. ~~**(S) Presque aucune différence entre sec et mouillé.** Mesuré sur les vidéos, entre 110 et 160 km/h : virage 1,79 g sec, 1,36 g mouillé (-24 %) ; **freinage 1,53 g sec, 1,44 g mouillé (-6 %)**, et 1,63 contre 1,55 au-dessus de 160. Piste « Mouillé », pneus pluie, à comparer à des slicks medium. Trouver pourquoi le freinage baisse si peu (`surface.cpp`, tableau `Tarmac`, ABS, glissement), puis caler l'ensemble sur des mesures réelles : adhérence, distances de freinage, écart de temps au tour sec et pluie. Le volant doit aussi s'alléger.~~ (2027-01-01)
9. ~~« Mouillé » choisi à la main sèche dès le départ si l'averse n'a pas commencé (constante de 300 s). Le sol choisi doit rester tel quel jusqu'à la pluie, ou sécher à une vitesse réaliste.~~ (2027-01-01)
10. ~~**(S) Sol mouillé laid** : bitume bleu-gris avec un motif répété. Flaques selon le relief, vrais reflets (ciel, voitures, feux), trajectoire qui sèche en premier, traces de pneus dans l'eau, gerbes derrière les voitures qui gênent la vue.~~ (2027-01-01)
11. ~~Bruit de la pluie et de l'eau sous les pneus (rien aujourd'hui), gouttes sur le pare-brise, essuie-glaces.~~ (2027-01-01)

Reste du lot 2 : pas de traces de pneus visibles dans l'eau (la trajectoire qui sèche, si). Les reflets ne montrent que ce qui est à l'écran. Gouttes et balais : voitures qui ont
`pare-brise` et `Wipers`. Le robot dandroid tape un peu les murs sous la pluie. Cause du freinage trop bon sur le mouillé : sur le sec, la Boxer est limitée par ses freins, pas par ses
pneus, et les pneus pluie tenaient trop bien.

## Lot 3 : caméras et rétroviseurs

12. ~~**(S) Vue « tableau de bord »**, sans volant ni pilote. Œil à la place du conducteur, pas collé au pare-brise : compteurs, route et rétroviseur visibles ensemble (le reproche fréquent dans d'autres jeux est une caméra trop avancée). Dans la liste de la touche E, avec réglage de hauteur, d'avance et d'angle de vue. Son et image « dans l'habitacle » (`Camera::InCabin`).~~ (2027-01-01)
13. ~~**(S) Rétroviseurs de la voiture fonctionnels.** Celui de l'habitacle est une plaque grise. Dessiner l'arrière une fois, à l'envers comme un vrai miroir, et l'afficher sur les surfaces déclarées par la voiture, central et latéraux.~~ (2027-01-01)
14. ~~**(S) Rétroviseur virtuel centré en haut**, comme dans iRacing, Assetto Corsa ou Le Mans Ultimate. Une base existe : touche `9`, `SDCarCamMirror`, `getMirrorAllowed()` (selon la vue). La rendre utilisable : toutes les vues de conduite, réglages dans le launcher (oui ou non, taille, hauteur, angle, qualité), bouton du volant possible. Recherche faite : les autres jeux ont un bouton dédié et un réglage de qualité, car l'arrière est dessiné une deuxième fois. Choix proposé : « Aucun, Voiture, Virtuel, Les deux ». Ne pas masquer les messages en haut de l'écran.~~ (2027-01-01)

Reste du lot 3 : dans ses rétroviseurs, le joueur ne voit pas sa propre voiture (custode, aileron). L'image est prise depuis le milieu de la voiture, la même pour les trois.
Une seule vue par écran : pas essayé sur trois écrans.

## Lot 4 : règles de course

15. ~~**(S) Départs au choix dans le launcher.** - *Arrêté, type F1* : cinq feux rouges allumés un par un, extinction après un délai au hasard, départ volé détecté et puni. Feux à l'écran et sur le portique du circuit s'il en a un. - *Lancé* : tour de formation en file ou par deux derrière une voiture de tête ou à vitesse limitée, interdiction de dépasser avant la ligne, feu vert. Les robots doivent tenir leur place : c'est le plus long. - Aujourd'hui : « Prêt », « À vos marques », puis la course démarre.~~ (2027-01-01)
16. ~~**(S) Drapeaux** : jaune (et double jaune) par secteur avec interdiction de dépasser, vert, bleu pour les retardataires, blanc, noir, noir à disque orange, rouge, damier. À l'écran et sur les panneaux lumineux du circuit. Les robots doivent y obéir. Les noms existent (`RM_FEATURE_YELLOW`, `_BLUE`, `_RED`, `_SC` dans `raceutil.cpp` ; rôles `GR_TRACKLIGHT_POST_*` dans `track.h`) mais pas la règle. S'appuyer sur le code sportif de la FIA (annexe H). Voiture de sécurité : ensuite.~~ (2027-01-01)
17. ~~**Sorties de piste** : les gaz bridés à 20 % pendant quelques secondes ne sont pas réalistes. Avertissements, puis pénalité de temps ou passage par les stands (`RM_PENALTY_*` existe). Aucune pénalité si la sortie fait perdre du temps, comme dans un bac à gravier.~~ (2027-01-01)

Reste du lot 4 : pas de drapeau rouge (course arrêtée) ni de voiture de sécurité ; le drapeau noir à disque orange est montré, mais ne pas s'arrêter n'est pas puni. Départs à feux et
lancé : pas en réseau. Tout est dans `racecontrol.cpp`. Estimations : vitesse du tour de formation (110 km/h), écarts entre voitures, ralentissement des robots sous drapeau jaune.

## Lot 5 : affichage

18. ~~Heure fausse avant un départ à minuit (« 00:00.0-1 ») : temps négatif dans `OsgHUD.cpp`, vers la ligne 2014. L'étiquette « Temps » devrait dire « Heure ».~~ (2027-01-01)
19. ~~« DERN. » affiche le tour en cours au lieu du dernier tour.~~ (2027-01-01)
20. ~~« TOUR 1/9:45 » mélange numéro du tour et temps restant : les séparer.~~ (2027-01-01)
21. ~~Pressions en PSI à l'écran, en bar dans la voiture : une seule unité, au choix.~~ (2027-01-01)
22. ~~Télémétrie (touche I) : elle couvre le compte-tours et l'écran de bord. Pouvoir la déplacer ou la réduire.~~ (2027-01-01)
23. ~~Conseils encore en anglais pendant le chargement, police difficile à lire.~~ (2027-01-01)
24. ~~Hiver : arbres et herbe d'été à -1,8 °C. Arbres sans feuilles ou herbe terne selon la saison, pour tous les circuits.~~ (2027-01-01)

Reste du lot 5 : les collines lointaines de l'horizon gardent leurs couleurs d'été. Les pressions de l'écran des réglages d'avant course ne suivent pas le choix bar ou psi.

## Demandes déjà écrites par la discussion « voiture »

Voir `contenu/DEMANDES.md` sur la branche `contenu`, « 2027-01-01 » : ouverture progressive des clapets (`valves full`) et freins trop éclairés (`partProgram()` dans `OsgBrake.cpp`).

## Accords avec les deux autres discussions

**Fixés le 2027-01-01.** Les noms ne changeront plus :
- voiture : `habillage/COCKPIT.md`, « Feux », « Rétroviseurs », « Vue tableau de bord », « Nuit, pluie » ;
- circuit : [`accords-circuit.md`](accords-circuit.md), feux et panneaux, saisons, eau, départ.

## Mémoire et 64 bits (2027-01-01)

- **Fait** : `opensimracing-game.exe` peut utiliser 4 Go au lieu de 2 (`--large-address-aware`). Les images ne restent plus en double une fois dans la carte graphique : le cache des textures
  (`mTextureImageMap`) n'était jamais vidé. `journal.txt` note la mémoire (« Memory ... room for ... ») et les refus d'OpenGL ; après un refus, les lettres et images encore là sont renvoyées
  (`Render/OsgMemory.cpp`). Linux, Boxer à Magny-Cours : 1,9 Go avant, 1,4 Go après.
- **Fait** : `propre.glsl` remplace les valeurs qui ne sont pas des nombres, avant le halo et les reflets (taches noires). Pas reproduit ici.
- **Reste : passer en 64 bits.** Il faut recompiler toutes les bibliothèques de la branche `bibliotheques-windows` (OpenSceneGraph, SDL2, OpenAL, plib, curl...) avec `x86_64-w64-mingw32`,
  puis adapter `outils/windows.sh`, `outils/windows.cmake` et l'essai Windows. Un chantier à part.
