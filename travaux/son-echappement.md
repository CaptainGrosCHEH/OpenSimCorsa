# Son : ce qui reste à faire

**Étapes 1 à 3 livrées le 2027-01-01** : silencieux, clapets, direction (section `Muffler`, voir `habillage/COCKPIT.md`). Code :
`struct Muffler`, `mufflerValves()`, `propagate()` et `Studio::render()` dans `firing-order.cpp`, `readMuffler()` dans `EngineSynth.cpp`.

**Vérifié depuis** : clapets de la Cavallo à 2920 tr/min et 69 %, d'après la table d'une 360 Modena de 1999 ; GT2 sans clapets, comme la 360 Challenge
(sources dans chaque `son.xml`). **Encore estimés** : longueurs et laine des silencieux, niveau sonore. Il faudrait un enregistrement de la vraie voiture.

**Étapes 4 et 5 livrées le 2027-01-01** : bourdonnement propre à chaque habitacle (section `Cabin`, `habillage/COCKPIT.md`) et écho des murs et des stands
(`EngineSynth::Private::fill`, distances dans `CarSoundData.cpp`). Retard juste (343 m/s) ; **estimés** : ce que renvoie un mur (90 %) ou un grillage (12 %), l'effet d'un mur bas,
ce qui entre dans l'habitacle. Pas encore écouté. Reste : les tunnels et les ponts, que le circuit ne déclare pas.

## Vérifier

- `outils/essai.sh` enregistre `.travail/son.raw` ; `outils/niveau-son.py` donne les niveaux par bande. Comparer avant et après à
  régime égal : moins de 1500-6000 Hz clapets fermés, et le retour de ce niveau à l'ouverture.
- Le volume global doit rester proche : `levelControl` du `Studio` compense une partie des écarts.
- Changer de vue vite avec 7 voitures (`number=7`, F2 et F3) : le moteur a déjà été perdu ainsi. Le journal `.travail/jeu.txt` montre
  `Engine sounds: … voice 1: car …`, et `started again` si une voix a dû être relancée. Le calcul ne doit pas beaucoup monter.
- Les pétarades et flammes dépendent de `Afterfire` et de la physique (`SimEngineBackfire`) : ne pas les augmenter, il en trouvait trop.
- On ne peut pas écouter ici. **La référence est la vraie voiture, pas un goût.** Si Sébastien peut fournir un enregistrement de la vraie
  voiture à régime connu, comparer les spectres.
