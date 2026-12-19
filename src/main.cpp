#include "BarterFavoriteKey.h"
#include "BarterHook.h"
#include "FavoriteAnyItem.h"
#include "FavoritesMenuFilter.h"
#include "ItemListOrder.h"
#include "Localization.h"
#include "Settings.h"

namespace
{
	void SetLogLevel(spdlog::level::level_enum a_level)
	{
		const auto logger = spdlog::default_logger();
		logger->set_level(a_level);
		logger->flush_on(a_level);
	}

	void OnMessage(SKSE::MessagingInterface::Message* a_message)
	{
		if (a_message->type != SKSE::MessagingInterface::kDataLoaded) {
			return;
		}

		const auto& settings = Settings::Get();
		if (settings.enabled) {
			Localization::Load();
		}
		if (settings.barterFavoriteKey) {
			BarterFavoriteKey::Install();
		}
	}
}

SKSE_PLUGIN_LOAD(const SKSE::LoadInterface* a_skse)
{
	SKSE::Init(a_skse);
	SKSE::AllocTrampoline(64);  // 14 bytes per replacement function (FavoriteAnyItem, ItemListOrder), plus some margin
	Settings::Load();

	const auto& settings = Settings::Get();
	SetLogLevel(settings.debugLog ? spdlog::level::debug : spdlog::level::info);

	if (!SKSE::GetMessagingInterface()->RegisterListener(OnMessage)) {
		logs::error("Failed to register the SKSE message listener");
		return false;
	}

	if (settings.enabled) {
		BarterHook::Install();
	}

	if (settings.favoriteAnyItem && FavoriteAnyItem::Install()) {
		FavoritesMenuFilter::Install();
	}

	if (settings.fixItemOrder) {
		ItemListOrder::Install();
	}

	return true;
}
