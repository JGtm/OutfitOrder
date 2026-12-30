# Loadout Order

![Loadout Order : la tenue 3 reste la tenue 3](docs/poster.jpg)

**Les tenues et les armes, dans l'ordre voulu.** Mode histoire uniquement. Le mod s'appelait Outfit Order jusqu'à la version 0.3.0 ; ses fichiers gardent ce nom, donc une mise à jour garde les réglages.

- **Dans la roue des objets, les tenues du coffre restent à leur place.** Dans le jeu, la tenue portée saute en première position et
  toutes les autres se décalent. Avec ce mod, la tenue 3 reste la tenue 3.
- **Ou un tri, avec un seul bouton :** figé, alphabétique ou dernière portée. Jason et Lucia ont chacun leur ordre.
- **Les armes aussi gardent leur place**, dans les roues à pied et au coffre, ou sont triées par nom ou par dernière utilisation. C'est un réglage à part.
- **Dans la garde-robe, la page « Tenues enregistrées » est rangée par ordre alphabétique.**
- **Compatible avec les mods de Vausito** pour agrandir le coffre et pour enregistrer plus de tenues, avec des noms libres ([détails](#compatibilité)).

*[English version](README.md)*

| Avec la tenue 3 portée, sur 5 tenues | Ce que montre la roue |
|---|---|
| Le jeu | **3**, 1, 2, 4, 5 |
| Avec Loadout Order | 1, 2, **3**, 4, 5 |

## Trier les tenues

![La roue des objets sur une tenue, avec le tri en cours en bas à droite](docs/wheel.jpg)

Roue ouverte sur les tenues, **cliquer sur le stick droit** pour passer à l'ordre suivant, ou appuyer sur **T** au clavier. La touche et l'ordre en cours s'affichent en bas à droite de l'écran, au-dessus des commandes du jeu, et
la tenue choisie reste la même. **Jason et Lucia ont chacun leur ordre.**

| `sort_jason`, `sort_lucia` | Ordre |
|---|---|
| `fixed` | Chaque tenue garde sa place, même retirée puis remise ; les nouvelles vont à la fin (par défaut) |
| `name` | Alphabétique |
| `worn` | La dernière portée d'abord |

`plugins\OutfitOrder.ini` garde le choix. Il contient aussi `stick=0` pour ne pas utiliser
le stick droit, `key=t` pour la touche du clavier (une lettre, un chiffre, ou `none`), `prompt=0` pour cacher le texte sur la roue (le stick et la touche marchent encore), et `prompt_x=98.2`, `prompt_y=93` pour la place de la commande à l'écran (son bord droit et son milieu, en pourcentage). Un changement dans ce fichier compte dans les deux secondes.

- Le mod note les ajouts et les tenues portées, pour chaque personnage, à partir de son installation. Les tenues déjà là partent dans l'ordre du coffre.
- Une tenue compte comme portée quand la roue s'ouvre alors qu'elle est portée.
- Une tenue sans nom dans le jeu passe à la fin de l'ordre alphabétique.

### Les armes

Une case de la roue des armes peut contenir plusieurs armes du même type, à parcourir une par une. Chaque arme y garde son rang, même rangée au coffre puis reprise.
Le stick droit et la touche ne changent jamais les armes : leur ordre se choisit seulement dans `OutfitOrder.ini` ou dans les réglages du jeu.

| `weapons_jason`, `weapons_lucia` | Ordre |
|---|---|
| `fixed` | Chaque arme garde sa place, les nouvelles vont à la fin (par défaut) |
| `name` | Alphabétique |
| `used` | La dernière utilisée d'abord |

`game` laisse l'ordre du jeu. L'ordre alphabétique suit les noms affichés, y compris ceux changés par un autre mod comme Realistic Guns ; juste après le chargement, l'ordre peut mettre une demi-minute à suivre.

Le mod note les armes à partir de son installation : le premier ordre est celui du jeu ce jour-là. Un changement compte à l'ouverture suivante de la roue.

### Dans la garde-robe

La page « Tenues enregistrées » de la garde-robe est rangée par ordre alphabétique, pour Jason et pour Lucia : les tenues enregistrées d'abord, celles sans nom ensuite, puis les emplacements vides.
Un changement se voit à l'ouverture suivante de la garde-robe. `wardrobe=0` dans `OutfitOrder.ini` remet l'ordre du jeu, sans toucher au tri de la roue.

### Dans les réglages du jeu

Avec Native Settings 0.2.2 ou plus récent, ajouter cette section dans un `tab` de `NativeSettings.xml`, les deux mods étant dans le
même dossier :

```xml
<section label="Loadout Order">
  <row label="Tenues de Jason" help="Ordre des tenues du coffre dans la roue. Compte dans les deux secondes."
       mode="restart" file="OutfitOrder.ini" key="sort_jason" kind="choice" default="fixed">
    <choice value="fixed" label="Figé" />
    <choice value="name" label="Alphabétique" />
    <choice value="worn" label="Dernière portée" />
  </row>
  <row label="Tenues de Lucia" help="Ordre des tenues du coffre dans la roue. Compte dans les deux secondes."
       mode="restart" file="OutfitOrder.ini" key="sort_lucia" kind="choice" default="fixed">
    <choice value="fixed" label="Figé" />
    <choice value="name" label="Alphabétique" />
    <choice value="worn" label="Dernière portée" />
  </row>
  <row label="Armes de Jason" help="Ordre des armes dans les roues, à pied et au coffre."
       mode="restart" file="OutfitOrder.ini" key="weapons_jason" kind="choice" default="fixed">
    <choice value="fixed" label="Figé" />
    <choice value="name" label="Alphabétique" />
    <choice value="used" label="Dernière utilisée" />
  </row>
  <row label="Armes de Lucia" help="Ordre des armes dans les roues, à pied et au coffre."
       mode="restart" file="OutfitOrder.ini" key="weapons_lucia" kind="choice" default="fixed">
    <choice value="fixed" label="Figé" />
    <choice value="name" label="Alphabétique" />
    <choice value="used" label="Dernière utilisée" />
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
- Seuls les roues et l'ordre de la page « Tenues enregistrées » changent. La sauvegarde et les fichiers du jeu ne sont pas modifiés, et le mod peut être retiré à tout moment.
- Les armes ont été essayées en jeu avec ExtendedShops, Special Weapons Buyable et Realistic Guns.
- **Pas encore vu en jeu :** pour les armes, seules celles de Lucia en ordre alphabétique ont été vérifiées, donc pas celles de Jason, ni les ordres « figé » et « dernière utilisée », ni les armes au coffre. Ni la touche T, ni la page de garde-robe de Jason.
- Il ne change ni les tenues enregistrées, ni le nombre de tenues du coffre.

## Installation

Il faut GTA VI 1.0.2.1 avec Tequila ou VODKA, et [VISE](https://github.com/letilav0/VISE) (cette version est faite pour VISE 1.2.1). Compatible avec Tequila (essayé avec la 1.0.0, moteur natif) et VODKA.

Mise à jour : copier les deux dossiers par-dessus les anciens fichiers. Les anciens ordres `trunk` et `added` deviennent tous deux `fixed`, et l'ordre inversé disparaît. Dans `NativeSettings.xml`, remplacer l'ancienne section par celle donnée plus haut.

Télécharger le zip dans les [versions publiées](https://github.com/JGtm/OutfitOrder/releases). Jeu fermé, copier ses dossiers
`plugins` et `scripts` à côté de `tequila.exe` ou de `vodka.exe`. Le script affiche l'icône du stick dessinée par le jeu ; sans lui, le mod dessine un bouton simple. Les tenues gardent leur place tant qu'aucun autre ordre n'est choisi.

Pour le retirer, supprimer `outfit_order.asi`, `outfit_order.log`, `outfit_order_history.txt` et `OutfitOrder.ini` du dossier `plugins`, et `outfit_order.luau` du dossier `scripts`.

## Si cela ne marche pas

Ouvrir `plugins\outfit_order.log`. « checked OK » veut dire que la correction est en place. Si le script du jeu n'est pas
celui que le mod connaît (autre version du jeu, ou autre mod au même endroit), le mod ne change rien et le dit.

Si la roue affiche « ARMES : ORDRE DU JEU », un autre mod ou une autre version du jeu empêche de ranger les armes ; le journal dit pourquoi. Les tenues restent triées.

Si les tenues restent à leur place mais ne se trient pas, chercher les lignes qui commencent par « sorting: ». Le tri demande un
VISE récent (interface 1.8 ou plus).

## Fonctionnement

Le script du jeu liste les tenues du coffre dans l'ordre, mais insère celle qui est portée au début. Le mod lui fait
l'ajouter à sa place normale : six octets en mémoire, à deux endroits, une fois le script chargé depuis 5 secondes. Toute
la fonction est contrôlée avant et après.

Pour trier, 36 octets de plus dans la même fonction font donner la liste au mod, qui range les mêmes éléments dans un autre
ordre. Le stick droit fait la même chose avec la liste de la roue ouverte.

Pour les armes, le jeu les demande une par une, par rang. Le mod répond avec les mêmes armes dans un autre ordre, et n'écrit rien dans l'inventaire. Il se place entre les endroits qu'utilisent d'autres mods,
comme ExtendedShops et Special Weapons Buyable, qui continuent de marcher.

Pour la garde-robe, le mod ne modifie jamais la liste du jeu : il en prépare une copie triée, puis donne son adresse au menu à la place de l'ancienne.
Les lignes ajoutées par [More Saved Outfits and Rename](https://github.com/Vausito/more-saved-outfits-and-rename) sont triées avec les autres.

## Compilation

Visual Studio 2022 ou ses Build Tools (x64) : `src\build.bat`. `package.ps1` compile le mod et prépare le zip.

`test\essai.cpp`, `test\essai_tri.cpp` et `test\essai_garde_robe.cpp` contrôlent le plugin hors du jeu. Les deux premiers ont besoin d'une copie du script prise en mémoire, qui n'est pas fournie
car elle appartient au jeu.

Licence MIT. Des parties viennent d'Extended Trunk Outfits, de Vausito : voir [THIRD-PARTY.txt](THIRD-PARTY.txt). Fait par
un fan, sans lien avec Rockstar Games ni Take-Two Interactive.
