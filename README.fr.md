# Outfit Order

**Tes tenues du coffre restent à leur place.** Dans GTA VI, la tenue portée saute en première position de la roue des
objets, et toutes les autres se décalent. Avec ce mod, la tenue 3 reste la tenue 3. Mode histoire uniquement.

*[English version](README.md)*

| Tu portes la tenue 3 sur 5 | Ce que montre la roue |
|---|---|
| Le jeu | **3**, 1, 2, 4, 5 |
| Avec Outfit Order | 1, 2, **3**, 4, 5 |

## Trier les tenues

Roue ouverte sur tes tenues, **clique sur le stick droit** pour passer à l'ordre suivant. Son nom s'affiche en haut de l'écran, et
la tenue choisie reste la même. **Jason et Lucia ont chacun leur ordre.**

| `sort_jason`, `sort_lucia` | Ordre |
|---|---|
| `trunk` | Celui du coffre (par défaut) |
| `name` | Alphabétique |
| `added` | L'ordre dans lequel tu as mis les tenues au coffre, la plus ancienne d'abord |
| `worn` | La dernière portée d'abord |

`plugins\OutfitOrder.ini` garde ton choix. Il contient aussi `reverse_jason=1` et `reverse_lucia=1` pour inverser un ordre, et `stick=0` pour ne pas utiliser
le stick droit. Un changement dans ce fichier compte dans les deux secondes.

- Le mod note les ajouts et les tenues portées, pour chaque personnage, à partir de son installation. Les tenues déjà là partent dans l'ordre du coffre.
- Une tenue compte comme portée quand la roue s'ouvre alors que tu la portes.
- Une tenue sans nom dans le jeu passe à la fin de l'ordre alphabétique.

### Dans les réglages du jeu

Avec Native Settings 0.2.2 ou plus récent, ajoute cette section dans un `tab` de `NativeSettings.xml`, les deux mods étant dans le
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
</section>
```

## À savoir

- La roue s'ouvre toujours sur la tenue portée.
- Dans l'ordre du coffre, le jeu range une nouvelle tenue à la première place vide : si tu retires la tenue 2 puis en
  ajoutes une autre, la nouvelle prend la deuxième place.
- Seule la roue change. Ta sauvegarde et les fichiers du jeu ne sont pas modifiés, et tu peux retirer le mod à tout moment.
- Il ne change ni la garde-robe, ni le nombre de tenues du coffre.

## Installation

Il faut GTA VI 1.0.2.1 avec VODKA et [VISE](https://github.com/letilav0/VISE).

Télécharge le zip dans les [versions publiées](https://github.com/JGtm/OutfitOrder/releases). Jeu fermé, copie son dossier
`plugins` à côté de `vodka.exe`. Les tenues gardent l'ordre du coffre tant que tu n'en choisis pas un autre.

Pour le retirer, supprime `outfit_order.asi`, `outfit_order.log`, `outfit_order_history.txt` et `OutfitOrder.ini` de ce dossier.

## Si cela ne marche pas

Ouvre `plugins\outfit_order.log`. « checked OK » veut dire que la correction est en place. Si le script du jeu n'est pas
celui que le mod connaît (autre version du jeu, ou autre mod au même endroit), le mod ne change rien et le dit.

Si les tenues restent à leur place mais ne se trient pas, cherche les lignes qui commencent par « sorting: ». Le tri demande un
VISE récent (interface 1.8 ou plus).

## Fonctionnement

Le script du jeu liste les tenues du coffre dans l'ordre, mais insère celle qui est portée au début. Le mod lui fait
l'ajouter à sa place normale : six octets en mémoire, à deux endroits, une fois le script chargé depuis 5 secondes. Toute
la fonction est contrôlée avant et après.

Pour trier, 36 octets de plus dans la même fonction font donner la liste au mod, qui range les mêmes éléments dans un autre
ordre. Le stick droit fait la même chose avec la liste de la roue ouverte.

## Compilation

Visual Studio 2022 ou ses Build Tools (x64) : `src\build.bat`. `package.ps1` compile le mod et prépare le zip.

`test\essai.cpp` et `test\essai_tri.cpp` contrôlent le plugin hors du jeu. Ils ont besoin d'une copie du script prise en mémoire, qui n'est pas fournie
car elle appartient au jeu.

Licence MIT. Des parties viennent d'Extended Trunk Outfits, de Vausito : voir [THIRD-PARTY.txt](THIRD-PARTY.txt). Fait par
un fan, sans lien avec Rockstar Games ni Take-Two Interactive.
