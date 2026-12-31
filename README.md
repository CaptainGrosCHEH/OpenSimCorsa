# OpenSimRacing

Simulateur de course libre, dérivé de [Speed Dreams](https://www.speed-dreams.net/),
lui-même issu de TORCS. Version personnelle, **sans lien avec l'équipe de Speed Dreams**.

Base : [speed-dreams-code](https://forge.a-lec.org/speed-dreams/speed-dreams-code),
commit `a365c27` du 26 décembre 2026. Instructions de compilation :
[README d'origine](README-speed-dreams.md).

## Ce qui change

- **Launcher** : application à part (`src/launcher`) qui règle la voiture, le circuit, la météo,
  les adversaires, le pilotage et l'affichage, lance la course et montre les résultats. Les
  menus du jeu restent complets.
- **Courses** : week-end complet, course au tour ou au temps, plusieurs catégories dans la même
  course avec classement par catégorie, niveau des adversaires, réseau (hébergée ou rejointe).
- **Météo changeante** : la pluie arrive, s'arrête ou va et vient ; la piste se mouille et
  sèche, les adversaires changent de pneus.
- **Rallye** : spéciales chronométrées avec départ et arrivée séparés, sans copilote.
- **Contenu ajouté** : import d'un dossier ou d'un .zip depuis le launcher.
- **Volant** : assistant dans le launcher ; chaque appareil est reconnu par son nom, quel que
  soit l'ordre donné par Windows. La souris ne pilote pas.
- **Retour de force** : calcul à 500 Hz, envoi au volant par un thread dédié, effets de
  sous-virage, de bosses, de blocage des roues et de résistance à l'arrêt, profils par
  type de volant.
- **Physique** : frein arrière gauche de l'ESP, adhérence selon l'usure des pneus,
  délai de réponse latérale des pneus, même physique à tous les niveaux (les niveaux débutants
  avaient de l'adhérence et de l'appui en plus). Cavallo 360 recalée sur les essais d'une vraie
  Ferrari 360 Modena.
- **Pneus et sols** : sept types de pneus, température de la gomme et de la carcasse, usure,
  asphalte, terre, neige et glace, humidité qui évolue et aquaplaning, freins qui chauffent,
  ABS par roue.
- **Télémétrie** : touche I ou bouton du volant, à l'écran et dans un fichier CSV (pédales, G, suspensions,
  charge, glissement, températures)
- **Sons** : moteur simulé en direct avec [firing-order](https://github.com/Meenic/firing-order)
  de Meenic (licence MIT, voir `src/modules/sound/snddefault/firing-order`).
- **Volant et pédales** : rotation accordée à celle de la voiture avec butée, pédales
  inversables dans le menu avec affichage de leur position.
- **Stabilité** : deux plantages possibles corrigés.

État : le retour de force fonctionne sur un Thrustmaster T300RS. Le réseau n'a été essayé
qu'entre deux jeux sur la même machine.

## Organisation

| Partie | Dossiers |
| --- | --- |
| Launcher | `src/launcher` |
| Moteur | le reste de `src` |
| Contenu | `contenu` (ajouts de ce dépôt) et `speed-dreams-data` (données d'origine) |

Le launcher écrit `config/raceman/launcher.xml` dans le dossier du joueur puis lance
`opensimracing-game --startrace launcher --oneshot`. Il ne partage avec le moteur que ces fichiers.
Le dossier du joueur est `Documents\OpenSimRacing.settings` sous Windows et `~/.opensimracing`
sous Linux. Pour ajouter du contenu : [contenu/README.md](contenu/README.md).

## Code écrit avec une IA

Les modifications de ce dépôt sont écrites avec l'aide de Claude. Le projet d'origine
**refuse les contributions produites avec une IA** (voir [NOAI.md](NOAI.md), qui expose sa
politique et non celle de ce dépôt). Ne lui proposez pas ce code.

## Licence

GPL v2 ou ultérieure pour le code ([LICENSE](LICENSE)). Les autres licences sont décrites
dans le README d'origine. Merci aux auteurs de Speed Dreams et de TORCS.
