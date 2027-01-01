# Accords entre le moteur et un circuit

**Fixés le 2027-01-01** : ces noms ne changeront plus. Tout peut être écrit dès maintenant, un moteur plus ancien ignore ce qu'il ne connaît pas.
Les relief et brillance des images sont décrits dans `habillage/COCKPIT.md`, « Circuits : relief et brillance ».

## Feux et panneaux : section `Track Lights`

Dans le `.xml` du circuit, à la racine. Une sous-section numérotée par lampe. La section de `jarama.xml` est vide : voici un exemple complet.

```xml
<section name="Track Lights">
  <section name="1">
    <attstr name="role" val="st_red"/>
    <attnum name="index" val="50"/>
    <attstr name="texture on" val="feu-rouge.png"/>
    <attstr name="texture off" val="feu-eteint.png"/>
    <attnum name="red" val="1"/> <attnum name="green" val="1"/> <attnum name="blue" val="1"/>
    <section name="topleft">
      <attnum name="x" val="512.30"/> <attnum name="y" val="88.10"/> <attnum name="z" val="7.40"/>
    </section>
    <section name="bottomright">
      <attnum name="x" val="512.30"/> <attnum name="y" val="87.80"/> <attnum name="z" val="7.10"/>
    </section>
  </section>
</section>
```

Une lampe est un rectangle vertical, donné par deux coins opposés, en mètres dans les axes du circuit (z vers le haut).

| `role` | Lampe | Quand |
| --- | --- | --- |
| `st_red` | feu rouge du portique de départ | allumés un par un, puis tous éteints : c'est le départ. Départ lancé : allumés jusqu'au feu vert |
| `st_green` | feu vert du portique | essais et qualifications, départ lancé |
| `st_green_st` | feu vert du portique | les 30 premières secondes de course |
| `st_yellow` | feu jaune du portique | départ retardé, tour de formation |
| `post_yellow`, `post_green`, `post_red`, `post_blue`, `post_white` | panneau d'un poste de commissaires | drapeau de ce secteur |
| `pit_red`, `pit_green`, `pit_blue` | sortie des stands | fermée, ouverte, voiture en piste qui arrive |

- **`index` des feux de départ** : le plus grand s'allume en premier. Cinq feux : 50, 40, 30, 20, 10, de gauche à droite. Deux lampes de même `index` s'allument ensemble.
- **`index` des panneaux** : pair ou impair. Deux lampes du même poste, l'une paire et l'autre impaire, clignotent en alternance.
- **Secteur d'un panneau** : le moteur le trouve d'après sa place. Il couvre la piste jusqu'au panneau suivant. Ne rien déclarer.
- Un panneau moderne montre toutes les couleurs au même endroit : mettre une lampe par couleur, avec les mêmes coins. Éteintes, une seule se voit.
- Un circuit sans cette section reste jouable : feux et drapeaux s'affichent alors à l'écran seulement.

## Saisons

À côté de `herbe.png` : `herbe-hiver.png`, `herbe-automne.png`, `herbe-printemps.png`, aux mêmes coordonnées et de préférence à la même taille. L'image sans suffixe est l'été. Une saison sans image :
le moteur ternit lui-même l'herbe et les arbres, reconnus à leur nom (`grass`, `herbe`, `tree`, `arbre`, `bush`, `forest`).

## Eau

L'eau suit le relief **de la piste** (pente et dévers) : elle s'écoule du haut vers le bas. Pour une cuvette connue, `bitume-flaques.png` à côté de `bitume.png` : image grise, blanc là où l'eau stagne.

## Grille et départ lancé

Rien de nouveau à déclarer : le moteur se sert de la section `Starting Grid` et de la ligne de départ. Le tour de formation part de la grille.

## Où mettre les images des lampes

Dans le dossier du circuit, à côté du `.xml`. Sinon le jeu les cherche dans `data/textures`. Le haut de l'image est au coin `topleft`.
