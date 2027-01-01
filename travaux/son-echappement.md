# Son : un vrai échappement

Demande de Sébastien : « le son du moteur sort brut, mais dans la réalité l'échappement joue un rôle aussi ».
Étapes 1 à 3 d'abord, à livrer ensemble ; 4 et 5 ensuite, s'il est content.

## Ce qui existe

- `firing-order/firing-order.cpp` (bibliothèque MIT) simule les cylindres, les collecteurs et les tuyaux : `EngineSpec`,
  `PipeSpec { len, dia, lossHz, gain }`, classe `Engine`, échappement par banc de cylindres (`Bank`). Les jonctions et le bout du
  tuyau sont vers la ligne 1290 : chaque `Bank` a ses `pipes`, `tip` et `air`. Attention, ce code tourne deux fois
  (`noiseOnly`) : une fois pour le son, une fois pour le souffle à retirer. Un filtre ajouté doit avoir un état pour chacun.
- `Studio` (vers la ligne 2310) fait la prise de son : `mic` 0 dehors, 1, 2 cabine. `s[0]`, `s[1]` échappement, `s[2]` admission,
  `s[3]` mécanique. `Space` : sol, petit espace, et une résonance de cabine fixe à 95 Hz, la même pour toutes.
- `EngineSynth.cpp` : 3 voix au plus (les voitures les plus proches, la voiture suivie toujours en premier), sur leur propre fil.
  `OpenalSoundInterface.cpp`, `updateSynth()` choisit les voitures. `EngineFile.h` : liste des réglages lus dans `son.xml`.
- Son d'une voiture : `son.xml` dans son dossier. Cavallo : `habillage/data/cars/models/sc-cavallo-360/`, GT2 :
  `contenu/variantes/gt2-cavallo-360/`. Une voiture sans fichier prend un moteur de la bibliothèque.

**Le manque** : Cavallo et GT2 n'ont que deux tuyaux droits (0,84 m et 0,46 m, diamètre 0,06 m), presque sans perte. Aucun
silencieux, donc un échappement quasi libre, le même pour la voiture de route et celle de course.

## À faire

1. **Silencieux.** Entre le dernier raccord et la sortie. Deux effets : des chambres (changements de section, qui renvoient une
   partie de l'onde : une chambre se fait déjà avec un `PipeSpec` large et court) et de la laine (perte qui augmente avec la
   fréquence). Types proposés : `street`, `sport`, `race`, `none`. Garder les coups des cylindres nets à bas régime.
2. **Clapets.** Un passage qui contourne le silencieux, ouvert selon le régime et l'accélérateur, avec une ouverture
   progressive (environ 0,2 s) et un écart entre ouverture et fermeture pour ne pas battre. `startBypass` et `bypassRev` font déjà
   une chose proche au démarrage : s'en inspirer.
3. **Direction.** Derrière, l'échappement domine ; devant, l'admission et la mécanique, échappement plus sourd. Angle
   entre l'axe de la voiture et la caméra, à passer dans `SynthInput`, lissé pour ne rien entendre sauter. En vue pilote : pas
   de changement. Tenir compte de la place du moteur (avant, milieu, arrière).
4. **Bourdonnement dans l'habitacle** propre à chaque voiture : une ou deux résonances (fréquence, niveau) au lieu de 95 Hz fixe.
5. **Écho du décor** : murs, stands, tunnels. Un retard et un niveau d'après la distance au mur à gauche et à droite (le
   simulateur connaît les bords de piste). Coupé en rase campagne.

Section proposée dans `son.xml`, facultative :

```xml
<section name="Muffler">
  <attstr name="kind" in="street,sport,race,none" val="sport"/>
  <attstr name="valves" in="yes,no" val="yes"/>
  <attnum name="valves open" unit="rpm" val="4000"/>
  <attnum name="valves throttle" unit="%" val="60"/>
</section>
```

Réglages prévus : Cavallo `sport` avec clapets, GT2 `race` sans clapets. Sans cette section, **le son d'une voiture ne change pas**. Décrire
la section dans `habillage/COCKPIT.md`, et prévenir la discussion « contenu » dans `contenu/REPONSES.md` : elle choisit pour la
Boxer. `outils/son-voiture.cpp` écrit les `son.xml` : lui ajouter la section. Dans le launcher, rien de prévu, sauf s'il le demande.

## Vérifier

- `outils/essai.sh` enregistre `.travail/son.raw` ; `outils/niveau-son.py` donne les niveaux par bande. Comparer avant et après à
  régime égal : moins de 1500-6000 Hz clapets fermés, et le retour de ce niveau à l'ouverture.
- Le volume global doit rester proche : `levelControl` du `Studio` compense une partie des écarts.
- Changer de vue vite avec 7 voitures (`number=7`, F2 et F3) : le moteur a déjà été perdu ainsi. Le journal `.travail/jeu.txt` montre
  `Engine sounds: … voice 1: car …`, et `started again` si une voix a dû être relancée. Le calcul ne doit pas beaucoup monter.
- Les pétarades et flammes dépendent de `Afterfire` et de la physique (`SimEngineBackfire`) : ne pas les augmenter, il en trouvait trop.
- On ne peut pas écouter ici. Lui demander une vidéo d'une voiture dont il aime le son, puis comparer les spectres.
