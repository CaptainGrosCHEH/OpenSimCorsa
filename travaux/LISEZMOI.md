# Travaux à faire sur le moteur du jeu

Écrits le 2027-01-01 par la discussion « moteur » précédente, pour celle qui prend la suite.

| Travail | Fichier | Dossier de code |
| --- | --- | --- |
| Son : étapes 4 et 5 (1 à 3 livrées) | [`son-echappement.md`](son-echappement.md) | `src/modules/sound/snddefault/` |
| Lumière : la suite (1 à 4 livrées) | [`lumiere.md`](lumiere.md) | `src/modules/graphic/osggraph/` |

**Ordre voulu par Sébastien : une seule discussion fait le son (étapes 1 à 3), puis enchaîne directement sur la lumière (étapes 1 à 3),
sans attendre son accord entre les deux.** Lui envoyer un zip quand le son est fini, continuer, puis un second zip à la fin.

Son, étapes 1 à 3, et lumière, étapes 1 à 4 : livrées. Les deux touchent des dossiers différents : deux discussions peuvent les faire en même temps, chacune sur
une branche à elle (`son` et `lumiere`, parties de `launcher`), fusionnée dans `launcher` quand c'est fini. Les seuls fichiers
communs sont `src/launcher/settings.cpp`, `ci/LISEZMOI.txt` et `habillage/COCKPIT.md`. Une seule à la fois : rester sur `launcher`.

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
