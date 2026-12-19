#pragma once

namespace BarterMenuState
{
	// Calls the first method that exists in the menu and returns a boolean. Several names are needed
	// because vanilla and SkyUI do not use the same case, and ActionScript is case-sensitive.
	std::optional<bool> InvokeBool(RE::BarterMenu* a_menu, std::initializer_list<const char*> a_methods);

	// True when the player is viewing their own items, false for the vendor's items
	bool IsSelling(RE::BarterMenu* a_menu);

	RE::InventoryEntryData* GetSelectedEntry(RE::BarterMenu* a_menu);
}
