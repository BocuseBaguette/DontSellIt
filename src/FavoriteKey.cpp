#include "FavoriteKey.h"

#include "FavoriteAnyItem.h"

namespace FavoriteKey
{
	namespace
	{
		// User event of the favorite key in item menus. The control map links it to the key chosen by
		// the player, so the action and the icon both follow any remapping.
		constexpr auto FAVORITE_EVENT = "YButton";
		constexpr auto FAVORITE_CONTEXT = RE::UserEvents::INPUT_CONTEXT_ID::kItemMenu;

		// Same labels as the inventory menu, translated by the interface
		constexpr auto FAVORITE_LABEL = "$Favorite";
		constexpr auto UNFAVORITE_LABEL = "$Unfavorite";
		constexpr auto NO_LABEL = "";

		// First free button of the vanilla bottom bar, after "Sell" and "Exit"
		constexpr auto          VANILLA_BUTTON = "Button2";
		constexpr std::uint32_t VANILLA_BUTTON_INDEX = 2;

		void AddFavorite(RE::InventoryChanges* a_inventory, RE::InventoryEntryData* a_entry)
		{
			const auto hasExtraList = a_entry->extraLists && !a_entry->extraLists->empty();
			a_inventory->SetFavorite(a_entry, hasExtraList ? a_entry->extraLists->front() : nullptr);
		}

		void RemoveFavorite(RE::InventoryChanges* a_inventory, RE::InventoryEntryData* a_entry)
		{
			// Copied first: the engine may modify the list while removing a favorite
			std::vector<RE::ExtraDataList*> favorites;
			for (const auto extraList : *a_entry->extraLists) {
				if (extraList && extraList->HasType<RE::ExtraHotkey>()) {
					favorites.push_back(extraList);
				}
			}
			for (const auto extraList : favorites) {
				a_inventory->RemoveFavorite(a_entry, extraList);
			}
		}

		// Receives the input events once the engine has translated the keys into user events
		class InputSink : public RE::BSTEventSink<RE::InputEvent*>
		{
		public:
			RE::BSEventNotifyControl ProcessEvent(RE::InputEvent* const* a_events, RE::BSTEventSource<RE::InputEvent*>*) override
			{
				for (auto event = a_events ? *a_events : nullptr; event; event = event->next) {
					const auto button = event->AsButtonEvent();
					if (button && button->IsDown() && event->QUserEvent() == FAVORITE_EVENT) {
						OnFavoriteKey();
						break;
					}
				}
				return RE::BSEventNotifyControl::kContinue;
			}

			std::vector<Callback*> listeners;

		private:
			void OnFavoriteKey() const
			{
				if (RE::UI::GetSingleton()->IsModalMenuOpen() || RE::ControlMap::GetSingleton()->GetRuntimeData().textEntryCount > 0) {
					return;
				}
				for (const auto listener : listeners) {
					listener();
				}
			}
		};

		bool HasLabel(const RE::GFxValue& a_button, std::string_view a_label)
		{
			RE::GFxValue label;
			return a_button.IsObject() && a_button.GetMember("label", std::addressof(label)) && label.IsString() && label.GetString() == a_label;
		}

		// SkyUI and its derivatives: the panel finds the icon itself from the user event
		void ShowPanelButton(RE::GFxMovieView* a_movie, RE::GFxValue& a_panel, const char* a_label)
		{
			RE::GFxValue buttons;
			if (!a_panel.GetMember("buttons", std::addressof(buttons)) || !buttons.IsArray()) {
				return;
			}

			RE::GFxValue previous;
			for (std::uint32_t i = 0; i < buttons.GetArraySize(); ++i) {
				RE::GFxValue button;
				buttons.GetElement(i, std::addressof(button));
				if (HasLabel(button, a_label)) {
					return;
				}
				if (HasLabel(button, FAVORITE_LABEL) || HasLabel(button, UNFAVORITE_LABEL)) {
					previous = button;
				}
			}

			RE::GFxValue controls;
			a_movie->CreateObject(std::addressof(controls));
			controls.SetMember("name", FAVORITE_EVENT);
			controls.SetMember("context", std::to_underlying(FAVORITE_CONTEXT));

			RE::GFxValue data;
			a_movie->CreateObject(std::addressof(data));
			data.SetMember("text", a_label);
			data.SetMember("controls", controls);

			if (previous.IsObject()) {
				previous.Invoke("setButtonData", std::array{ data });
			} else {
				a_panel.Invoke("addButton", std::array{ data });
			}
			a_panel.Invoke("updateButtons", std::array{ RE::GFxValue{ true } });
		}

