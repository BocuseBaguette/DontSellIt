#include "Localization.h"

namespace Localization
{
	namespace
	{
		constexpr auto LOCKED_KEY = "$DontSellIt_Locked";

		// Kept when the game language has no translation file
		std::string lockedMessage = "Item locked";
	}

	void Load()
	{
		// SKSE only loads the translation files named after an active .esp/.esm/.esl, and this mod has
		// none, so Interface/Translations/DontSellIt_<LANGUAGE>.txt is added to the game's translator here
		SKSE::Translation::ParseTranslation("DontSellIt");
		if (SKSE::Translation::Translate(LOCKED_KEY, lockedMessage)) {
			logs::debug("Message translated");
		} else {
			logs::warn("No translation for the game language, message kept in English");
		}
	}

	const std::string& GetLockedMessage()
	{
		return lockedMessage;
	}
}
