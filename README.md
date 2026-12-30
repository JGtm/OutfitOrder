# Loadout Order

![Loadout Order: outfit 3 stays outfit 3](docs/poster.jpg)

**Your outfits and weapons, in the order you want.** Story mode only. Called Outfit Order until version 0.3.0; its files keep that name, so updating keeps your choices.

- **In the item wheel, trunk outfits stay where you put them.** In the game, the outfit you are wearing jumps to the first place and all the
  others move. With this mod, outfit 3 stays outfit 3.
- **Or sort them with one button:** fixed, alphabetical or last worn. Jason and Lucia each have their own order.
- **Weapons keep their place too**, in the wheels on foot and at the trunk, or are sorted by name or last used. This is a separate setting.
- **In the wardrobe, the "Saved Outfits" page is in alphabetical order.**
- **Works with Vausito's mods** for a bigger trunk and for more saved outfits with the names you type ([details](#works-with)).

*[Version française](README.fr.md)*

| You wear outfit 3 of 5 | What the wheel shows |
|---|---|
| The game | **3**, 1, 2, 4, 5 |
| With Loadout Order | 1, 2, **3**, 4, 5 |

## Sorting

![The item wheel on an outfit, with "Sort: alphabetical" at the bottom right](docs/wheel.jpg)

With the wheel open on your outfits, **click the right stick** to go to the next order. On the keyboard, press **T**. The button
and the current order show at the bottom right of the screen, above the game's own commands, and the selected outfit stays selected. **Jason and Lucia each have their own order.**

| `sort_jason`, `sort_lucia` | Order |
|---|---|
| `fixed` | Each outfit keeps its place, even taken out and put back; new ones go last (default) |
| `name` | Alphabetical |
| `worn` | Last worn first |

`plugins\OutfitOrder.ini` keeps the choices. It also has `stick=0` to turn the right
stick off, `key=t` for the key on the keyboard (a letter, a digit, or `none`), `prompt=0` to hide the text on the wheel (the stick and the key still work), and `prompt_x=98.2`, `prompt_y=93` for the place of the command on screen (its right end and its middle, in percent). Changes to the file apply within two seconds.

- The mod notes when outfits are added and worn, for each character, from the day it is installed. Outfits already there start in the order of the
  trunk.
- An outfit counts as worn when the wheel opens while you are wearing it.
- An outfit without a name in the game comes last in alphabetical order.

### Weapons

A place of the weapon wheel can hold several weapons of the same kind, which you go through one by one. Each weapon keeps its rank there, even after you put it in the
trunk and take it back. The right stick and the key never change the weapons: their order is only in `OutfitOrder.ini` or in the game's settings.

| `weapons_jason`, `weapons_lucia` | Order |
|---|---|
| `fixed` | Each weapon keeps its place, new ones go last (default) |
| `name` | Alphabetical |
| `used` | Last used first |

`game` leaves the order of the game. Alphabetical follows the names you see, including those changed by another mod such as Realistic Guns; right after loading, the order can take about half a minute to follow.

The mod notes the weapons from the day it is installed: the first order is the one the game has that day. A change counts the next time the wheel opens.

### In the wardrobe

The "Saved Outfits" page of the wardrobe is in alphabetical order, for Jason and for Lucia: saved outfits first, then those without a name, then the empty places.
A change shows the next time you open the wardrobe. `wardrobe=0` in `OutfitOrder.ini` brings the game's order back and leaves the wheel as it is.

### In the game's settings

With Native Settings 0.2.2 or later, add this section to a `tab` of `NativeSettings.xml`, with both mods in the same folder:

```xml
<section label="Loadout Order">
  <row label="Jason's outfits" help="Order of the trunk outfits in the wheel. Applies within two seconds."
       mode="restart" file="OutfitOrder.ini" key="sort_jason" kind="choice" default="fixed">
    <choice value="fixed" label="Fixed" />
    <choice value="name" label="Alphabetical" />
    <choice value="worn" label="Last worn" />
  </row>
  <row label="Lucia's outfits" help="Order of the trunk outfits in the wheel. Applies within two seconds."
       mode="restart" file="OutfitOrder.ini" key="sort_lucia" kind="choice" default="fixed">
    <choice value="fixed" label="Fixed" />
    <choice value="name" label="Alphabetical" />
    <choice value="worn" label="Last worn" />
  </row>
  <row label="Jason's weapons" help="Order of the weapons in the wheels, on foot and at the trunk."
       mode="restart" file="OutfitOrder.ini" key="weapons_jason" kind="choice" default="fixed">
    <choice value="fixed" label="Fixed" />
    <choice value="name" label="Alphabetical" />
    <choice value="used" label="Last used" />
  </row>
  <row label="Lucia's weapons" help="Order of the weapons in the wheels, on foot and at the trunk."
       mode="restart" file="OutfitOrder.ini" key="weapons_lucia" kind="choice" default="fixed">
    <choice value="fixed" label="Fixed" />
    <choice value="name" label="Alphabetical" />
    <choice value="used" label="Last used" />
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
- Only the wheels and the order of the "Saved Outfits" page change. Your save and the game files are not modified, and you can remove the mod at any time.
- Weapons were used in game together with ExtendedShops, Special Weapons Buyable and Realistic Guns.
- **Not seen in game yet:** for weapons, only Lucia's in alphabetical order were checked, so not Jason's, the fixed and last used orders, or the trunk; also the T key, and Jason's page of the wardrobe.
- It does not change your saved outfits or the number of outfits in the trunk.

## Install

Needs GTA VI 1.0.2.1 with Tequila or VODKA, and [VISE](https://github.com/letilav0/VISE) (this version is made for VISE 1.2.1). Works with Tequila (played with 1.0.0, native engine) and VODKA.

Updating: copy both folders over the old files. The old orders `trunk` and `added` now both mean `fixed`, and the reversed order is gone. In `NativeSettings.xml`, replace the old section with the one above.

Download the zip from the [releases](https://github.com/JGtm/OutfitOrder/releases). With the game closed, copy its `plugins`
and `scripts` folders next to `tequila.exe` or `vodka.exe`. The script shows the game's own picture of the stick; without it, the mod draws a plain button. The outfits keep their place until you choose another order.

To remove it, delete `outfit_order.asi`, `outfit_order.log`, `outfit_order_history.txt` and `OutfitOrder.ini` from the `plugins` folder, and `outfit_order.luau` from the `scripts` folder.

## If it does not work

Open `plugins\outfit_order.log`. "checked OK" means the change is in place. If the game's script is not the one the mod
knows (another game version, or another mod that changes the same place), the mod changes nothing and says so.

If the wheel says "WEAPONS: GAME ORDER", another mod or another game version keeps this one from ordering the weapons; the log says why. The outfits are still sorted.

If the outfits keep their place but are not sorted, look for the lines that start with "sorting:". Sorting needs a recent VISE
(plugin interface 1.8 or later).

## How it works

The game's script lists the trunk outfits in order, but inserts the one being worn at the front. The mod makes the script
add it at its normal place instead: six bytes in memory, in two places, once the script has been loaded for 5 seconds.
The whole function is checked before and after.

To sort, 36 more bytes of the same function make the script hand its list to the mod, which puts the same items in another
order. The right stick does the same with the list of the open wheel.

For the weapons, the game asks for them one by one, by rank. The mod answers with the same weapons in another order, and writes nothing in the inventory. It does so between the places other mods use, such as
ExtendedShops and Special Weapons Buyable, which keep working.

For the wardrobe, the mod never changes the game's list: it makes a sorted copy, then gives its address to the menu instead of the old one.
Rows added by [More Saved Outfits and Rename](https://github.com/Vausito/more-saved-outfits-and-rename) are sorted with the others.

## Build

Visual Studio 2022 or its Build Tools (x64): `src\build.bat`. `package.ps1` builds the mod and makes the zip.

`test\essai.cpp`, `test\essai_tri.cpp` and `test\essai_garde_robe.cpp` check the plugin outside the game. The first two need a copy of the script taken from memory, which is not
included because it belongs to the game.

MIT license. Parts come from Vausito's Extended Trunk Outfits: see [THIRD-PARTY.txt](THIRD-PARTY.txt). Fan-made, not
affiliated with Rockstar Games or Take-Two Interactive.
