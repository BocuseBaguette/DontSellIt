#include "Settings.h"

#include "IniFile.h"

namespace Settings
{
	namespace
	{
		struct Option
		{
			std::string_view key;
			bool Values::*   value;
		};

		constexpr std::array OPTIONS{
			Option{ "bEnabled", &Values::lockBarter },
			Option{ "bLockForge", &Values::lockForge },
			Option{ "bLockSmelter", &Values::lockSmelter },
			Option{ "bLockTanningRack", &Values::lockTanningRack },
			Option{ "bLockCookingPot", &Values::lockCookingPot },
			Option{ "bLockGrindstone", &Values::lockGrindstone },
			Option{ "bLockArmorWorkbench", &Values::lockArmorWorkbench },
			Option{ "bLockEnchanting", &Values::lockEnchanting },
			Option{ "bLockAlchemy", &Values::lockAlchemy },
			Option{ "bFavoriteAnyItem", &Values::favoriteAnyItem },
			Option{ "bBarterFavoriteKey", &Values::barterFavoriteKey },
			Option{ "bCraftingFavoriteKey", &Values::craftingFavoriteKey },
			Option{ "bFixItemOrder", &Values::fixItemOrder },
			Option{ "bDebugLog", &Values::debugLog }
		};

		constexpr auto MCM_HELPER = "Data/SKSE/Plugins/MCMHelper.dll";
		constexpr auto MCM_PAGE = "Data/MCM/Config/DontSellIt/config.json";
		constexpr auto MCM_FILE = "Data/MCM/Settings/DontSellIt.ini";
		constexpr auto INSTALLER_FOLDER = "Data/SKSE/Plugins/DontSellIt/Settings";
		constexpr auto PLUGIN_FILE = "Data/SKSE/Plugins/DontSellIt.ini";

		Values values;

		const Option* FindOption(std::string_view a_key)
		{
			const auto option = std::ranges::find_if(OPTIONS, [&](const Option& a_option) { return IniFile::IsSameKey(a_option.key, a_key); });
			return option != OPTIONS.end() ? std::addressof(*option) : nullptr;
		}

		bool Exists(const char* a_path)
		{
			std::error_code error;
			return std::filesystem::exists(a_path, error);
		}

		// Both are checked: MCM Helper may be there for other mods only
		bool IsMCMInstalled()
		{
			return Exists(MCM_HELPER) && Exists(MCM_PAGE);
		}

		void ApplyLogLevel()
		{
			const auto level = values.debugLog ? spdlog::level::debug : spdlog::level::info;
			const auto logger = spdlog::default_logger();
			logger->set_level(level);
			logger->flush_on(level);
		}

		class MenuSink : public RE::BSTEventSink<RE::MenuOpenCloseEvent>
		{
		public:
			RE::BSEventNotifyControl ProcessEvent(const RE::MenuOpenCloseEvent* a_event, RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override
			{
				if (a_event && !a_event->opening && a_event->menuName == RE::JournalMenu::MENU_NAME) {
					Load();
				}
				return RE::BSEventNotifyControl::kContinue;
			}
		};
	}

	void Load()
	{
		// Options missing from the source keep their default value. The MCM only writes the options changed
		// by the player, and shows the same default values for the others.
		Values     loaded;
		const auto setOption = [&](std::string_view a_key, std::string_view a_value) {
			const auto option = FindOption(a_key);
			if (!option) {
				return;
			}

			int number = 0;
			if (std::from_chars(a_value.data(), a_value.data() + a_value.size(), number).ec != std::errc{}) {
				logs::warn("The value of {} is not a number, ignored", option->key);
				return;
			}
			loaded.*option->value = number != 0;
		};

		// Only one source is read, the first one that is installed
		std::string_view source;
		if (IsMCMInstalled()) {
			source = "MCM";
			IniFile::Read(MCM_FILE, setOption);
		} else if (Exists(INSTALLER_FOLDER)) {
			source = "installer";
			IniFile::ReadFolder(INSTALLER_FOLDER, setOption);
		} else {
			source = "DontSellIt.ini";
			IniFile::Read(PLUGIN_FILE, setOption);
		}
		values = loaded;
		ApplyLogLevel();

		std::string summary;
		for (const auto& option : OPTIONS) {
			summary += std::format(" {}={:d}", option.key, values.*option.value);
		}

		// Load() runs each time the menu that contains the MCM is closed, even if nothing was changed
		static std::string lastSummary;
		if (summary != lastSummary) {
			logs::info("Settings ({}):{}", source, summary);
			lastSummary = summary;
		}
	}

	void ReloadAfterMCM()
	{
		if (IsMCMInstalled()) {
			static MenuSink menuSink;
			RE::UI::GetSingleton()->AddEventSink(std::addressof(menuSink));
		}
	}

	bool Values::* FindValue(std::string_view a_key)
	{
		const auto option = FindOption(a_key);
		return option ? option->value : nullptr;
	}

	const Values& Get()
	{
		return values;
	}
}
