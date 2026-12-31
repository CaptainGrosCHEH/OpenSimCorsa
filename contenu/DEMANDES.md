# Demandes au moteur

La discussion « contenu » note ici ce qu'il lui faut dans `src/`, la discussion « moteur » y répond.
Une ligne par demande : date, ce qui manque, comment le voir, puis « fait » avec le commit.

- 2026-12-31 : `outils/preparer.sh` n'installe pas `libutf8proc-dev`. Sur une machine neuve, cmake s'arrête
  sur « Could NOT find utf8proc ». L'ajouter à la liste des paquets.
- 2026-12-31 : **son de la Boxer RS.** Aucun moteur de `firing-order` ne correspond : le six à plat existant est
  refroidi par air, 3,6 L, coupé à 7600 tr/min. Dans `EngineSynth.cpp`, `specOf()`, ajouter à la liste de
  `fo::makeEngines()` le moteur ci-dessous (essayé : sa courbe de couple a la forme de la vraie, à 10 % près).
  Une fois fait, mettre `GT Flat-six 4.0` dans `contenu/outils/voitures.py` (réglage `engine model`) et relancer
  ce script. Pas avant : un nom inconnu donne le Muscle V8.

```cpp
    fo::EngineSpec s;

    // Bore, stroke, compression and speeds are the published ones. Valve timing and pipes are tuned
    // so that the simulated torque has the shape of the real one: 465 N.m at 6300 rpm, 386 kW at 8500.
    s.name = "GT Flat-six 4.0";
    s.blurb = "4.0 L water-cooled flat-six, six throttles, 9000 rpm";
    s.reductionStart = true; s.startFast = 300; s.startFlare = 1.1; s.startOpen = 1; s.startBypass = 0.4; s.startLoud = 2.8;
    s.cyl = fo::layout(fo::even(6), {0, 1}, {0.455, 0.458, 0.452, 0.460, 0.454, 0.457});
    s.litres = 3.996; s.boreStroke = 102.0 / 81.5; s.compression = 13.3;
    s.idle = 900; s.redline = 9000; s.inertia = 0.12;
    s.breath = 1.435; s.evo = 123; s.evc = 392; s.ivo = 330; s.ivc = 601;
    s.friction = 0.62; s.burnDur = 56; s.burnVar = 0.025; s.walls = 0.91;
    s.headerDia = 0.047;
    s.exhaust = {{0.53, 0.0584, 12000, 0.98}, {0.45, 0.125, 5500, 0.95}, {0.39, 0.0631, 11000, 0.98}};
    s.crossAfter = 1; s.crossMix = 0.5; s.steep = 1.2; s.crackle = 0.35; s.catalyst = 0.6;
    s.runnerLen = 0.319; s.plenum = 6; s.inLevel = 0.50; s.mechLevel = 0.22; s.gearWhine = 0.15;
    s.block = {{1150, 2500, 4500}};
    s.mass = 1450; s.vmax = 296; s.gears = 7; s.spread = 4.46; s.shiftTime = 0.08;
    s.grip = 1.15; s.pedalTime = 0.10;
```

- 2026-12-31 : **appui mal placé sur toutes les voitures.** Le code cherche « shifting aero coordinates »
  (`PRM_AEROTOCG`, car.h), les voitures et les catégories écrivent « shifting aero coordinate », sans s. L'option
  n'est donc jamais active, et l'appui s'applique environ 20 cm trop en arrière. Accepter les deux noms. La Boxer RS
  a déjà le bon. Effet sur la Cavallo 360 et la GT2 : plus de charge à l'avant à haute vitesse, à revérifier.
- 2026-12-31 : différentiel « 1.5 WAY LSD » et « ELECTRONIC LSD », `SimDifferentialUpdate` : au lâcher de gaz
  (`DrTq` négatif), le biais va à la mauvaise roue, il augmente l'écart de vitesse au lieu de le réduire. La Boxer RS
  reste donc en « LIMITED SLIP », sans blocage au frein moteur.
- 2026-12-31 : **aéro active** (Boxer RS). La vraie ouvre son aileron en ligne droite et le redresse au
  freinage. Il faudrait : traînée et appui réduits quand les gaz sont à plus de 95 %, le régime au-dessus de
  5500 tr/min et l'accélération latérale sous 0,9 g ; traînée augmentée au freinage à plus de 100 km/h.
- 2026-12-31 : **roues arrière directrices** (Boxer RS) : environ 2 degrés, à l'opposé de l'avant sous 50 km/h,
  dans le même sens au-dessus de 80 km/h.
