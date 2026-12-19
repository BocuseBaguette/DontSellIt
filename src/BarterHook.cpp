#include "BarterHook.h"

#include "BarterMenuState.h"
#include "Localization.h"

namespace BarterHook
{
	namespace
	{
		using CallbackFn = RE::FxDelegateHandler::CallbackFn;
		using CallbackProcessor = RE::FxDelegateHandler::CallbackProcessor;

		// Engine callback called by the barter menu SWF (vanilla and SkyUI) to commit a transaction.
		// Arguments: amount, unit price, isViewingVendorItems
		constexpr std::string_view ITEM_SELECT = "ItemSelect";

		// ActionScript method of the menu (vanilla and SkyUI) called when an item is activated,
		// before the quantity slider and the vendor gold warning
		constexpr auto ON_ITEM_SELECT = "onItemSelect";
		constexpr auto ORIGINAL_ON_ITEM_SELECT = "dontSellItOnItemSelect";

		CallbackFn* originalItemSelect = nullptr;

		// Must be called during a sale. Returns true, after notifying the player, if the item is locked
		bool TryBlockSale(RE::BarterMenu* a_menu)
		{
			// True as soon as one item of the stack is favorited: the whole stack is locked
			const auto entry = BarterMenuState::GetSelectedEntry(a_menu);
			if (!entry || !entry->IsFavorited()) {
				return false;
			}

			logs::debug("Blocked the sale of a favorited item");
			RE::SendHUDMessage::ShowHUDMessage(Localization::GetLockedMessage().c_str());
			return true;
		}

		// Safety net for interfaces without onItemSelect: last step before the item is sold
		void ItemSelect(const RE::FxDelegateArgs& a_args)
		{
			const auto menu = static_cast<RE::BarterMenu*>(a_args.GetHandler());
			const auto hasMode = a_args.GetArgCount() >= 3 && a_args[2].IsBool();
			const auto isSale = menu && (hasMode ? !a_args[2].GetBool() : BarterMenuState::IsSelling(menu));
			if (!isSale || !TryBlockSale(menu)) {
				originalItemSelect(a_args);
			}
		}

		// Replaces onItemSelect in the loaded movie, the SWF file is untouched
		class OnItemSelect : public RE::GFxFunctionHandler
		{
		public:
			void Call(Params& a_params) override
			{
				const auto menu = RE::UI::GetSingleton()->GetMenu<RE::BarterMenu>();
				if (menu && BarterMenuState::IsSelling(menu.get()) && TryBlockSale(menu.get())) {
					return;
				}
				if (a_params.thisPtr && a_params.thisPtr->IsObject()) {
					a_params.thisPtr->Invoke(ORIGINAL_ON_ITEM_SELECT, a_params.retVal, a_params.args, a_params.argCount);
				}
			}
		};

		// The original method is kept in the menu object itself, which also marks it as overridden
		void OverrideOnItemSelect(RE::BarterMenu* a_menu)
		{
			auto& root = a_menu->GetRuntimeData().root;
			if (!a_menu->uiMovie || !root.IsObject() || root.HasMember(ORIGINAL_ON_ITEM_SELECT)) {
				return;
			}

			RE::GFxValue original;
			if (!root.GetMember(ON_ITEM_SELECT, std::addressof(original)) || !original.IsObject()) {
				return;
			}

			RE::GFxValue replacement;
			const auto   handler = RE::make_gptr<OnItemSelect>();
			a_menu->uiMovie->CreateFunction(std::addressof(replacement), handler.get());
			if (replacement.IsObject() && root.SetMember(ORIGINAL_ON_ITEM_SELECT, original)) {
				root.SetMember(ON_ITEM_SELECT, replacement);
				logs::debug("Barter menu onItemSelect overridden");
			}
		}

		// Forwards every callback to the engine, swapping ItemSelect for ours
		class Processor : public CallbackProcessor
		{
		public:
			explicit Processor(CallbackProcessor* a_inner) :
				inner(a_inner)
			{}

			void Process(const RE::GString& a_methodName, CallbackFn* a_method) override
			{
				if (a_method && ITEM_SELECT == a_methodName.c_str()) {
					originalItemSelect = a_method;
					a_method = ItemSelect;
					found = true;
				}
				inner->Process(a_methodName, a_method);
			}

			bool found{ false };

		private:
			CallbackProcessor* inner;
		};

		// The menu registers its callbacks each time it opens, the result is only logged once
		void LogHookResultOnce(bool a_found)
		{
			static bool logged = false;
			if (logged) {
				return;
			}
			logged = true;

			if (a_found) {
				logs::debug("Barter menu callback hooked");
			} else {
				logs::error("Callback {} not found, sales are only blocked if the interface has {}", ITEM_SELECT, ON_ITEM_SELECT);
			}
		}

		// Hooks BarterMenu::Accept (vtable slot 1, Address Library ID: SE 267991, AE 214926),
		// where the menu registers its Scaleform callbacks, to intercept ItemSelect.
		struct Accept
		{
			static void thunk(RE::BarterMenu* a_this, CallbackProcessor* a_processor)
			{
				Processor processor{ a_processor };
				func(a_this, std::addressof(processor));
				LogHookResultOnce(processor.found);
			}

			static inline REL::Relocation<decltype(thunk)> func;
		};

		// Hooks BarterMenu::AdvanceMovie (vtable slot 5, same vtable as above), called before each
		// frame of the menu, to override onItemSelect as soon as the interface is ready.
		struct AdvanceMovie
		{
			static void thunk(RE::BarterMenu* a_this, float a_interval, std::uint32_t a_currentTime)
			{
				OverrideOnItemSelect(a_this);
				func(a_this, a_interval, a_currentTime);
			}

			static inline REL::Relocation<decltype(thunk)> func;
		};
	}

	void Install()
	{
		REL::Relocation<std::uintptr_t> vtable{ RE::BarterMenu::VTABLE[0] };
		Accept::func = vtable.write_vfunc(0x1, Accept::thunk);
		AdvanceMovie::func = vtable.write_vfunc(0x5, AdvanceMovie::thunk);
		logs::info("Barter menu hooks installed");
	}
}
