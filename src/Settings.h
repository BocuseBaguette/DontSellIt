#pragma once

namespace Settings
{
	struct Values
	{
		// Locks, checked each time they are needed
		bool lockBarter{ true };
		bool lockForge{ false };
		bool lockSmelter{ false };
		bool lockTanningRack{ false };
		bool lockCookingPot{ false };
		bool lockGrindstone{ false };
		bool lockArmorWorkbench{ false };
		bool lockEnchanting{ false };
		bool lockAlchemy{ false };

		// Applied by Load()
		bool debugLog{ false };

		// Only read when the game starts
		bool favoriteAnyItem{ true };
		bool barterFavoriteKey{ true };
		bool craftingFavoriteKey{ true };
		bool fixItemOrder{ true };
	};

	// Reads the options from a single source: the MCM if it is installed, or the choices made in the
	// installer, or DontSellIt.ini. Also sets the log level. Must be called once before Get()
	void Load();

	// Reads the options again each time the menu that contains the MCM is closed
	void ReloadAfterMCM();

	// Value set by an option of DontSellIt.ini, or nullptr if there is no such option
	bool Values::* FindValue(std::string_view a_key);

	const Values& Get();
}
