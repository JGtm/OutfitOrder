# Outfit Order

**Your trunk outfits stay where you put them.** In GTA VI, the outfit you are wearing jumps to the first place of the item
wheel, and all the others move. With this mod, outfit 3 stays outfit 3. Story mode only.

*[Version française](README.fr.md)*

![Outfit 3 is worn. The game shows 3, 1, 2, 4, 5. With Outfit Order, 1, 2, 3, 4, 5](docs/order.png)

| You wear outfit 3 of 5 | What the wheel shows |
|---|---|
| The game | **3**, 1, 2, 4, 5 |
| With Outfit Order | 1, 2, **3**, 4, 5 |

## Sorting

With the wheel open on your outfits, **click the right stick** to go to the next order. The name of the order shows at the top of
the screen, and the selected outfit stays selected. **Jason and Lucia each have their own order.**

| `sort_jason`, `sort_lucia` | Order |
|---|---|
| `trunk` | The order of the trunk (default) |
| `name` | Alphabetical |
| `added` | The order in which you put the outfits in the trunk, oldest first |
| `worn` | Last worn first |

`plugins\OutfitOrder.ini` keeps the choices. It also has `reverse_jason=1` and `reverse_lucia=1` to turn an order around, and `stick=0` to turn the right
stick off. Changes to the file apply within two seconds.

- The mod notes when outfits are added and worn, for each character, from the day it is installed. Outfits already there start in the order of the
  trunk.
- An outfit counts as worn when the wheel opens while you are wearing it.
- An outfit without a name in the game comes last in alphabetical order.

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
</section>
```

## Good to know

- The wheel still opens on the outfit you are wearing.
- In the order of the trunk, the game puts a new outfit in the first empty place, so taking outfit 2 out and
  adding another one puts the new one in second place.
- Only the wheel changes. Your save and the game files are not modified, and you can remove the mod at any time.
- It does not change the wardrobe or the number of outfits in the trunk.

## Install

Needs GTA VI 1.0.2.1 with VODKA and [VISE](https://github.com/letilav0/VISE).

Download the zip from the [releases](https://github.com/JGtm/OutfitOrder/releases). With the game closed, copy its `plugins`
folder next to `vodka.exe`. The outfits keep the order of the trunk until you choose another one.

To remove it, delete `outfit_order.asi`, `outfit_order.log`, `outfit_order_history.txt` and `OutfitOrder.ini` from that folder.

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

## Build

Visual Studio 2022 or its Build Tools (x64): `src\build.bat`. `package.ps1` builds the mod and makes the zip.

`test\essai.cpp` and `test\essai_tri.cpp` check the plugin outside the game. They need a copy of the script taken from memory, which is not
included because it belongs to the game.

MIT license. Parts come from Vausito's Extended Trunk Outfits: see [THIRD-PARTY.txt](THIRD-PARTY.txt). Fan-made, not
affiliated with Rockstar Games or Take-Two Interactive.
