# OpenSimRacing : consignes pour une nouvelle discussion

Jeu de course de Sébastien (GitHub : CaptainGrosCHEH), dérivé personnel de Speed Dreams. Il joue
sous **Windows 11** en 2560x1440 avec un volant Thrustmaster T300RS, un pédalier et un frein à main
Fanatec. Il n'est pas développeur.

- **But du jeu : une simulation automobile réaliste**, pas un jeu réglé selon les goûts de quelqu'un. Physique, son, image et
  retour de force se règlent d'après la réalité : données du constructeur, mesures, enregistrements et vidéos de la vraie voiture.
  Chercher ces sources avant de régler, les citer dans le commit, et dire ce qui reste une estimation. Les réglages de
  confort sont permis dans le launcher, mais la valeur de départ est la plus réaliste. Si une demande s'éloigne du réel, le lui dire.
- Lui répondre **en français**, en le tutoyant, court et en mots simples. Dire honnêtement ce qui
  n'a pas été essayé sur son matériel.
- Il veut un **.zip complet à décompresser et lancer**, pas des instructions de compilation.
- **Ne jamais proposer ces changements au projet Speed Dreams** : il refuse les contributions
  écrites par une IA (`NOAI.md`), et Sébastien le respecte.

## Branches : travailler à plusieurs sans se gêner

| Branche | Rôle | Qui y pousse |
| --- | --- | --- |
| `launcher` | version de référence : code du jeu et du launcher | la discussion « moteur » |
| `contenu` | voitures, circuits, catégories, peintures : dossier `contenu/` seulement | la discussion « contenu » |
| `main` | ancienne version, intacte tant que Sébastien n'a pas validé | personne |
| `donnees`, `freesolid` | sous-modules (`speed-dreams-data`, `freesolid`) | personne |
| `bibliotheques-windows` | bibliothèques compilées pour `outils/windows.sh` | si elles changent |
| `essai-binaires`, `essai-resultat`, `ci-logs` | temporaires, pour l'essai sur Windows | outils |

Règles :
1. La discussion « contenu » ne modifie que `contenu/`. S'il lui faut un changement dans `src/`,
   elle le note dans `contenu/DEMANDES.md` avec un cas précis ; la discussion « moteur » le fait.
2. La discussion « moteur » ne modifie pas `contenu/`, sauf ce fichier de demandes et un réglage que
   la physique impose (elle le dit alors dans le message du commit). Elle répond dans `contenu/REPONSES.md`.
3. Avant de commencer, puis avant de pousser : `git pull --rebase`. Jamais de `push --force`.
   La discussion « contenu » récupère le moteur par `git merge origin/launcher`.
4. Petits commits en français, qui disent ce qui change pour le joueur.
5. Quand le contenu est essayé, et que Sébastien est d'accord : `git merge origin/contenu` dans `launcher`.

## Travaux en attente

`travaux/LISEZMOI.md` : une liste par discussion, « moteur », « voiture » et « circuit ». Chaque discussion ne fait que la sienne.
« Voiture » et « circuit » sont deux discussions « contenu » : même branche `contenu`, dossiers différents.

## Où est quoi

- `contenu/` : contenu ajouté, copié tel quel dans le jeu. **Lire `contenu/README.md`.**
- `speed-dreams-data/` : données d'origine, sous-module, **à ne pas modifier**. Un fichier de même
  nom dans `contenu/` le remplace.
- `habillage/` : nom, logo, icône et textes du jeu, appliqués aux données à l'installation (avant `contenu/`).
  `habillage/logo/dessiner.py` redessine tout. Les auteurs et licences d'origine restent.
- `habillage/cavallo-360/equiper.py` et `habillage/jarama/equiper.py` : fabriquent les modeles et fichiers completes de la Cavallo 360 et de Jarama,
  a partir des originaux. Changer le script et le relancer, jamais le resultat.
- `habillage/COCKPIT.md` : ce qu'une voiture peut déclarer dans son dossier (instruments `cockpit.xml`, son `son.xml`, aéro active,
  roues arrière directrices). Un son ou un instrument ne se met jamais dans `src/` pour une seule voiture.
- `src/launcher/` : launcher (Dear ImGui). `src/modules/simu/simuv5/` : physique (500 Hz).
  `src/modules/graphic/osggraph/` : image. `src/modules/sound/snddefault/` : sons, moteur simulé.
  `src/libs/robottools/rthumandriver.cpp` : commandes du joueur, boîte. `src/libs/tgfclient/` :
  volant, retour de force. `src/modules/userinterface/legacymenu/racescreens/telemetry.cpp` : télémétrie.
- `src/modules/racing/standardgame/racecontrol.cpp` : départs, drapeaux, limites de piste, pénalités, robots qui obéissent.
- `src/libs/tgfclient/french.cpp` : textes français de ce que les données n'ont qu'en anglais.
  `src/modules/graphic/osggraph/Render/OsgParticles.cpp` : fumée, poussière, traces de pneus, flammes.
  `src/modules/graphic/osggraph/Car/OsgCockpit.cpp` : instruments du cockpit.