		// The engine's key names are also the names of the vanilla icons. Empty if no key is mapped.
		RE::BSFixedString GetKeyName(RE::INPUT_DEVICE a_device)
		{
			RE::BSFixedString name;
			const auto        key = RE::ControlMap::GetSingleton()->GetMappedKey(FAVORITE_EVENT, a_device, FAVORITE_CONTEXT);
			if (key != RE::ControlMap::kInvalid) {
				RE::BSInputDeviceManager::GetSingleton()->GetButtonNameFromID(a_device, static_cast<std::int32_t>(key), name);
			}
			return name;
		}

		// The art is set on the button itself: the bottom bar of recent game versions would remap it again
		void SetVanillaArt(RE::GFxMovieView* a_movie, RE::GFxValue& a_button)
		{
			const auto keyboard = GetKeyName(RE::INPUT_DEVICE::kKeyboard);
			const auto keyOrMouse = keyboard.empty() ? GetKeyName(RE::INPUT_DEVICE::kMouse) : keyboard;
			const auto gamepad = GetKeyName(RE::INPUT_DEVICE::kGamepad);

			RE::GFxValue art;
			a_movie->CreateObject(std::addressof(art));
			art.SetMember("PCArt", keyOrMouse.c_str());
			art.SetMember("XBoxArt", gamepad.c_str());
			a_button.Invoke("SetArt", std::array{ art });
		}

		void ShowVanillaButton(RE::GFxMovieView* a_movie, RE::GFxValue& a_bottomBar, const char* a_label)
		{
			RE::GFxValue button;
			if (!a_bottomBar.GetMember(VANILLA_BUTTON, std::addressof(button)) || !button.IsObject() || HasLabel(button, a_label)) {
				return;
			}

			SetVanillaArt(a_movie, button);
			a_bottomBar.Invoke("SetButtonText", std::array{ RE::GFxValue{ a_label }, RE::GFxValue{ VANILLA_BUTTON_INDEX } });
		}
	}

	bool AddListener(Callback* a_callback)
	{
		static InputSink inputSink;
		if (inputSink.listeners.empty()) {
			const auto inputManager = RE::BSInputDeviceManager::GetSingleton();
			if (!inputManager) {
				logs::error("Input devices not available, the favorite key will not work in the barter and crafting menus");
				return false;
			}
			inputManager->AddEventSink(std::addressof(inputSink));
		}
		inputSink.listeners.push_back(a_callback);
		return true;
	}

	bool CanToggle(const RE::InventoryEntryData* a_entry)
	{
		return a_entry && a_entry->object && (a_entry->IsFavorited() || FavoriteAnyItem::CanBeFavorited(a_entry->object));
	}

	void Toggle(RE::InventoryChanges* a_inventory, RE::InventoryEntryData* a_entry)
	{
		const auto favorite = !a_entry->IsFavorited();
		logs::debug("Favorite key: {} {}", favorite ? "adding to favorites" : "removing from favorites", a_entry->object->GetName());
		if (favorite) {
			AddFavorite(a_inventory, a_entry);
		} else {
			RemoveFavorite(a_inventory, a_entry);
		}
	}

	void UpdateButton(RE::GFxMovieView* a_movie, const RE::GFxValue& a_menu, const char* a_vanillaBar, const RE::InventoryEntryData* a_entry)
	{
		if (!a_movie || !a_menu.IsObject()) {
			return;
		}

		const auto label = !a_entry ? NO_LABEL : a_entry->IsFavorited() ? UNFAVORITE_LABEL : FAVORITE_LABEL;

		RE::GFxValue bar;
		if (a_menu.GetMember("navPanel", std::addressof(bar)) && bar.IsObject()) {
			// SkyUI clears the whole panel itself when the selection changes
			if (a_entry) {
				ShowPanelButton(a_movie, bar, label);
			}
		} else if (a_menu.GetMember(a_vanillaBar, std::addressof(bar)) && bar.IsObject()) {
			ShowVanillaButton(a_movie, bar, label);
		}
	}
}
