# Discussion « circuit », Nevers Magny-Cours : liste du 2027-01-01

Branche `contenu`, dossier `contenu/tracks/circuit/magny-cours/` (et `contenu/outils/magny-cours/`, qui fabrique le circuit : corriger les scripts, pas le résultat).
Tirée de deux vidéos de Sébastien. Le but est le réalisme : photos, vidéos embarquées et données IGN du vrai circuit. **Ce qui vient de Sébastien est marqué (S)**.
Lire d'abord `contenu/README.md` et le `readme.txt` du circuit. Rien dans `src/` : le demander dans `contenu/DEMANDES.md`. La discussion « voiture » travaille sur la même
branche, dans un autre dossier : `git pull --rebase` avant de pousser, et ne pas toucher à `contenu/cars/`.

## Décor

1. **L'horizon est faux** : de hautes collines rocheuses tout autour, avec le fond repris de Jarama (Espagne). La Nièvre est vallonnée, avec des champs et des bois. Refaire le fond
   d'après des photos ou le relief de l'IGN.
2. **Herbe trop jaune et trop unie**, comme un été sec. La rendre plus proche du lieu, et varier.
3. **Bords de piste vides** : vérifier d'après photos les postes de commissaires, panneaux, bâtiments, écrans, lisières et clôtures, et les ajouter.
4. **Grandes surfaces au motif répété** : bitume, gravier, tribunes. Images plus fines et variées, usure de la trajectoire, raccords.

## Piste

5. **(S) Sol mouillé** : le rendu vient du moteur, mais le circuit peut l'aider. Images `-relief.png` et `-brillance.png` pour chaque bitume (`nm-asphalt*.png`), avec la règle de
   `habillage/COCKPIT.md` et de `travaux/lumiere.md` (à vérifier pour les circuits). Chercher où l'eau stagne vraiment.
6. **Lignes et vibreurs** : vérifier d'après photos les lignes blanches des bords, les couleurs et la hauteur des vibreurs, et les dégagements bleus et verts, virage par virage.
7. **Longueur** : 4 453 m dans le jeu, 4 411 m officiels (1 % de trop). Chercher l'écart.
8. **Dévers et bosses** sont estimés (`readme.txt`) : les préciser si une source existe. **Entrée des stands** simplifiée : la refaire comme la vraie.

## Pour la course et la nuit

9. **(S) Portique de départ à cinq feux rouges**, à sa vraie place : section `Track Lights`, rôles de départ, comme dans `speed-dreams-data/.../jarama.xml`. Le circuit n'en a aucun.
10. **(S) Panneaux lumineux des drapeaux**, aux postes de commissaires réels, avec les rôles « post » (jaune, vert, rouge, bleu, blanc). Feux de sortie des stands aussi.
11. **(S) Départ lancé** : vérifier que la grille, la ligne et la voie des stands conviennent à un tour de formation. Grille réelle : écart et nombre de places (8 m aujourd'hui).
12. **Nuit** : vérifier quelles parties du vrai circuit sont éclairées (stands, paddock), et n'éclairer que celles-là.
13. **Saisons** : images d'hiver pour les arbres et l'herbe, quand le moteur saura les choisir.

Points 9 à 11 : les placer dès maintenant est utile, le moteur les allumera ensuite (voir « Accords » dans `travaux/moteur.md`).
