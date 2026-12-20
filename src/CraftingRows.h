#pragma once

// Reads the rows of the four crafting menus of the engine. The index used by the interface is the
// position in the engine's own list, whatever the sorting shown on screen.
namespace CraftingRows
{
	using Menu = RE::CraftingSubMenus::CraftingSubMenu;

	// Highlighted row. Not always a valid index, the functions below accept any value
	std::uint32_t GetSelectedIndex(Menu* a_menu);

	// The player's own item shown by a row, or nullptr (recipe to create an item, enchantment)
	RE::InventoryEntryData* GetItem(Menu* a_menu, std::uint32_t a_index);

	// The item shown by a row, if it is in favorites, or nullptr
	const RE::TESBoundObject* GetFavoriteItem(Menu* a_menu, std::uint32_t a_index);

	// The first favorite material of the recipe or improvement of a row, or nullptr
	const RE::TESBoundObject* GetFavoriteMaterial(Menu* a_menu, std::uint32_t a_index);

	// True for an ingredient already chosen for the next potion, or an item or soul gem already chosen for
	// the next enchantment
	bool IsChosen(Menu* a_menu, std::uint32_t a_index);
}
