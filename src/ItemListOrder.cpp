#include "ItemListOrder.h"

namespace ItemListOrder
{
	namespace
	{
		using Item = RE::ItemList::Item;

		// The extra list that tells this copy of the item from the others, or nullptr for a plain stack.
		// The favorite mark and the count are ignored: they change without making it another copy.
		const RE::ExtraDataList* GetIdentity(const RE::InventoryEntryData* a_entry)
		{
			if (a_entry->extraLists) {
				for (const auto extraList : *a_entry->extraLists) {
					if (!extraList) {
						continue;
					}
					for (const auto& extra : *extraList) {
						const auto type = extra.GetType();
						if (type != RE::ExtraDataType::kHotkey && type != RE::ExtraDataType::kCount) {
							return extraList;
						}
					}
				}
			}
			return nullptr;
		}

		bool HaveSameName(RE::StandardItemData& a_left, RE::StandardItemData& a_right)
		{
			// Copied: both names may be generated in the same buffer
			const auto        left = a_left.GetName();
			const std::string leftName = left ? left : "";
			const auto        right = a_right.GetName();
			return leftName == (right ? right : "");
		}

		// Hooks the two calls to the name comparator (Address Library ID: SE 50932, AE 51809) in the sort
		// shared by the inventory and barter menus (SE 50022, AE 50968). The engine orders the rows by
		// name, form ID, then address of the row in memory: as every refresh allocates new rows, identical
		// items were shuffled each time one of them was added to favorites. The last criterion is replaced by the
		// item's own data, which outlives the rows.
		// Comparator identified thanks to jiayev's InventoryRefreshFix (GPL-3.0).
		struct CompareNames
		{
			static std::int32_t thunk(void* a_comparator, Item* const* a_left, Item* const* a_right)
			{
				const auto result = func(a_comparator, a_left, a_right);

				auto&      left = (*a_left)->data;
				auto&      right = (*a_right)->data;
				const auto leftEntry = left.objDesc;
				const auto rightEntry = right.objDesc;
				if (!leftEntry || !rightEntry || leftEntry == rightEntry || leftEntry->object != rightEntry->object || !HaveSameName(left, right)) {
					return result;
				}

				// The owner separates the player's items from the vendor's, listed together
				const auto leftKey = std::pair{ left.owner, reinterpret_cast<std::uintptr_t>(GetIdentity(leftEntry)) };
				const auto rightKey = std::pair{ right.owner, reinterpret_cast<std::uintptr_t>(GetIdentity(rightEntry)) };
				return leftKey == rightKey ? result : leftKey < rightKey ? -1 : 1;
			}

			static inline REL::Relocation<decltype(thunk)> func;
		};

		bool IsCallTo(std::uintptr_t a_address, std::uintptr_t a_target)
		{
			constexpr std::uint8_t CALL = 0xE8;
			std::int32_t           offset = 0;
			std::memcpy(std::addressof(offset), reinterpret_cast<const void*>(a_address + 1), sizeof(offset));
			return *reinterpret_cast<const std::uint8_t*>(a_address) == CALL && a_address + 5 + offset == a_target;
		}
	}

	void Install()
	{
		if (REL::Module::IsVR()) {
			return;
		}

		const REL::Relocation<std::uintptr_t> comparator{ RELOCATION_ID(50932, 51809) };
		const REL::Relocation<std::uintptr_t> sort{ RELOCATION_ID(50022, 50968) };
		const std::array                      calls{
            sort.address() + REL::Relocate(0x4F, 0x70),
            sort.address() + REL::Relocate(0xAD, 0xFF)
		};

		if (!std::ranges::all_of(calls, [&](const auto a_call) { return IsCallTo(a_call, comparator.address()); })) {
			logs::error("The item sort is not the expected function (other game version or mod conflict), identical items may swap rows");
			return;
		}

		CompareNames::func = comparator.address();
		for (const auto call : calls) {
			SKSE::GetTrampoline().write_call<5>(call, CompareNames::thunk);
		}
		logs::info("Item list order hook installed");
	}
}
