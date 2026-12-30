# Outfit Order

![Outfit Order: outfit 3 stays outfit 3](docs/poster.jpg)

**Your outfits, in the order you want.** Story mode only.

- **In the item wheel, trunk outfits stay where you put them.** In the game, the outfit you are wearing jumps to the first place and all the
  others move. With this mod, outfit 3 stays outfit 3.
- **Or sort them with one button:** alphabetical, date added or last worn. Jason and Lucia each have their own order.
- **In the wardrobe, the "Saved Outfits" page is in alphabetical order.**
- **Works with Vausito's mods** for a bigger trunk and for more saved outfits with the names you type ([details](#works-with)).

*[Version française](README.fr.md)*

| You wear outfit 3 of 5 | What the wheel shows |
|---|---|
| The game | **3**, 1, 2, 4, 5 |
| With Outfit Order | 1, 2, **3**, 4, 5 |

## Sorting

![The item wheel on an outfit, with "Sort: alphabetical" at the bottom right](docs/wheel.jpg)

With the wheel open on your outfits, **click the right stick** to go to the next order. On the keyboard, press **T**. The button
and the current order show at the bottom right of the screen, above the game's own commands, and the selected outfit stays selected. **Jason and Lucia each have their own order.**

| `sort_jason`, `sort_lucia` | Order |
|---|---|
| `trunk` | The order of the trunk (default) |
| `name` | Alphabetical |
| `added` | The order in which you put the outfits in the trunk, oldest first |
| `worn` | Last worn first |

`plugins\OutfitOrder.ini` keeps the choices. It also has `reverse_jason=1` and `reverse_lucia=1` to turn an order around, `stick=0` to turn the right
stick off, `key=t` for the key on the keyboard (a letter, a digit, or `none`), and `prompt_x=98.2`, `prompt_y=93` for the place of the command on screen (its right end and its middle, in percent). Changes to the file apply within two seconds.

- The mod notes when outfits are added and worn, for each character, from the day it is installed. Outfits already there start in the order of the
  trunk.
- An outfit counts as worn when the wheel opens while you are wearing it.
- An outfit without a name in the game comes last in alphabetical order.

### In the wardrobe

The "Saved Outfits" page of the wardrobe is in alphabetical order, for Jason and for Lucia: saved outfits first, then those without a name, then the empty places.
A change shows the next time you open the wardrobe. `wardrobe=0` in `OutfitOrder.ini` brings the game's order back and leaves the wheel as it is.

### In the game's settings

With Native Settings 0.2.2 or later, add this section to a `tab` of `NativeSettings.xml`, with both mods in the same folder:

```xml
<section label="Outfit Order">
  <row label="Jason's outfits" help="Order of the trunk outfits in the wheel. Applies within two seconds."
       mode="restart" file="OutfitOrder.ini" key="sort_jason" kind="choice" default="trunk">
    <choice value="trunk" label="Trunk" />
    <choice value="name" label="Alphabetical" />
    <choice value="added" label="Date added" />
    <choice value="worn" label="Last worn" />
  </row>
  <row label="Lucia's outfits" help="Order of the trunk outfits in the wheel. Applies within two seconds."
       mode="restart" file="OutfitOrder.ini" key="sort_lucia" kind="choice" default="trunk">
    <choice value="trunk" label="Trunk" />
    <choice value="name" label="Alphabetical" />
    <choice value="added" label="Date added" />
    <choice value="worn" label="Last worn" />
  </row>
  <row label="Reversed for Jason" help="Turns the chosen order around."
       mode="restart" file="OutfitOrder.ini" key="reverse_jason" kind="toggle" default="0">
    <choice value="0" label="No" />
    <choice value="1" label="Yes" />
  </row>
  <row label="Reversed for Lucia" help="Turns the chosen order around."
       mode="restart" file="OutfitOrder.ini" key="reverse_lucia" kind="toggle" default="0">
    <choice value="0" label="No" />
    <choice value="1" label="Yes" />
  </row>
  <row label="Alphabetical wardrobe" help="Puts saved outfits in order of name. Counts the next time you open the wardrobe."
       mode="restart" file="OutfitOrder.ini" key="wardrobe" kind="toggle" default="1">
    <choice value="0" label="No" />
    <choice value="1" label="Yes" />
  </row>
</section>
```

