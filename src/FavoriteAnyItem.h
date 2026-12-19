#pragma once

namespace FavoriteAnyItem
{
	// Returns false, leaving the game untouched, if the engine function is not the expected one
	bool Install();

	// Asks the engine function as the inventory menu does, with the patch if it is installed
	bool CanBeFavorited(RE::TESForm* a_form);

	// Asks the original engine function. Requires a successful Install()
	bool CanBeFavoritedInVanilla(RE::TESForm* a_form);
}
