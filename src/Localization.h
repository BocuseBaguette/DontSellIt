#pragma once

namespace Localization
{
	// Must be called once game data is loaded (INI settings, archives and interface translator available)
	void Load();

	// A favorite item cannot be sold, improved, enchanted or used
	const std::string& GetItemMessage();

	// A recipe uses a favorite material
	const std::string& GetMaterialMessage();
}