## Works with

Neither of these two mods by Vausito is needed, but both go well with this one:

| Mod | Together |
|---|---|
| [Extended Trunk Outfits](https://github.com/Vausito/extended-trunk-outfits) (more than 5 outfits in the trunk) | The added outfits keep their place in the wheel and are sorted with the others. Used together in game with 1.1.0 and 1.1.1. Version 1.1.2 has not been tried in game with this mod; it only changes how that mod finds the game's script. |
| [More Saved Outfits and Rename](https://github.com/Vausito/more-saved-outfits-and-rename) (up to 31 saved outfits, free names) | The names you type are used for alphabetical order, in the wheel and in the wardrobe, and the added places are sorted too. Used together in game with 1.2.0. |

## Good to know

- The wheel still opens on the outfit you are wearing.
- In the order of the trunk, the game puts a new outfit in the first empty place, so taking outfit 2 out and
  adding another one puts the new one in second place.
- Only the wheel and the order of the "Saved Outfits" page change. Your save and the game files are not modified, and you can remove the mod at any time.
- It does not change your saved outfits or the number of outfits in the trunk.

## Install

Needs GTA VI 1.0.2.1 with VODKA and [VISE](https://github.com/letilav0/VISE) (this version was played with VISE 0.9.10).

Updating from 0.1.0: copy both folders over the old files. The order stays that of the trunk until you change it; only the wardrobe is sorted from the start.

Download the zip from the [releases](https://github.com/JGtm/OutfitOrder/releases). With the game closed, copy its `plugins`
and `scripts` folders next to `vodka.exe`. The script shows the game's own picture of the stick; without it, the mod draws a plain button. The outfits keep the order of the trunk until you choose another one.

To remove it, delete `outfit_order.asi`, `outfit_order.log`, `outfit_order_history.txt` and `OutfitOrder.ini` from the `plugins` folder, and `outfit_order.luau` from the `scripts` folder.

## If it does not work

Open `plugins\outfit_order.log`. "checked OK" means the change is in place. If the game's script is not the one the mod
knows (another game version, or another mod that changes the same place), the mod changes nothing and says so.

If the outfits keep their place but are not sorted, look for the lines that start with "sorting:". Sorting needs a recent VISE
(plugin interface 1.8 or later).

## How it works

The game's script lists the trunk outfits in order, but inserts the one being worn at the front. The mod makes the script
add it at its normal place instead: six bytes in memory, in two places, once the script has been loaded for 5 seconds.
The whole function is checked before and after.

To sort, 36 more bytes of the same function make the script hand its list to the mod, which puts the same items in another
order. The right stick does the same with the list of the open wheel.

For the wardrobe, the mod never changes the game's list: it makes a sorted copy, then gives its address to the menu instead of the old one.
Rows added by [More Saved Outfits and Rename](https://github.com/Vausito/more-saved-outfits-and-rename) are sorted with the others.

## Build

Visual Studio 2022 or its Build Tools (x64): `src\build.bat`. `package.ps1` builds the mod and makes the zip.

`test\essai.cpp`, `test\essai_tri.cpp` and `test\essai_garde_robe.cpp` check the plugin outside the game. The first two need a copy of the script taken from memory, which is not
included because it belongs to the game.

MIT license. Parts come from Vausito's Extended Trunk Outfits: see [THIRD-PARTY.txt](THIRD-PARTY.txt). Fan-made, not
affiliated with Rockstar Games or Take-Two Interactive.
