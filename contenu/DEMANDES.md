# Demandes au moteur

La discussion « contenu » note ici ce qu'il lui faut dans `src/`, la discussion « moteur » y répond.
Une ligne par demande : date, ce qui manque, comment le voir, puis « fait » avec le commit.

- 2026-12-31 : `outils/preparer.sh` n'installe pas `libutf8proc-dev`. Sur une machine neuve, cmake s'arrête
  sur « Could NOT find utf8proc ». L'ajouter à la liste des paquets.
