# Don't Sell It

SKSE plugin for Skyrim Special Edition. Favorited items stay visible in the barter menu but cannot be sold.
Containers and followers keep their vanilla behavior. No .esp and no SWF edits.

- If any item of a stack is favorited, the whole stack is locked.
- `SKSE/Plugins/DontSellIt.ini`: `bEnabled=0` allows selling favorites again, `bFavoriteAnyItem=0` restores the vanilla rules on what can be favorited (by default, any item can); items already favorited stay favorited and locked, are listed in the favorites menu again, and can be removed with the favorite key in the barter menu. `bBarterFavoriteKey=0` disables the favorite key in the barter menu. `bFixItemOrder=0` restores the vanilla sorting of identical items, in case of conflict with another mod that changes it. `bDebugLog=1` writes detailed logs.
- In the barter menu, the favorite key of the inventory adds or removes the selected item from the favorites, only for your own items. The key and its icon follow the controls set by the player (keyboard, mouse and gamepad).
- Items that could not be favorited in vanilla keep their star and stay locked, but are not listed in the favorites menu.
- Favoriting any item relies on the function identified by powerofthree's [Favorite Misc Items](https://github.com/powerof3/FavoriteMiscItems) (GPL-3.0).
- Identical items that do not stack keep their row when one of them is favorited, in the inventory and barter menus. The engine function was identified by jiayev's [InventoryRefreshFix](https://github.com/jiayev/InventoryRefreshFix) (GPL-3.0).
- `Interface/Translations/DontSellIt_<LANGUAGE>.txt`: on-screen message, following the game language (English as fallback). UTF-16 LE with BOM.

Requires SKSE and Address Library. Only tested on Skyrim Special Edition 1.5.97.

Version: 1.0.0

Author: BocuseBaguette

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

The DLL is created in `build/windows/x64/releasedbg/`. Files shipped next to it are in `dist/`.

Based on the CommonLibSSE-NG plugin template. License: GPL-3.0.
