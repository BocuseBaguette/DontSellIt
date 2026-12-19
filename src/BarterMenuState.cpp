#include "BarterMenuState.h"

namespace BarterMenuState
{
	std::optional<bool> InvokeBool(RE::BarterMenu* a_menu, std::initializer_list<const char*> a_methods)
	{
		auto& root = a_menu->GetRuntimeData().root;
		if (!root.IsObject()) {
			return std::nullopt;
		}

		for (const auto method : a_methods) {
			RE::GFxValue result;
			if (root.Invoke(method, std::addressof(result)) && result.IsBool()) {
				return result.GetBool();
			}
		}
		return std::nullopt;
	}

	// BarterMenu::IsViewingVendorItems() from CommonLib is not used: it only knows the SkyUI
	// name, and returns false both for a sale and for a failed call.
	bool IsSelling(RE::BarterMenu* a_menu)
	{
		const auto isBuying = InvokeBool(a_menu, { "isViewingVendorItems", "IsViewingVendorItems" });
		return isBuying && !*isBuying;
	}

	RE::InventoryEntryData* GetSelectedEntry(RE::BarterMenu* a_menu)
	{
		const auto itemList = a_menu->GetRuntimeData().itemList;
		const auto item = itemList ? itemList->GetSelectedItem() : nullptr;
		return item ? item->data.objDesc : nullptr;
	}
}
