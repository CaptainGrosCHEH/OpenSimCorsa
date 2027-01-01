# Discussion « voiture », Boxer RS : liste du 2027-01-01

Branche `contenu`, dossier `contenu/cars/` (et `contenu/outils/boxer-rs/`, `contenu/outils/banc/`). Tirée de deux vidéos de Sébastien. Le but est le réalisme : partir de la vraie
911 GT3 RS, avec des sources. **Ce qui vient de Sébastien est marqué (S)**. Rien dans `src/` : le demander dans `contenu/DEMANDES.md`.

**État au 2027-01-01, 22 h : liste terminée**, tout est poussé sur `contenu`. Ce qui reste est à la fin.

## Points de la liste

1. ~~**Le volant cache le premier chiffre de la vitesse**~~ : fait le 2027-01-01 (5889bd18). Œil et volant à leur vraie place.
2. ~~**L'écran central est caché par les affichages du jeu**~~ : rien à changer dans la voiture, c'est au moteur.
3. ~~**(S) Feux**~~ : fait le 2027-01-01 (21558a19, e48565df). Vraies formes, clignotants, recul, troisième stop. Feu de brouillard au centre du bandeau, comme la 992.
4. ~~**Adhérence et freinage**~~ : fait le 2027-01-01 (fcc254d6). L'appui était juste mais mal réparti : 20 % sur l'avant au lieu d'environ 32. Virage lent 1,35 g, 100 à 0 en 28 m.
5. ~~**(S) Rétroviseurs**~~ : fait le 2027-01-01 (5410c1cd). Centre et gauche vus en jeu, **pas le droit**.
6. ~~**(S) Vue sans volant**~~ : fait le 2027-01-01 (2485ac32), validée par Sébastien.
7. ~~**Cadrans rétroéclairés la nuit**~~ : fait le 2027-01-01 (21558a19).
8. ~~**Essuie-glaces**~~ : fait le 2027-01-01 (c897b802). Balais de 530 et 575 mm, comme les vrais.
9. ~~**Images des freins à éclaircir**~~ : fait le 2027-01-01 (21558a19).

## Fait en plus

- ~~Images trop lourdes~~ : 543 Mo avant, 199 après, même aspect (2485ac32).
- ~~Feux de brouillard de la Cavallo 360~~ : deux, comme la 360 européenne (e48565df).
- ~~**(S) Son étouffé dans l'habitacle**~~ : mesuré ici (974f7d54), corrigé par le moteur (0a17b699). Remesuré en jeu : 12 à 13 dB d'aigus rendus sur la Boxer. Sébastien a validé
  le son calculé hors du jeu, pas encore celui du jeu.
- ~~Banc d'essai rangé dans le dépôt~~ : `contenu/outils/banc/`. ~~Méthode générale~~ : `contenu/README.md`.

## Reste à faire

- Chez Sébastien : adhérence en virage lent, effort au volant, son dans le jeu. Rien de tout cela n'a été essayé avec un volant ni sous Windows.
- Regarder en jeu le rétroviseur droit, et les feux de recul.
- Sources à trouver : part de l'appui avant de la 992 GT3 RS (31 % est une estimation), largeur du feu de brouillard, isolation de l'habitacle (`wall` 600), bourdonnement de l'habitacle.
- Frein léger en plein virage vers 105 km/h : la voiture dérive jusqu'à 14 degrés au banc, sans partir en tête-à-queue. À comparer à une vraie GT3 RS.
- Cavallo 360 : 0 à 100 en 5,9 s au banc. Le départ du banc est mauvais ; 100 à 200 en 9,6 s. À comparer à des essais. Feu de recul absent, au centre des feux ronds intérieurs.
