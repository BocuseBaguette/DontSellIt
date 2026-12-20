#include "CraftingHook.h"

#include "CraftingFavoriteKey.h"
#include "CraftingRows.h"
#include "CraftingStars.h"
#include "CraftingStation.h"
#include "ItemLock.h"
#include "MenuCallbacks.h"
#include "Settings.h"

namespace CraftingHook
{
	namespace
	{
		using RE::CraftingSubMenus::ConstructibleObjectMenu;
		using RE::CraftingSubMenus::EnchantConstructMenu;
		using RE::CraftingSubMenus::SmithingMenu;
		using RE::CraftingSubMenus::CraftingSubMenus::AlchemyMenu;

		// Returns true, after notifying the player, if a favorite locks this row: the item itself, which
		// would be consumed or altered, or a material of the recipe
		bool TryBlock(CraftingRows::Menu* a_menu, std::uint32_t a_index)
		{
			const auto& station = CraftingStation::Identify(a_menu);
			if (!(Settings::Get().*station.lock)) {
				return false;
			}

			if (const auto item = CraftingRows::GetFavoriteItem(a_menu, a_index)) {
				logs::debug("{}: row {} blocked, {} is in favorites", station.name, a_index, item->GetName());
				ItemLock::NotifyItemLocked();
				return true;
			}
			if (const auto material = CraftingRows::GetFavoriteMaterial(a_menu, a_index)) {
				logs::debug("{}: row {} blocked, the material {} is in favorites", station.name, a_index, material->GetName());
				ItemLock::NotifyMaterialLocked();
				return true;
			}

			logs::debug("{}: row {} allowed", station.name, a_index);
			return false;
		}

		std::uint32_t GetIndex(const RE::FxDelegateArgs& a_args)
		{
			const auto hasIndex = a_args.GetArgCount() > 0 && a_args[0].IsNumber() && a_args[0].GetNumber() >= 0;
			return hasIndex ? static_cast<std::uint32_t>(a_args[0].GetNumber()) : UINT32_MAX;
		}

		// Engine callback called by the crafting menu SWF (vanilla and SkyUI) when a row is activated,
		// before the confirmation message. Argument: row index
		template <class Menu>
		struct ChooseItem
		{
			static constexpr std::string_view NAME = "ChooseItem";

			static void thunk(const RE::FxDelegateArgs& a_args)
			{
				const auto menu = static_cast<Menu*>(a_args.GetHandler());
				if (!menu || !TryBlock(menu, GetIndex(a_args))) {
					func(a_args);
				}
			}

			static inline MenuCallbacks::CallbackFn* func = nullptr;
		};

		// Engine callback of the craft button. It has no argument and acts on the highlighted row.
		// Only needed where this row is crafted: the other menus craft with rows that were chosen before
		template <class Menu>
		struct CraftButtonPress
		{
			static constexpr std::string_view NAME = "CraftButtonPress";

			static void thunk(const RE::FxDelegateArgs& a_args)
			{
				const auto menu = static_cast<Menu*>(a_args.GetHandler());
				if (!menu || !TryBlock(menu, menu->currentIndex)) {
					func(a_args);
				}
			}

			static inline MenuCallbacks::CallbackFn* func = nullptr;
		};

		// Hooks Accept (vtable slot 1) of each crafting submenu, where it registers its Scaleform
		// callbacks. Address Library IDs: ConstructibleObjectMenu SE 268466, AE 215135; SmithingMenu
		// SE 268484, AE 215156; EnchantConstructMenu SE 268498, AE 215180; AlchemyMenu SE 268523, AE 215210.
		template <class Menu, template <class> class... Callbacks>
		struct Accept
		{
			static void thunk(Menu* a_this, MenuCallbacks::CallbackProcessor* a_processor)
			{
				static constexpr std::array replacements{
					MenuCallbacks::Replacement{ Callbacks<Menu>::NAME, Callbacks<Menu>::thunk, std::addressof(Callbacks<Menu>::func) }...
				};
				MenuCallbacks::Processor processor{ a_processor, replacements };
				func(a_this, std::addressof(processor));

				const auto station = CraftingStation::Identify(a_this).name;
				(LogResult(station, Callbacks<Menu>::NAME, Callbacks<Menu>::func != nullptr), ...);
			}

			static void LogResult(std::string_view a_station, std::string_view a_callback, bool a_found)
			{
				logs::debug("{} opened: {} {}", a_station, a_callback, a_found ? "hooked" : "not used by this menu");
			}

			static void Install()
			{
				REL::Relocation<std::uintptr_t> vtable{ Menu::VTABLE[0] };
				func = vtable.write_vfunc(0x1, thunk);
			}

			static inline REL::Relocation<decltype(thunk)> func;
		};

		// Hooks SmithingMenu::ProcessUserEvent (vtable slot 5, same vtable as above): the craft key is
		// handled there by the engine, without going through the interface.
		struct ProcessUserEvent
		{
			static bool thunk(SmithingMenu* a_this, RE::BSFixedString* a_control)
			{
				const auto isCraftKey = a_control && *a_control == RE::UserEvents::GetSingleton()->xButton;
				return (isCraftKey && TryBlock(a_this, a_this->currentIndex)) || func(a_this, a_control);
			}

			static void Install()
			{
				REL::Relocation<std::uintptr_t> vtable{ SmithingMenu::VTABLE[0] };
				func = vtable.write_vfunc(0x5, thunk);
			}

			static inline REL::Relocation<decltype(thunk)> func;
		};

		// Hooks CraftingMenu::AdvanceMovie (vtable slot 5, Address Library ID: SE 268432, AE 215111),
		// shared by all the stations. The stars and the favorite button are updated after the interface
		// has run and before it is drawn.
		struct AdvanceMovie
		{
			static void thunk(RE::CraftingMenu* a_this, float a_interval, std::uint32_t a_currentTime)
			{
				func(a_this, a_interval, a_currentTime);
				if (const auto subMenu = a_this->GetCraftingSubMenu()) {
					CraftingStars::Prepare(subMenu);
					CraftingFavoriteKey::UpdateButton(subMenu);
				}
			}

			static void Install()
			{
				REL::Relocation<std::uintptr_t> vtable{ RE::CraftingMenu::VTABLE[0] };
				func = vtable.write_vfunc(0x5, thunk);
			}

			static inline REL::Relocation<decltype(thunk)> func;
		};
	}

	void Install()
	{
		Accept<ConstructibleObjectMenu, ChooseItem, CraftButtonPress>::Install();
		Accept<SmithingMenu, ChooseItem, CraftButtonPress>::Install();
		Accept<EnchantConstructMenu, ChooseItem>::Install();
		Accept<AlchemyMenu, ChooseItem>::Install();
		ProcessUserEvent::Install();
		AdvanceMovie::Install();
		logs::info("Crafting menu hooks installed");
	}
}
