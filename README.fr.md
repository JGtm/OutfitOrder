# Outfit Order

![Outfit Order : la tenue 3 reste la tenue 3](docs/poster.jpg)

**Les tenues, dans l'ordre voulu.** Mode histoire uniquement.

- **Dans la roue des objets, les tenues du coffre restent à leur place.** Dans le jeu, la tenue portée saute en première position et
  toutes les autres se décalent. Avec ce mod, la tenue 3 reste la tenue 3.
- **Ou un tri, avec un seul bouton :** alphabétique, date d'ajout ou dernière portée. Jason et Lucia ont chacun leur ordre.
- **Dans la garde-robe, la page « Tenues enregistrées » est rangée par ordre alphabétique.**
- **Compatible avec les mods de Vausito** pour agrandir le coffre et pour enregistrer plus de tenues, avec des noms libres ([détails](#compatibilité)).

*[English version](README.md)*

| Avec la tenue 3 portée, sur 5 tenues | Ce que montre la roue |
|---|---|
| Le jeu | **3**, 1, 2, 4, 5 |
| Avec Outfit Order | 1, 2, **3**, 4, 5 |

## Trier les tenues

![La roue des objets sur une tenue, avec le tri en cours en bas à droite](docs/wheel.jpg)

Roue ouverte sur les tenues, **cliquer sur le stick droit** pour passer à l'ordre suivant, ou appuyer sur **T** au clavier. La touche et l'ordre en cours s'affichent en bas à droite de l'écran, au-dessus des commandes du jeu, et
la tenue choisie reste la même. **Jason et Lucia ont chacun leur ordre.**

| `sort_jason`, `sort_lucia` | Ordre |
|---|---|
| `trunk` | Celui du coffre (par défaut) |
| `name` | Alphabétique |
| `added` | L'ordre dans lequel les tenues ont été mises au coffre, la plus ancienne d'abord |
| `worn` | La dernière portée d'abord |

`plugins\OutfitOrder.ini` garde le choix. Il contient aussi `reverse_jason=1` et `reverse_lucia=1` pour inverser un ordre, `stick=0` pour ne pas utiliser
le stick droit, `key=t` pour la touche du clavier (une lettre, un chiffre, ou `none`), et `prompt_x=98.2`, `prompt_y=93` pour la place de la commande à l'écran (son bord droit et son milieu, en pourcentage). Un changement dans ce fichier compte dans les deux secondes.

- Le mod note les ajouts et les tenues portées, pour chaque personnage, à partir de son installation. Les tenues déjà là partent dans l'ordre du coffre.
- Une tenue compte comme portée quand la roue s'ouvre alors qu'elle est portée.
- Une tenue sans nom dans le jeu passe à la fin de l'ordre alphabétique.

### Dans la garde-robe

La page « Tenues enregistrées » de la garde-robe est rangée par ordre alphabétique, pour Jason et pour Lucia : les tenues enregistrées d'abord, celles sans nom ensuite, puis les emplacements vides.
Un changement se voit à l'ouverture suivante de la garde-robe. `wardrobe=0` dans `OutfitOrder.ini` remet l'ordre du jeu, sans toucher au tri de la roue.

### Dans les réglages du jeu

Avec Native Settings 0.2.2 ou plus récent, ajouter cette section dans un `tab` de `NativeSettings.xml`, les deux mods étant dans le
même dossier :

```xml
<section label="Outfit Order">
  <row label="Tenues de Jason" help="Ordre des tenues du coffre dans la roue. Compte dans les deux secondes."
       mode="restart" file="OutfitOrder.ini" key="sort_jason" kind="choice" default="trunk">
    <choice value="trunk" label="Coffre" />
    <choice value="name" label="Alphabétique" />
    <choice value="added" label="Date d'ajout" />
    <choice value="worn" label="Dernière portée" />
  </row>
  <row label="Tenues de Lucia" help="Ordre des tenues du coffre dans la roue. Compte dans les deux secondes."
       mode="restart" file="OutfitOrder.ini" key="sort_lucia" kind="choice" default="trunk">
    <choice value="trunk" label="Coffre" />
    <choice value="name" label="Alphabétique" />
    <choice value="added" label="Date d'ajout" />
    <choice value="worn" label="Dernière portée" />
  </row>
  <row label="Ordre inversé pour Jason" help="Retourne l'ordre choisi."
       mode="restart" file="OutfitOrder.ini" key="reverse_jason" kind="toggle" default="0">
    <choice value="0" label="Non" />
    <choice value="1" label="Oui" />
  </row>
  <row label="Ordre inversé pour Lucia" help="Retourne l'ordre choisi."
       mode="restart" file="OutfitOrder.ini" key="reverse_lucia" kind="toggle" default="0">
    <choice value="0" label="Non" />
    <choice value="1" label="Oui" />
  </row>
  <row label="Garde-robe alphabétique" help="Range les tenues enregistrées par nom. Compte à l'ouverture suivante de la garde-robe."
       mode="restart" file="OutfitOrder.ini" key="wardrobe" kind="toggle" default="1">
    <choice value="0" label="Non" />
    <choice value="1" label="Oui" />
  </row>
</section>
```

## Compatibilité

Ces deux mods de Vausito ne sont pas nécessaires, mais vont bien avec celui-ci :

| Mod | Ensemble |
|---|---|
| [Extended Trunk Outfits](https://github.com/Vausito/extended-trunk-outfits) (plus de 5 tenues dans le coffre) | Les tenues en plus gardent leur place dans la roue et sont triées avec les autres. Utilisés ensemble en jeu avec la 1.1.0 et la 1.1.1. La 1.1.2 n'a pas été essayée en jeu avec ce mod ; elle change seulement la façon dont l'autre mod trouve le script du jeu. |
| [More Saved Outfits and Rename](https://github.com/Vausito/more-saved-outfits-and-rename) (jusqu'à 31 tenues enregistrées, noms libres) | Les noms saisis servent à l'ordre alphabétique, dans la roue et dans la garde-robe, et les emplacements en plus sont triés aussi. Utilisés ensemble en jeu avec la 1.2.0. |

## À savoir

- La roue s'ouvre toujours sur la tenue portée.
- Dans l'ordre du coffre, le jeu range une nouvelle tenue à la première place vide : si la tenue 2 est retirée puis
  qu'une autre est ajoutée, la nouvelle prend la deuxième place.
- Seuls la roue et l'ordre de la page « Tenues enregistrées » changent. La sauvegarde et les fichiers du jeu ne sont pas modifiés, et le mod peut être retiré à tout moment.
- Il ne change ni les tenues enregistrées, ni le nombre de tenues du coffre.

## Installation

Il faut GTA VI 1.0.2.1 avec VODKA et [VISE](https://github.com/letilav0/VISE) (cette version a été jouée avec VISE 0.9.10).

Mise à jour depuis la 0.1.0 : copier les deux dossiers par-dessus les anciens fichiers. L'ordre reste celui du coffre tant qu'aucun autre n'est choisi ; seule la garde-robe est triée dès le départ.

Télécharger le zip dans les [versions publiées](https://github.com/JGtm/OutfitOrder/releases). Jeu fermé, copier ses dossiers
`plugins` et `scripts` à côté de `vodka.exe`. Le script affiche l'icône du stick dessinée par le jeu ; sans lui, le mod dessine un bouton simple. Les tenues gardent l'ordre du coffre tant qu'aucun autre n'est choisi.

Pour le retirer, supprimer `outfit_order.asi`, `outfit_order.log`, `outfit_order_history.txt` et `OutfitOrder.ini` du dossier `plugins`, et `outfit_order.luau` du dossier `scripts`.

## Si cela ne marche pas

Ouvrir `plugins\outfit_order.log`. « checked OK » veut dire que la correction est en place. Si le script du jeu n'est pas
celui que le mod connaît (autre version du jeu, ou autre mod au même endroit), le mod ne change rien et le dit.

Si les tenues restent à leur place mais ne se trient pas, chercher les lignes qui commencent par « sorting: ». Le tri demande un
VISE récent (interface 1.8 ou plus).

## Fonctionnement

Le script du jeu liste les tenues du coffre dans l'ordre, mais insère celle qui est portée au début. Le mod lui fait
l'ajouter à sa place normale : six octets en mémoire, à deux endroits, une fois le script chargé depuis 5 secondes. Toute
la fonction est contrôlée avant et après.

Pour trier, 36 octets de plus dans la même fonction font donner la liste au mod, qui range les mêmes éléments dans un autre
ordre. Le stick droit fait la même chose avec la liste de la roue ouverte.

Pour la garde-robe, le mod ne modifie jamais la liste du jeu : il en prépare une copie triée, puis donne son adresse au menu à la place de l'ancienne.
Les lignes ajoutées par [More Saved Outfits and Rename](https://github.com/Vausito/more-saved-outfits-and-rename) sont triées avec les autres.

## Compilation

Visual Studio 2022 ou ses Build Tools (x64) : `src\build.bat`. `package.ps1` compile le mod et prépare le zip.

`test\essai.cpp`, `test\essai_tri.cpp` et `test\essai_garde_robe.cpp` contrôlent le plugin hors du jeu. Les deux premiers ont besoin d'une copie du script prise en mémoire, qui n'est pas fournie
car elle appartient au jeu.

Licence MIT. Des parties viennent d'Extended Trunk Outfits, de Vausito : voir [THIRD-PARTY.txt](THIRD-PARTY.txt). Fait par
un fan, sans lien avec Rockstar Games ni Take-Two Interactive.
