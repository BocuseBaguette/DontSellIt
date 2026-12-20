#include "Localization.h"

namespace Localization
{
	namespace
	{
		constexpr auto ITEM_KEY = "$DontSellIt_Locked";
		constexpr auto MATERIAL_KEY = "$DontSellIt_MaterialLocked";

		// Kept when the game language has no translation file
		std::string itemMessage = "Item locked";
		std::string materialMessage = "A required material is in your favorites";
	}

	void Load()
	{
		// SKSE only loads the translation files named after an active .esp/.esm/.esl, and the one of this mod
		// is optional, so Interface/Translations/DontSellIt_<LANGUAGE>.txt is added to the game's translator here
		SKSE::Translation::ParseTranslation("DontSellIt");
		const auto itemTranslated = SKSE::Translation::Translate(ITEM_KEY, itemMessage);
		const auto materialTranslated = SKSE::Translation::Translate(MATERIAL_KEY, materialMessage);
		if (itemTranslated && materialTranslated) {
			logs::debug("Messages translated");
		} else {
			logs::warn("No translation for the game language, messages kept in English");
		}
	}

	const std::string& GetItemMessage()
	{
		return itemMessage;
	}

	const std::string& GetMaterialMessage()
	{
		return materialMessage;
	}
}
