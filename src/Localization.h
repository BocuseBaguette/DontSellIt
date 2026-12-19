#pragma once

namespace Localization
{
	// Must be called once game data is loaded (INI settings, archives and interface translator available)
	void Load();

	const std::string& GetLockedMessage();
}
