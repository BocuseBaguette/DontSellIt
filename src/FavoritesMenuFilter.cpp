#include "FavoritesMenuFilter.h"

#include "FavoriteAnyItem.h"

namespace FavoritesMenuFilter
{
	namespace
	{
		using Favorites = RE::BSTArray<RE::FavoritesMenu::Entry>;

		// Set on the first displayed entry. The engine recreates every entry when it rebuilds
		// the list, so a missing mark means that the list has to be filtered again.
		constexpr auto FILTERED_MARK = "dontSellItFiltered";

		bool IsHidden(const RE::GFxValue& a_displayedEntry, const Favorites& a_favorites)
		{
			RE::GFxValue index;
			if (!a_displayedEntry.IsObject() || !a_displayedEntry.GetMember("index", std::addressof(index)) || !index.IsNumber()) {
				return false;
			}

			const auto position = index.GetNumber();
			if (position < 0 || position >= a_favorites.size()) {
				return false;
			}

			// Spells and shouts have no inventory data and are never hidden
			const auto item = a_favorites[static_cast<std::uint32_t>(position)].entryData;
			return item && item->object && !FavoriteAnyItem::CanBeFavoritedInVanilla(item->object);
		}

		bool GetFirstEntry(const RE::GFxValue& a_entryList, RE::GFxValue& a_first)
		{
			return a_entryList.GetArraySize() > 0 && a_entryList.GetElement(0, std::addressof(a_first)) && a_first.IsObject();
		}

		bool NeedsFiltering(const RE::GFxValue& a_entryList)
		{
			RE::GFxValue first;
			return GetFirstEntry(a_entryList, first) && !first.HasMember(FILTERED_MARK);
		}

		std::uint32_t RemoveHiddenEntries(RE::GFxValue& a_entryList, const Favorites& a_favorites)
		{
			std::uint32_t removed = 0;
			for (auto i = a_entryList.GetArraySize(); i-- > 0;) {
				RE::GFxValue entry;
				if (a_entryList.GetElement(i, std::addressof(entry)) && IsHidden(entry, a_favorites) && a_entryList.RemoveElement(i)) {
					++removed;
				}
			}
			return removed;
		}

		void MarkAsFiltered(const RE::GFxValue& a_entryList)
		{
			RE::GFxValue first;
			if (GetFirstEntry(a_entryList, first)) {
				first.SetMember(FILTERED_MARK, true);
			}
		}

		// Finds the displayed list: a_itemList is the menu component, a_entryList its array of entries
		bool GetEntryList(const RE::GFxValue& a_root, RE::GFxValue& a_itemList, RE::GFxValue& a_entryList)
		{
			return a_root.IsObject() &&
			       a_root.GetMember("ItemList", std::addressof(a_itemList)) && a_itemList.IsObject() &&
			       a_itemList.GetMember("entryList", std::addressof(a_entryList)) && a_entryList.IsArray();
		}

		// Only the displayed list is modified: each entry keeps its "index" into the engine's own
		// array, which is what the menu sends back when an item is used.
		void Filter(RE::FavoritesMenu* a_menu)
		{
			const auto& data = a_menu->GetRuntimeData();

			RE::GFxValue itemList;
			RE::GFxValue entryList;
			if (!GetEntryList(data.root, itemList, entryList) || !NeedsFiltering(entryList)) {
				return;
			}

			const auto removed = RemoveHiddenEntries(entryList, data.favorites);
			MarkAsFiltered(entryList);
			if (removed > 0) {
				itemList.Invoke("InvalidateData");
			}
			logs::debug("Favorites menu filtered: {} hidden, {} displayed", removed, entryList.GetArraySize());
		}

		// Hooks FavoritesMenu::AdvanceMovie (vtable slot 5, Address Library ID: SE 268638, AE 215307),
		// called before each frame of the menu is drawn, to hide the favorites that vanilla would not
		// allow. This catches every rebuild of the list, whatever triggered it.
		struct AdvanceMovie
		{
			static void thunk(RE::FavoritesMenu* a_this, float a_interval, std::uint32_t a_currentTime)
			{
				Filter(a_this);
				func(a_this, a_interval, a_currentTime);
			}

			static inline REL::Relocation<decltype(thunk)> func;
		};
	}

	void Install()
	{
		REL::Relocation<std::uintptr_t> vtable{ RE::FavoritesMenu::VTABLE[0] };
		AdvanceMovie::func = vtable.write_vfunc(0x5, AdvanceMovie::thunk);
		logs::info("Favorites menu hook installed");
	}
}
