#pragma once

namespace CraftingStars
{
	// Must be called after each update of the crafting menu. Does nothing once the menu is ready
	void Prepare(RE::CraftingSubMenus::CraftingSubMenu* a_menu);
}
