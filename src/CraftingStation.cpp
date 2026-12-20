#include "CraftingStation.h"

#include "IniFile.h"

namespace CraftingStation
{
	namespace
	{
		using BenchType = RE::TESFurniture::WorkBenchData::BenchType;

		constexpr Station FORGE{ "Forge", &Settings::Values::lockForge };
		constexpr Station SMELTER{ "Smelter", &Settings::Values::lockSmelter };
		constexpr Station TANNING_RACK{ "Tanning rack", &Settings::Values::lockTanningRack };
		constexpr Station COOKING_POT{ "Cooking pot", &Settings::Values::lockCookingPot };
		constexpr Station GRINDSTONE{ "Grindstone", &Settings::Values::lockGrindstone };
		constexpr Station ARMOR_WORKBENCH{ "Armor workbench", &Settings::Values::lockArmorWorkbench };
		constexpr Station ENCHANTER{ "Enchanter", &Settings::Values::lockEnchanting };
		constexpr Station ALCHEMY_LAB{ "Alchemy lab", &Settings::Values::lockAlchemy };

		constexpr std::array STATIONS{
			std::addressof(FORGE), std::addressof(SMELTER), std::addressof(TANNING_RACK), std::addressof(COOKING_POT),
			std::addressof(GRINDSTONE), std::addressof(ARMOR_WORKBENCH), std::addressof(ENCHANTER), std::addressof(ALCHEMY_LAB)
		};

		constexpr auto PATCH_FOLDER = "Data/SKSE/Plugins/DontSellIt";

		// Stations listed in the patch files
		std::unordered_map<RE::FormID, const Station*> listedStations;

		struct KeywordRule
		{
			std::string_view keyword;  // Part of the editor ID
			const Station&   station;
		};

		// Checked in order. The smelter comes first: some Creation Club smelters also have a cooking pot
		// keyword. Names are not shortened to "Smelter" or "Oven", because the workbenches of the
		// Hearthfire houses have a keyword for each piece of furniture that they can build.
		constexpr std::array KEYWORD_RULES{
			KeywordRule{ "CraftingSmelter", SMELTER },
			KeywordRule{ "isSmelter", SMELTER },
			KeywordRule{ "CraftingTanningRack", TANNING_RACK },
			KeywordRule{ "isTanning", TANNING_RACK },
			KeywordRule{ "CraftingCookpot", COOKING_POT },
			KeywordRule{ "CookingPot", COOKING_POT },
			KeywordRule{ "CookingSpit", COOKING_POT },
			KeywordRule{ "CampfireCooking", COOKING_POT },
			KeywordRule{ "CraftingCampfire", COOKING_POT },
			KeywordRule{ "CraftingOven", COOKING_POT },
			KeywordRule{ "CraftingBrew", COOKING_POT },
			KeywordRule{ "Churn", COOKING_POT },
			KeywordRule{ "GrainMill", COOKING_POT }
		};

		// Station whose lock is set by this option of DontSellIt.ini, or nullptr
		const Station* FindStation(std::string_view a_option)
		{
			const auto lock = Settings::FindValue(a_option);
			const auto station = lock ? std::ranges::find(STATIONS, lock, &Station::lock) : STATIONS.end();
			return station != STATIONS.end() ? *station : nullptr;
		}

		// Furniture written as "0x123456~Plugin.esp": form ID, then the plugin that adds it. The digits of
		// the load order are ignored: the first two, or the first five for a light plugin (FE index).
		// Returns nullptr if it is badly written or if the plugin is not active.
		const RE::TESFurniture* FindFurniture(std::string_view a_text)
		{
			const auto separator = a_text.find('~');
			if (separator == std::string_view::npos) {
				return nullptr;
			}

			auto id = IniFile::Trim(a_text.substr(0, separator));
			if (id.starts_with("0x") || id.starts_with("0X")) {
				id.remove_prefix(2);
			}

			RE::FormID formID = 0;
			const auto [end, error] = std::from_chars(id.data(), id.data() + id.size(), formID, 16);
			if (error != std::errc{} || end != id.data() + id.size()) {
				return nullptr;
			}

			const auto data = RE::TESDataHandler::GetSingleton();
			const auto plugin = IniFile::Trim(a_text.substr(separator + 1));
			const auto file = data->LookupModByName(plugin);
			const bool isLight = file && file->compileIndex == 0xFE;
			return data->LookupForm<RE::TESFurniture>(formID & (isLight ? 0xFFF : 0xFFFFFF), plugin);
		}

		// All the stations that create items share the same menu and the same bench type
		const Station& IdentifyCreation(const RE::TESFurniture* a_furniture)
		{
			const auto rule = std::ranges::find_if(KEYWORD_RULES, [&](const KeywordRule& a_rule) { return a_furniture->ContainsKeywordString(a_rule.keyword); });
			if (rule != KEYWORD_RULES.end()) {
				return rule->station;
			}

			switch (a_furniture->workBenchData.usesSkill.get()) {
			case RE::ActorValue::kEnchanting:  // Staff enchanter
				return ENCHANTER;
			case RE::ActorValue::kAlchemy:
				return ALCHEMY_LAB;
			default:
				return FORGE;
			}
		}
	}

	void LoadPatchFiles()
	{
		IniFile::ReadFolder(PATCH_FOLDER, [](std::string_view a_furniture, std::string_view a_option) {
			const auto furniture = FindFurniture(a_furniture);
			const auto station = FindStation(a_option);
			if (furniture && station) {
				listedStations.insert_or_assign(furniture->GetFormID(), station);
				logs::info("Patch: {} follows {}", a_furniture, a_option);
			} else {
				logs::warn("Patch: {}={} ignored, {} not found", a_furniture, a_option, furniture ? "option" : "station");
			}
		});
	}

	const Station& Identify(RE::CraftingSubMenus::CraftingSubMenu* a_menu)
	{
		const auto furniture = a_menu->furniture;
		if (!furniture) {
			return FORGE;
		}

		if (const auto listed = listedStations.find(furniture->GetFormID()); listed != listedStations.end()) {
			return *listed->second;
		}

		switch (furniture->workBenchData.benchType.get()) {
		case BenchType::kSmithingWeapon:
			return GRINDSTONE;
		case BenchType::kSmithingArmor:
			return ARMOR_WORKBENCH;
		case BenchType::kEnchanting:
		case BenchType::kEnchantingExperiment:
			return ENCHANTER;
		case BenchType::kAlchemy:
		case BenchType::kAlchemyExperiment:
			return ALCHEMY_LAB;
		default:
			return IdentifyCreation(furniture);
		}
	}
}
