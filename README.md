# Don't Sell It

SKSE plugin for Skyrim Special Edition. Favorite items stay visible in the barter menu but cannot be sold. Optional locks, off by default, also protect them in the crafting menus.
Containers and followers keep their vanilla behavior. No SWF edits. The .esp (ESL-flagged) only adds the optional MCM page.

- If any item of a stack is in favorites, the whole stack is locked.
- Optional crafting locks, with one switch per station. The action is blocked before any confirmation message, and nothing is consumed:
  - `bLockForge`, `bLockSmelter`, `bLockTanningRack`, `bLockCookingPot`: a recipe that uses a favorite material cannot be crafted.
  - `bLockGrindstone`, `bLockArmorWorkbench`: favorite items cannot be improved, and an improvement that uses a favorite material cannot be made.
  - `bLockEnchanting`: favorite items cannot be disenchanted or enchanted, and favorite soul gems cannot be used.
  - `bLockAlchemy`: favorite ingredients cannot be selected.
- Stations added by mods follow the closest vanilla station, from their type, then their keywords (smelter, tanning rack, cooking pot, oven, churn...), then their skill (enchanting, alchemy). All the others follow the forge, like the Skyforge and the carpenter's workbench. A patch file can set another station (see below).
- At the grindstone, the armor workbench, the arcane enchanter and the alchemy lab, a star follows the name of favorite items. Recipes have no star, even if they use a favorite material. It is the star of the SkyUI inventory (same outline, color and size), drawn in memory on the rows of SkyUI and its derivatives; the vanilla interface does not show it.
- Settings: MCM page, installer or `SKSE/Plugins/DontSellIt.ini`. Only one of them is used (see Installation).
- MCM page (optional, requires SkyUI and [MCM Helper](https://www.nexusmods.com/skyrimspecialedition/mods/53000)): the locks and the detailed log apply as soon as the menu is closed, the other options when the game restarts. Options changed in the MCM are saved in `MCM/Settings/DontSellIt.ini`.
- Other options: `bEnabled=0` allows selling favorites again, `bFavoriteAnyItem=0` restores the vanilla rules on what can be added to favorites (by default, any item can); items already in favorites stay there and stay locked, are listed in the favorites menu again, and can be removed with the favorite key in the barter menu. `bBarterFavoriteKey=0` disables the favorite key in the barter menu. `bFixItemOrder=0` restores the vanilla sorting of identical items, in case of conflict with another mod that changes it. `bDebugLog=1` writes detailed logs.
- In the barter menu, the favorite key of the inventory adds or removes the selected item from the favorites, only for your own items. The key and its icon follow the controls set by the player (keyboard, mouse and gamepad).
- The favorite key also works at the grindstone, the armor workbench, the arcane enchanter and the alchemy lab (`bCraftingFavoriteKey=0` disables it). An item already chosen for a potion or an enchantment must be deselected first. At the arcane enchanter, the game uses the same key to rename the item: once an item, an enchantment and a soul gem are chosen, the key renames as in vanilla.
- Items that could not be added to favorites in vanilla keep their star and stay locked, but are not listed in the favorites menu.
- Adding any item to favorites relies on the function identified by powerofthree's [Favorite Misc Items](https://github.com/powerof3/FavoriteMiscItems) (GPL-3.0).
- Identical items that do not stack keep their row when one of them is added to favorites, in the inventory and barter menus. The engine function was identified by jiayev's [InventoryRefreshFix](https://github.com/jiayev/InventoryRefreshFix) (GPL-3.0).
- `Interface/Translations/DontSellIt_<LANGUAGE>.txt`: on-screen message and MCM page, following the game language (English as fallback). UTF-16 LE with BOM.

Requires SKSE and Address Library. Only tested on Skyrim Special Edition 1.5.97.

Version: 1.1.0

Author: BocuseBaguette

## Installation
With Vortex or Mod Organizer 2, install the archive and follow the installer:

1. "Do you use MCM?": "Yes" is selected automatically when SkyUI and MCM Helper are found. With "No", `DontSellIt.esp` and the MCM files are not installed.
2. Settings: without MCM, the selected boxes are the settings used in game. With MCM, the boxes are greyed out, because the settings are in the MCM.
3. Patches: the "Undeath patch" option is selected automatically when `Undeath.esp` is found.

**To change a setting later without MCM, use "Reinstall" in Vortex or Mod Organizer 2 to run the installer again**, then restart the game.

Manual installation: copy the content of these folders into the `Data` folder of the game.

- `00 Core`: always.
- `01 MCM`: with SkyUI and MCM Helper.
- `02 Settings file`: without MCM. The settings are then changed in `SKSE/Plugins/DontSellIt.ini`.
- `10 Undeath patch`: with Undeath.

`fomod` and `03 Installer settings` are only used by the installer.

The plugin reads its settings from a single source, the first one found. Options missing from it keep their default value.

1. MCM, if MCM Helper and the MCM page of this mod are installed.
2. Choices made in the installer: `SKSE/Plugins/DontSellIt/Settings`.
3. `SKSE/Plugins/DontSellIt.ini`.

## Patch files
The game reads every `.ini` file in `SKSE/Plugins/DontSellIt` when it starts (the `Settings` folder inside it is not for these files). Each line links a crafting station to the lock that it follows:

```
0x0A6AB4~Undeath.esp = bLockEnchanting
```

- Form ID of the furniture in hexadecimal, without the digits of the load order (the first two, or the first five if it starts with `FE`), then `~`, then the plugin that adds the furniture (not another mod that edits it).
- Option of `DontSellIt.ini`: `bLockForge`, `bLockSmelter`, `bLockTanningRack`, `bLockCookingPot`, `bLockGrindstone`, `bLockArmorWorkbench`, `bLockEnchanting` or `bLockAlchemy`.

Only needed for a station that follows the wrong lock. The stations of Complete Alchemy & Cooking Overhaul and Complete Crafting Overhaul Remastered are already recognized.

## Build
Requirements: Visual Studio 2022 or later with the C++ tools, [xmake](https://xmake.io) 3.0 or later, and Git.

CommonLibSSE-NG is a Git submodule in `lib/commonlibsse-ng`: [alandtse/CommonLibVR](https://github.com/alandtse/CommonLibVR), version 6.0.0, commit `15ad90b31b2ca09cf477c7e1a43ff5ff05af120f`. Get it from the root of the project:

- From a Git clone: `git submodule update --init --recursive`
- From the source archive, which does not include it:

  ```
  git clone https://github.com/alandtse/CommonLibVR.git lib/commonlibsse-ng
  git -C lib/commonlibsse-ng checkout 15ad90b31b2ca09cf477c7e1a43ff5ff05af120f
  git -C lib/commonlibsse-ng submodule update --init --recursive
  ```

Then, from a Visual Studio developer shell:

```
xmake f -m releasedbg
xmake
```

The DLL is created in `build/windows/x64/releasedbg/`. Files shipped next to it are in `dist/`: `00 Core` (the DLL goes in its `SKSE/Plugins` folder), the other folders described in Installation, and the installer itself in `fomod`.

Based on the CommonLibSSE-NG plugin template. License: GPL-3.0.
