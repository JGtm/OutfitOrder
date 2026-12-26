# Outfit Order

**Les tenues du coffre restent à leur place.** Dans GTA VI, la tenue portée saute en première position de la roue des
objets, et toutes les autres se décalent. Avec ce mod, la tenue 3 reste la tenue 3. Mode histoire uniquement.

*[English version](README.md)*

| Avec la tenue 3 portée, sur 5 tenues | Ce que montre la roue |
|---|---|
| Le jeu | **3**, 1, 2, 4, 5 |
| Avec Outfit Order | 1, 2, **3**, 4, 5 |

## À savoir

- La roue s'ouvre toujours sur la tenue portée.
- L'ordre est celui du coffre. Le jeu range une nouvelle tenue à la première place vide : si la tenue 2 est retirée puis
  qu'une autre est ajoutée, la nouvelle prend la deuxième place.
- Seul l'affichage change. La sauvegarde et les fichiers du jeu ne sont pas modifiés, et le mod peut être retiré à tout moment.
- Il ne change ni la garde-robe, ni le nombre de tenues du coffre.

## Installation

Il faut GTA VI 1.0.2.1 avec VODKA et [VISE](https://github.com/letilav0/VISE).

Télécharger le zip dans les [versions publiées](https://github.com/JGtm/OutfitOrder/releases). Jeu fermé, copier son dossier
`plugins` à côté de `vodka.exe`. Il n'y a rien à régler.

Pour le retirer, supprimer `outfit_order.asi` et `outfit_order.log` de ce dossier.

## Si cela ne marche pas

Ouvrir `plugins\outfit_order.log`. « checked OK » veut dire que la correction est en place. Si le script du jeu n'est pas
celui que le mod connaît (autre version du jeu, ou autre mod au même endroit), le mod ne change rien et le dit.

## Fonctionnement

Le script du jeu liste les tenues du coffre dans l'ordre, mais insère celle qui est portée au début. Le mod lui fait
l'ajouter à sa place normale : six octets en mémoire, à deux endroits, une fois le script chargé depuis 5 secondes. Toute
la fonction est contrôlée avant et après.

## Compilation

Visual Studio 2022 ou ses Build Tools (x64) : `src\build.bat`. `package.ps1` compile le mod et prépare le zip.

`test\essai.cpp` contrôle le plugin hors du jeu. Il a besoin d'une copie du script prise en mémoire, qui n'est pas fournie
car elle appartient au jeu.

Licence MIT. Des parties viennent d'Extended Trunk Outfits, de Vausito : voir [THIRD-PARTY.txt](THIRD-PARTY.txt). Fait par
un fan, sans lien avec Rockstar Games ni Take-Two Interactive.
