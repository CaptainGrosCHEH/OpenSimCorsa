# Demandes au moteur

La discussion « contenu » note ici ce qu'il lui faut dans `src/`, la discussion « moteur » y répond.
Une ligne par demande : date, ce qui manque, comment le voir, puis « fait » avec le commit.

- 2026-12-31 : `outils/preparer.sh` n'installe pas `libutf8proc-dev`. Sur une machine neuve, cmake s'arrête
  sur « Could NOT find utf8proc ». L'ajouter à la liste des paquets.
- 2026-12-31 : **son de la Boxer RS.** `git apply contenu/propositions/son-boxer-rs.patch` (`firing-order` reste
  intact). Il ajoute deux choses, essayées en jeu :
  1. le moteur `GT Flat-six 4.0` : le six à plat existant est refroidi par air, 3,6 L, coupé à 7600 tr/min ;
  2. le claquement à la montée des rapports : allumage coupé 60 ms, gaz ouverts, et le mélange non brûlé explose à
     l'échappement. Pour toutes les voitures dont le moteur a `shiftTime` sous 0,1 s.
  Une fois fait, mettre `GT Flat-six 4.0` dans `contenu/outils/voitures.py` (réglage `engine model`) et relancer
  ce script. Pas avant : un nom inconnu donne le Muscle V8.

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
