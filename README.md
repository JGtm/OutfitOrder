# Outfit Order

**Your trunk outfits stay where you put them.** In GTA VI, the outfit you are wearing jumps to the first place of the item
wheel, and all the others move. With this mod, outfit 3 stays outfit 3. Story mode only.

*[Version française](README.fr.md)*

![Outfit 3 is worn. The game shows 3, 1, 2, 4, 5. With Outfit Order, 1, 2, 3, 4, 5](docs/order.png)

| You wear outfit 3 of 5 | What the wheel shows |
|---|---|
| The game | **3**, 1, 2, 4, 5 |
| With Outfit Order | 1, 2, **3**, 4, 5 |

## Good to know

- The wheel still opens on the outfit you are wearing.
- The order is the order of the trunk. The game puts a new outfit in the first empty place, so taking outfit 2 out and
  adding another one puts the new one in second place.
- Only the display changes. Your save and the game files are not modified, and you can remove the mod at any time.
- It does not change the wardrobe or the number of outfits in the trunk.

## Install

Needs GTA VI 1.0.2.1 with VODKA and [VISE](https://github.com/letilav0/VISE).

Download the zip from the [releases](https://github.com/JGtm/OutfitOrder/releases). With the game closed, copy its `plugins`
folder next to `vodka.exe`. There is nothing to set.

To remove it, delete `outfit_order.asi` and `outfit_order.log` from that folder.

## If it does not work

Open `plugins\outfit_order.log`. "checked OK" means the change is in place. If the game's script is not the one the mod
knows (another game version, or another mod that changes the same place), the mod changes nothing and says so.

## How it works

The game's script lists the trunk outfits in order, but inserts the one being worn at the front. The mod makes the script
add it at its normal place instead: six bytes in memory, in two places, once the script has been loaded for 5 seconds.
The whole function is checked before and after.

## Build

Visual Studio 2022 or its Build Tools (x64): `src\build.bat`. `package.ps1` builds the mod and makes the zip.

`test\essai.cpp` checks the plugin outside the game. It needs a copy of the script taken from memory, which is not
included because it belongs to the game.

MIT license. Parts come from Vausito's Extended Trunk Outfits: see [THIRD-PARTY.txt](THIRD-PARTY.txt). Fan-made, not
affiliated with Rockstar Games or Take-Two Interactive.
