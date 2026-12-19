#pragma once

namespace Settings
{
	struct Values
	{
		bool enabled{ true };
		bool favoriteAnyItem{ true };
		bool barterFavoriteKey{ true };
		bool fixItemOrder{ true };
		bool debugLog{ false };
	};

	// Reads DontSellIt.ini, must be called once before Get()
	void Load();

	const Values& Get();
}
