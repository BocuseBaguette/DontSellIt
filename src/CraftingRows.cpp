#include "CraftingRows.h"

#include "ItemLock.h"

namespace CraftingRows
{
	namespace
	{
		using RE::CraftingSubMenus::ConstructibleObjectMenu;
		using RE::CraftingSubMenus::EnchantConstructMenu;
		using RE::CraftingSubMenus::SmithingMenu;
		using RE::CraftingSubMenus::CraftingSubMenus::AlchemyMenu;

		template <class List>
		auto GetRow(List& a_list, std::uint32_t a_index)
		{
			return a_index < a_list.size() ? std::addressof(a_list[a_index]) : nullptr;
		}

		const RE::BGSConstructibleObject* GetRecipe(Menu* a_menu, std::uint32_t a_index)
		{
			if (const auto creation = skyrim_cast<ConstructibleObjectMenu*>(a_menu)) {
				const auto row = GetRow(creation->recipes, a_index);
				return row ? row->constructibleObject : nullptr;
			}
			if (const auto tempering = skyrim_cast<SmithingMenu*>(a_menu)) {
				const auto row = GetRow(tempering->recipes, a_index);
				return row ? row->constructibleObject : nullptr;
			}
			return nullptr;
		}
	}

	std::uint32_t GetSelectedIndex(Menu* a_menu)
	{
		if (const auto creation = skyrim_cast<ConstructibleObjectMenu*>(a_menu)) {
			return creation->currentIndex;
		}
		if (const auto tempering = skyrim_cast<SmithingMenu*>(a_menu)) {
			return tempering->currentIndex;
		}
		if (const auto enchanting = skyrim_cast<EnchantConstructMenu*>(a_menu)) {
			return enchanting->highlightIndex;
		}
		const auto alchemy = skyrim_cast<AlchemyMenu*>(a_menu);
		return alchemy ? alchemy->currentIngredientIdx : UINT32_MAX;
	}

	RE::InventoryEntryData* GetItem(Menu* a_menu, std::uint32_t a_index)
	{
		if (const auto tempering = skyrim_cast<SmithingMenu*>(a_menu)) {
			// Declared as a form in CommonLib, but SKSE reads an inventory entry there (Hooks_Scaleform.cpp)
			const auto row = GetRow(tempering->recipes, a_index);
			return row ? reinterpret_cast<RE::InventoryEntryData*>(row->item) : nullptr;
		}
		if (const auto enchanting = skyrim_cast<EnchantConstructMenu*>(a_menu)) {
			using FilterFlag = EnchantConstructMenu::FilterFlag;

			// Items to disenchant, items to enchant, soul gems and enchantments all share one list
			const auto row = GetRow(enchanting->listEntries, a_index);
			const auto entry = row ? row->get() : nullptr;
			const auto isItem = entry && entry->filterFlag.none(FilterFlag::EffectWeapon, FilterFlag::EffectArmor);
			return isItem ? static_cast<EnchantConstructMenu::ItemChangeEntry*>(entry)->data : nullptr;
		}
		if (const auto alchemy = skyrim_cast<AlchemyMenu*>(a_menu)) {
			const auto row = GetRow(alchemy->ingredientEntries, a_index);
			return row ? row->ingredient : nullptr;
		}
		return nullptr;
	}

	const RE::TESBoundObject* GetFavoriteItem(Menu* a_menu, std::uint32_t a_index)
	{
		const auto item = GetItem(a_menu, a_index);
		return item && item->IsFavorited() ? item->object : nullptr;
	}

	const RE::TESBoundObject* GetFavoriteMaterial(Menu* a_menu, std::uint32_t a_index)
	{
		const RE::TESBoundObject* favorite = nullptr;
		if (const auto recipe = GetRecipe(a_menu, a_index)) {
			recipe->requiredItems.ForEachContainerObject([&](const RE::ContainerObject& a_material) {
				if (!ItemLock::IsPlayerFavorite(a_material.obj)) {
					return RE::BSContainer::ForEachResult::kContinue;
				}
				favorite = a_material.obj;
				return RE::BSContainer::ForEachResult::kStop;
			});
		}
		return favorite;
	}

	bool IsChosen(Menu* a_menu, std::uint32_t a_index)
	{
		if (const auto enchanting = skyrim_cast<EnchantConstructMenu*>(a_menu)) {
			const auto row = GetRow(enchanting->listEntries, a_index);
			return row && *row && (*row)->selected;
		}
		const auto alchemy = skyrim_cast<AlchemyMenu*>(a_menu);
		const auto row = alchemy ? GetRow(alchemy->ingredientEntries, a_index) : nullptr;
		return row && row->isSelected;
	}
}