- `src/modules/userinterface/legacymenu/racescreens/copilot.cpp` : copilote (notes, flèches) ; sa voix se refait avec `habillage/copilote/voix.py`.
- `src/modules/simu/simuv5/` : `surface.cpp` (adhérence des sols, bosses, gravier balayé, ornières), `tumble.cpp` (tonneaux), `engine.cpp` (turbo), `hybrid.cpp` (moteur électrique, batterie).
  Les réglages pour les voitures et les circuits sont dans `contenu/README.md`.
- `ci/LISEZMOI.txt` : notice livrée au joueur, à tenir à jour (touches, réglages).

Retirés le 2027-01-01, un commit chacun : `ssggraph` (ancien moteur d'image) et ses pages de réglages, `urbanski`, `OsgCloud2`, l'ancien code des replays.
De nouveaux replays seront faits à neuf, après le 64 bits. `nfs2ac`, `nfsperf`, `menuview` et `translate` restent dans `src/tools/` mais ne sont plus
livrés (`-DOPTION_EXTRA_TOOLS=ON` pour les compiler). PLIB sert encore à `trackgen`, au son et aux calculs : ne pas le retirer.

## Compiler et essayer (Ubuntu 24.04)

```sh
git clone -b launcher https://github.com/CaptainGrosCHEH/OpenSimRacing   # ou -b contenu
outils/preparer.sh                 # paquets, compilation, installation dans .travail/jeu
outils/course-ia.sh laps=2         # course entre robots : la voiture ou le circuit tient-il la route ?
outils/essai.sh car=sc-cavallo-360 # vraie course avec faux volant, puis captures (voir le script)
outils/telemetrie.py               # vitesses, G, suspensions de cet essai
outils/niveau-son.py               # niveaux du son de cet essai, par bande de fréquences
outils/windows.sh                  # .travail/OpenSimRacing-Windows.zip (64 bits), pour Sébastien
outils/course-wine.sh laps=2       # course entre robots avec ce programme Windows
outils/bibliotheques-windows.sh    # refait les bibliothèques Windows (1 heure, seulement si une version change)
```

Après un changement dans `contenu/` seulement, relancer `outils/preparer.sh` suffit (quelques secondes).

- Le rendu est logiciel dans ces machines (5 à 15 images par seconde) : c'est normal.
- Le jeu Windows est en **64 bits seulement** depuis le 2027-01-01 : plus rien en 32 bits, ni outils ni bibliothèques. `outils/course-wine.sh` lance le vrai .exe ici, avec Wine : à faire avant chaque zip.
  L'essai sur un vrai Windows passe par `.github/workflows/essai-windows.yml` et n'est utile que pour le code.
  Ne plus le lancer de soi-même (Sébastien, 2027-01-01) : il essaie le zip chez lui et signale les soucis.
- L'archive dépasse 100 Mo : elle ne va pas dans le dépôt, on l'envoie dans la discussion.

## Pièges connus

- Les fichiers d'origine sont souvent en ISO 8859-1, parfois en CRLF : garder l'encodage de chacun.
- Le jeu et le dépôt s'appelaient OpenSimCorsa : les anciennes adresses redirigent vers OpenSimRacing.
- Bac à gravier : matière `gravel`, `sand` ou `grasssnd` hors de la piste (`TR_KIND_GRAVEL`) ; elle freine beaucoup.
- Sous Windows, ne pas nommer une variable `near` ou `far`.
- Sous Windows 64 bits, `long` ne fait que 32 bits : ne jamais y ranger une adresse ni une taille (`size_t`, `intptr_t`).
- Ne pas effacer `.travail/jeu` seul : la compilation y a pris la bibliothèque SOLID. Effacer aussi `.travail/linux`.
- Les robots (`axiom`, `simplix`, `shadow`, `dandroid`, `usr`) roulent avec toute voiture, mais leurs
  réglages dépendent de la physique : après un changement de physique ou une nouvelle voiture, faire
  `outils/course-ia.sh` et vérifier qu'ils finissent sans dégâts. Référence sur Jarama (`laps=3`) avec la
  Cavallo 360 : axiom 2 min 02,6 ; simplix 2 min 07,6.
  `dandroid` est irrégulier d'une course à l'autre (dégâts de 30 à 1000) : le lancer plusieurs fois avant de conclure.
- `contenu/outils/banc/` mesure une voiture en deux minutes : à lancer après un changement de physique.
- Joueur : la touche I affiche la télémétrie et l'enregistre dans
  `Documents\OpenSimRacing.settings\telemetrie\*.csv`. Lui demander ce fichier avec une vidéo ;
  sans lui, `outils/lire-video.py` lit les chiffres à l'image. Le son de ses vidéos est enregistré bas
  par OBS : ce n'est pas un défaut du jeu.
