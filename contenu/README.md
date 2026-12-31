# Contenu

Tout ce qui est ici est copié dans les données du jeu à l'installation. Ajouter une voiture ou
un circuit, c'est ajouter son dossier : il n'y a rien à changer dans le code.

| Quoi | Où |
| --- | --- |
| Voiture | `cars/models/<voiture>/<voiture>.xml`, avec son modèle et ses images |
| Catégorie de voitures | `cars/categories/<catégorie>.xml` |
| Circuit | `tracks/<catégorie>/<circuit>/<circuit>.xml` |
| Variante d'une voiture | `variantes/<voiture>/`, avec `base.txt` et seulement ce qui change |

Le nom du dossier et celui du fichier `.xml` doivent être identiques. La catégorie d'une voiture
est indiquée dans son fichier (section `Car`, attribut `category`).

Un fichier de même nom que celui de `speed-dreams-data` le remplace.

Pour essayer sans recompiler, la page CONTENU du launcher accepte un dossier ou un `.zip`
organisé de la même façon.

## Outils

- `outils/voitures.py` : fabrique, à partir de la Cavallo 360 d'origine, sa version réglable au
  garage et la variante GT2.
- `outils/peinture.py` : dessine la peinture de la variante GT2.
