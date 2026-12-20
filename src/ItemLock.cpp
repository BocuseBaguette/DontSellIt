#include "ItemLock.h"

#include "Localization.h"

namespace ItemLock
{
	bool IsPlayerFavorite(const RE::TESBoundObject* a_object)
	{
		const auto player = RE::PlayerCharacter::GetSingleton();
		const auto inventory = player ? player->GetInventoryChanges() : nullptr;
		if (!a_object || !inventory || !inventory->entryList) {
			return false;
		}
		return std::ranges::any_of(*inventory->entryList, [&](const RE::InventoryEntryData* a_entry) {
			return a_entry && a_entry->object == a_object && a_entry->IsFavorited();
		});
	}

	void NotifyItemLocked()
	{
		RE::SendHUDMessage::ShowHUDMessage(Localization::GetItemMessage().c_str());
	}

	void NotifyMaterialLocked()
	{
		RE::SendHUDMessage::ShowHUDMessage(Localization::GetMaterialMessage().c_str());
	}
}
