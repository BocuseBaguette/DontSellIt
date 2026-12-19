#pragma once

namespace ItemListOrder
{
	// Keeps the rows of identical items in place when an item menu rebuilds its list.
	// Leaves the game untouched if the engine code is not the expected one.
	void Install();
}
