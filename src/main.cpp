#include "BarterFavoriteKey.h"
#include "BarterHook.h"
#include "CraftingFavoriteKey.h"
#include "CraftingHook.h"
#include "CraftingStation.h"
#include "FavoriteAnyItem.h"
#include "FavoritesMenuFilter.h"
#include "ItemListOrder.h"
#include "Localization.h"
#include "Settings.h"

namespace
{
	void OnMessage(SKSE::MessagingInterface::Message* a_message)
	{
		if (a_message->type != SKSE::MessagingInterface::kDataLoaded) {
			return;
		}

		Localization::Load();
		Settings::ReloadAfterMCM();
		CraftingStation::LoadPatchFiles();
		if (Settings::Get().barterFavoriteKey) {
			BarterFavoriteKey::Install();
		}
		if (Settings::Get().craftingFavoriteKey) {
			CraftingFavoriteKey::Install();
		}
	}
}

SKSE_PLUGIN_LOAD(const SKSE::LoadInterface* a_skse)
{
	SKSE::Init(a_skse);
	SKSE::AllocTrampoline(64);  // 14 bytes per replacement function (FavoriteAnyItem, ItemListOrder), plus some margin
	Settings::Load();

	const auto& settings = Settings::Get();
	if (!SKSE::GetMessagingInterface()->RegisterListener(OnMessage)) {
		logs::error("Failed to register the SKSE message listener");
		return false;
	}

	// Always installed: each lock can be switched on or off in the MCM while playing
	BarterHook::Install();
	CraftingHook::Install();

	if (settings.favoriteAnyItem && FavoriteAnyItem::Install()) {
		FavoritesMenuFilter::Install();
	}

	if (settings.fixItemOrder) {
		ItemListOrder::Install();
	}

	return true;
}
