#pragma once

namespace CraftingFavoriteKey
{
	// Must be called once game data is loaded (input devices available)
	void Install();

	// Must be called after each update of the crafting menu
	void UpdateButton(RE::CraftingSubMenus::CraftingSubMenu* a_menu);
}
