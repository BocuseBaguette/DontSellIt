#include "FavoriteAnyItem.h"

namespace FavoriteAnyItem
{
	namespace
	{
		// The original function starts with a null check, which is exactly the size of a near jump.
		// Only that check is overwritten, so the body remains callable for non-null forms.
		constexpr std::array<std::uint8_t, 5> NULL_CHECK{ 0x48, 0x85, 0xC9, 0x74, 0x06 };  // test rcx, rcx; je +6
		constexpr std::array<std::uint8_t, 4> BODY_START{ 0x0F, 0xB6, 0x41, 0x1A };        // movzx eax, byte ptr [rcx+1Ah]

		std::uintptr_t originalBody = 0;

		std::uintptr_t GetEngineFunction()
		{
			static const REL::Relocation<std::uintptr_t> target{ REL::VariantID(50944, 51821, 0x8B8EF0) };
			return target.address();
		}

		template <std::size_t N>
		bool Matches(std::uintptr_t a_address, const std::array<std::uint8_t, N>& a_expected)
		{
			return std::memcmp(reinterpret_cast<const void*>(a_address), a_expected.data(), N) == 0;
		}

		// Replaces FavoritesManager::CanBeFavorited (Address Library ID: SE 50944, AE 51821),
		// which rejects most non-equippable items, so that any inventory item can be added to favorites.
		// Target function identified thanks to powerofthree's Favorite Misc Items (GPL-3.0).
		bool AcceptAnyItem(RE::TESForm* a_form)
		{
			if (!a_form) {
				return false;
			}

			switch (a_form->GetFormType()) {
			case RE::FormType::Scroll:
			case RE::FormType::Armor:
			case RE::FormType::Book:
			case RE::FormType::Ingredient:
			case RE::FormType::Light:
			case RE::FormType::Misc:
			case RE::FormType::Apparatus:
			case RE::FormType::Weapon:
			case RE::FormType::Ammo:
			case RE::FormType::KeyMaster:
			case RE::FormType::AlchemyItem:
			case RE::FormType::Note:
			case RE::FormType::Projectile:
			case RE::FormType::SoulGem:
				return true;
			default:
				return false;
			}
		}
	}

	bool Install()
	{
		const auto address = GetEngineFunction();
		const auto body = address + NULL_CHECK.size();

		if (!Matches(address, NULL_CHECK) || !Matches(body, BODY_START)) {
			logs::error("CanBeFavorited is not the expected function (other game version or mod conflict), vanilla favorites rules kept");
			return false;
		}

		SKSE::GetTrampoline().write_branch<5>(address, AcceptAnyItem);
		originalBody = body;

		logs::info("CanBeFavorited patched");
		return true;
	}

	bool CanBeFavorited(RE::TESForm* a_form)
	{
		return reinterpret_cast<decltype(&AcceptAnyItem)>(GetEngineFunction())(a_form);
	}

	bool CanBeFavoritedInVanilla(RE::TESForm* a_form)
	{
		// Another plugin may have overwritten the whole function after Install()
		if (!Matches(originalBody, BODY_START)) {
			return true;
		}
		return a_form && reinterpret_cast<decltype(&AcceptAnyItem)>(originalBody)(a_form);
	}
}
