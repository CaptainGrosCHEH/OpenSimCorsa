# Travaux à faire sur le moteur du jeu

Écrits le 2027-01-01 par la discussion « moteur » précédente, pour celle qui prend la suite.

**Listes du 2027-01-01, une par discussion.** Chacune ne fait que la sienne :

| Discussion | Liste | Branche | Dossiers |
| --- | --- | --- | --- |
| Moteur du jeu | [`moteur.md`](moteur.md) | `launcher` | `src/`, `habillage/`, `ci/` |
| Voiture (Boxer RS) | [`voiture-boxer-rs.md`](voiture-boxer-rs.md) | `contenu` | `contenu/cars/` |
| Circuit (Magny-Cours) | [`circuit-magny-cours.md`](circuit-magny-cours.md) | `contenu` | `contenu/tracks/` |

Une seule discussion par liste à la fois. Rayer un point livré (`~~texte~~`), avec la date. Les discussions « voiture » et « circuit » lisent leur liste sur `launcher` et
n'y poussent pas : elles notent ce qui est fait dans le message du commit, et leurs demandes dans `contenu/DEMANDES.md`.

**Accords** (noms d'objets, sections, images) : `habillage/COCKPIT.md` pour la voiture, [`accords-circuit.md`](accords-circuit.md) pour le circuit.

Le moteur a aussi deux restes : [`son-echappement.md`](son-echappement.md) (étapes 4 et 5) et [`lumiere.md`](lumiere.md). Ils passent après `moteur.md`.

## Avant de commencer

1. Lire `CLAUDE.md`, puis le fichier du travail. Une discussion qui fait ces travaux a le rôle « moteur ».
2. **Ne pas toucher à la Boxer RS, ne pas fusionner `contenu`** sans l'accord de Sébastien : il travaille encore dessus.
3. **Le but est le réalisme**, pas ce qui plaît : se régler sur la vraie voiture et la vraie lumière, avec des sources. Sébastien essaie sur
   son PC et signale ce qui ne ressemble pas au réel. Un réglage pour couper ou doser, avec la valeur réaliste au départ.
4. Aucune voiture ne se règle dans `src/` : tout ce qui lui est propre va dans son dossier.
5. Si Git ou `gh` refuse l'adresse OpenSimRacing, essayer l'ancienne : `CaptainGrosCHEH/OpenSimCorsa`.

## Livrer

1. `outils/course-ia.sh laps=2 number=4` : les robots finissent sans dégâts.
2. Mettre à jour `ci/LISEZMOI.txt`, commit en français, `git push` sur `launcher`.
3. `outils/windows.sh` (long, à lancer en arrière-plan ; ne pas modifier le code pendant ce temps).
4. Essai sur un vrai Windows : pousser `.travail/paquet/OpenSimRacing` sans la musique sur `essai-binaires`, en un seul commit
   neuf, découpé (`tar … | xz | split -b 60M - jeu.tar.xz.`) ; c'est la seule branche où `--force` est normal. Puis
   `gh workflow run essai-windows.yml --ref launcher`, et lire `essai.txt` dans la branche `essai-resultat` : tout doit être `OK`.
5. Envoyer le `.zip` dans la discussion, en disant ce qui n'est pas essayé sur son matériel.

## Pièges rencontrés

- Modifier un `.h` pendant une compilation donne un jeu qui plante : attendre la fin, ou `touch` le fichier et recompiler.
- Des fichiers d'essai posés dans `.travail/jeu` partent dans la version Linux : les retirer avant de livrer.
- Ces machines dessinent sans carte graphique : on ne peut mesurer ni la fluidité, ni un défaut propre à son PC.
