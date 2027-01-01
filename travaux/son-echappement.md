# Son : ce qui reste à faire

**Étapes 1 à 3 livrées le 2027-01-01** : silencieux, clapets, direction (section `Muffler`, voir `habillage/COCKPIT.md`). Code :
`struct Muffler`, `mufflerValves()`, `propagate()` et `Studio::render()` dans `firing-order.cpp`, `readMuffler()` dans `EngineSynth.cpp`.

**Reste à vérifier sur les étapes 1 à 3** : les valeurs de départ (Cavallo : clapets à 4000 tr/min et 60 % d'accélérateur ; GT2 sans clapets)
étaient des estimations de la discussion précédente, sans source. Les confronter à la vraie voiture dont chacune s'inspire
(type de silencieux, longueurs, commande des clapets, niveau sonore homologué), corriger, et citer la source. Ensuite, étapes 4 et 5.

4. **Bourdonnement dans l'habitacle** propre à chaque voiture : une ou deux résonances (fréquence, niveau) au lieu de 95 Hz fixe
   (`Space` dans `firing-order.cpp`, la même pour toutes).
5. **Écho du décor** : murs, stands, tunnels. Un retard et un niveau d'après la distance au mur à gauche et à droite (le
   simulateur connaît les bords de piste). Coupé en rase campagne.

## Vérifier

- `outils/essai.sh` enregistre `.travail/son.raw` ; `outils/niveau-son.py` donne les niveaux par bande. Comparer avant et après à
  régime égal : moins de 1500-6000 Hz clapets fermés, et le retour de ce niveau à l'ouverture.
- Le volume global doit rester proche : `levelControl` du `Studio` compense une partie des écarts.
- Changer de vue vite avec 7 voitures (`number=7`, F2 et F3) : le moteur a déjà été perdu ainsi. Le journal `.travail/jeu.txt` montre
  `Engine sounds: … voice 1: car …`, et `started again` si une voix a dû être relancée. Le calcul ne doit pas beaucoup monter.
- Les pétarades et flammes dépendent de `Afterfire` et de la physique (`SimEngineBackfire`) : ne pas les augmenter, il en trouvait trop.
- On ne peut pas écouter ici. **La référence est la vraie voiture, pas un goût.** Si Sébastien peut fournir un enregistrement de la vraie
  voiture à régime connu, comparer les spectres.
