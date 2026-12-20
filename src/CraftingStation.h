#pragma once

#include "Settings.h"

namespace CraftingStation
{
	struct Station
	{
		std::string_view name;  // For the log
		bool Settings::Values::*lock;
	};

	// Reads the stations listed in SKSE/Plugins/DontSellIt/*.ini, one file for each supported mod.
	// Must be called once game data is loaded (plugins available)
	void LoadPatchFiles();

	// Vanilla station that the open crafting menu belongs to. Stations added by mods follow the one set in
	// a patch file, or the closest vanilla one: by keyword, then by skill, and the forge for all
	// the others
	const Station& Identify(RE::CraftingSubMenus::CraftingSubMenu* a_menu);
}
