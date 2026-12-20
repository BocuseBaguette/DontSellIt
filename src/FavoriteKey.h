#pragma once

// Favorite key of the inventory, shared by the menus where the game does not support it
namespace FavoriteKey
{
	using Callback = void();

	// Calls the function each time the key is pressed, except while a message box or a text field is open.
	// Must be called once game data is loaded (input devices available)
	bool AddListener(Callback* a_callback);

	// An existing favorite can always be removed, even if the current rules would not allow adding it
	bool CanToggle(const RE::InventoryEntryData* a_entry);

	void Toggle(RE::InventoryChanges* a_inventory, RE::InventoryEntryData* a_entry);

	// Shows the button for this item in the bottom bar, or hides it without any item. Only touches the
	// interface when the button is missing or outdated, so it can be called on every frame.
	// a_vanillaBar: name of the bottom bar in the vanilla version of the menu
	void UpdateButton(RE::GFxMovieView* a_movie, const RE::GFxValue& a_menu, const char* a_vanillaBar, const RE::InventoryEntryData* a_entry);
}
