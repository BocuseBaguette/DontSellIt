#pragma once

namespace ItemLock
{
	// True if the player holds at least one favorite copy of this item. Used for consumed materials:
	// the engine takes them by type, so a single favorite locks them all
	bool IsPlayerFavorite(const RE::TESBoundObject* a_object);

	// Shows the "Item locked" message
	void NotifyItemLocked();

	// Shows the message for a recipe or an improvement that uses a favorite material
	void NotifyMaterialLocked();
}
