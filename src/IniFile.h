#pragma once

// Minimal reader for "key = value" files
namespace IniFile
{
	using Callback = std::function<void(std::string_view a_key, std::string_view a_value)>;

	// Calls the function for each "key = value" line. Comments and sections are skipped. The Windows .ini
	// functions are not used: they miss the first section of the files written by MCM Helper, which start
	// with a UTF-8 BOM.
	void Read(const std::filesystem::path& a_path, const Callback& a_callback);

	// Reads all the .ini files of a folder, sorted by name. Does nothing if the folder does not exist
	void ReadFolder(const std::filesystem::path& a_folder, const Callback& a_callback);

	// Ignores the case, like the keys of an .ini file
	bool IsSameKey(std::string_view a_left, std::string_view a_right);

	std::string_view Trim(std::string_view a_text);
}
