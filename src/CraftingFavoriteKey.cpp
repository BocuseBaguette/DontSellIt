#include "CraftingFavoriteKey.h"

#include "CraftingRows.h"
#include "FavoriteKey.h"

namespace CraftingFavoriteKey
{
	namespace
	{
		using RE::CraftingSubMenus::EnchantConstructMenu;
		using ExtraLists = std::vector<RE::ExtraDataList*>;

		constexpr auto VANILLA_BAR = "BottomBarInfo";

		bool installed = false;

		// The game uses the same key to rename the enchanted item. It offers it once an item, an enchantment
		// and a soul gem are chosen, and the key is then left to it.
		bool CanRename(CraftingRows::Menu* a_menu)
		{
			const auto enchanting = skyrim_cast<EnchantConstructMenu*>(a_menu);
			return enchanting && enchanting->selected.item && enchanting->selected.soulGem && !enchanting->selected.effects.empty();
		}

		// The player's own item that the favorite key would act on, or nullptr
		RE::InventoryEntryData* GetTarget(CraftingRows::Menu* a_menu)
		{
			// An item already chosen would be used even if it was then added to favorites
			const auto index = CraftingRows::GetSelectedIndex(a_menu);
			const auto item = CanRename(a_menu) || CraftingRows::IsChosen(a_menu, index) ? nullptr : CraftingRows::GetItem(a_menu, index);
			return FavoriteKey::CanToggle(item) ? item : nullptr;
		}

		RE::InventoryEntryData* FindInInventory(const RE::InventoryChanges* a_inventory, const RE::TESBoundObject* a_object)
		{
			if (a_inventory->entryList) {
				for (const auto entry : *a_inventory->entryList) {
					if (entry && entry->object == a_object) {
						return entry;
					}
				}
			}
			return nullptr;
		}

		ExtraLists GetExtraLists(const RE::InventoryEntryData* a_entry)
		{
			ExtraLists lists;
			if (a_entry && a_entry->extraLists) {
				std::ranges::copy_if(*a_entry->extraLists, std::back_inserter(lists), [](const auto a_list) { return a_list != nullptr; });
			}
			return lists;
		}

		// The rows hold copies of the inventory entries. The engine may create or delete an extra data list
		// when a favorite changes, so the copy is brought up to date: the other rows, the order and the
		// selection stay as they are, which rebuilding the whole menu would not guarantee.
		void ToggleAndSync(RE::InventoryChanges* a_inventory, RE::InventoryEntryData* a_item)
		{
			const auto object = a_item->object;
			const auto before = GetExtraLists(FindInInventory(a_inventory, object));
			FavoriteKey::Toggle(a_inventory, a_item);

			const auto entry = FindInInventory(a_inventory, object);
			if (entry == a_item) {
				return;
			}

			const auto after = GetExtraLists(entry);
			auto       lists = GetExtraLists(a_item);
			std::erase_if(lists, [&](const auto a_list) { return !std::ranges::contains(after, a_list); });
			for (const auto list : after) {
				if (!std::ranges::contains(before, list) && !std::ranges::contains(lists, list)) {
					lists.push_back(list);
				}
			}

			if (a_item->extraLists) {
				a_item->extraLists->clear();
			}
			for (const auto list : lists | std::views::reverse) {
				a_item->AddExtraList(list);
			}
		}

		void OnFavoriteKey()
		{
			const auto menu = RE::UI::GetSingleton()->GetMenu<RE::CraftingMenu>();
			const auto subMenu = menu ? menu->GetCraftingSubMenu() : nullptr;
			const auto item = subMenu ? GetTarget(subMenu) : nullptr;
			const auto player = RE::PlayerCharacter::GetSingleton();
			const auto inventory = player ? player->GetInventoryChanges() : nullptr;
			if (!item || !inventory) {
				return;
			}

			ToggleAndSync(inventory, item);

			// Draws the visible rows again, with their star, without rebuilding or sorting the list
			subMenu->craftingMenu.Invoke("UpdateItemList", std::array{ RE::GFxValue{ false } });
		}

		// Hooks EnchantConstructMenu::ProcessUserEvent (vtable slot 5, Address Library ID: SE 268498, AE 215180),
		// where the engine handles the rename key. The key is kept from it while it acts on the favorites.
		struct ProcessUserEvent
		{
			static bool thunk(EnchantConstructMenu* a_this, RE::BSFixedString* a_control)
			{
				const auto isFavoriteKey = a_control && *a_control == RE::UserEvents::GetSingleton()->yButton;
				return (isFavoriteKey && GetTarget(a_this)) || func(a_this, a_control);
			}

			static inline REL::Relocation<decltype(thunk)> func;
		};
	}

	void Install()
	{
		installed = FavoriteKey::AddListener(OnFavoriteKey);
		if (installed) {
			REL::Relocation<std::uintptr_t> vtable{ EnchantConstructMenu::VTABLE[0] };
			ProcessUserEvent::func = vtable.write_vfunc(0x5, ProcessUserEvent::thunk);
			logs::info("Crafting menu favorite key installed");
		}
	}

	void UpdateButton(RE::CraftingSubMenus::CraftingSubMenu* a_menu)
	{
		// The vanilla interface shows the rename button in the same place
		if (installed && !CanRename(a_menu)) {
			FavoriteKey::UpdateButton(a_menu->view.get(), a_menu->craftingMenu, VANILLA_BAR, GetTarget(a_menu));
		}
	}
}
