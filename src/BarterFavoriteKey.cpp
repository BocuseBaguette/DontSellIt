#include "BarterFavoriteKey.h"

#include "BarterMenuState.h"
#include "FavoriteKey.h"

namespace BarterFavoriteKey
{
	namespace
	{
		constexpr auto VANILLA_BAR = "BottomBar_mc";

		// The player's own item that the favorite key would act on, or nullptr
		RE::InventoryEntryData* GetTarget(RE::BarterMenu* a_menu)
		{
			const auto entry = BarterMenuState::IsSelling(a_menu) ? BarterMenuState::GetSelectedEntry(a_menu) : nullptr;
			return FavoriteKey::CanToggle(entry) ? entry : nullptr;
		}

		void OnFavoriteKey()
		{
			// The interface refuses input during fades, or while the quantity slider or the search is open
			const auto menu = RE::UI::GetSingleton()->GetMenu<RE::BarterMenu>();
			if (!menu || !BarterMenuState::InvokeBool(menu.get(), { "shouldProcessItemsListInput", "ShouldProcessItemsListInput" }).value_or(false)) {
				return;
			}

			const auto player = RE::PlayerCharacter::GetSingleton();
			const auto inventory = player ? player->GetInventoryChanges() : nullptr;
			const auto entry = GetTarget(menu.get());
			if (!inventory || !entry) {
				return;
			}

			FavoriteKey::Toggle(inventory, entry);

			// Same refresh as the engine after a transfer: the menu reads the whole inventory again, which
			// updates the star, the button and the sale lock. An update message naming the item is not
			// enough, the barter menu only rebuilds its list for a message without any item.
			menu->GetRuntimeData().itemList->Update(player);
		}

		// Hooks BarterMenu::AdvanceMovie (vtable slot 5, Address Library ID: SE 267991, AE 214926).
		// The button is updated after the interface has run and before it is drawn, so that it never
		// flickers when the interface rebuilds its bottom bar.
		struct AdvanceMovie
		{
			static void thunk(RE::BarterMenu* a_this, float a_interval, std::uint32_t a_currentTime)
			{
				func(a_this, a_interval, a_currentTime);
				FavoriteKey::UpdateButton(a_this->uiMovie.get(), a_this->GetRuntimeData().root, VANILLA_BAR, GetTarget(a_this));
			}

			static inline REL::Relocation<decltype(thunk)> func;
		};
	}

	void Install()
	{
		if (!FavoriteKey::AddListener(OnFavoriteKey)) {
			return;
		}

		REL::Relocation<std::uintptr_t> vtable{ RE::BarterMenu::VTABLE[0] };
		AdvanceMovie::func = vtable.write_vfunc(0x5, AdvanceMovie::thunk);
		logs::info("Barter menu favorite key installed");
	}
}
