#include "IniFile.h"

namespace IniFile
{
	void Read(const std::filesystem::path& a_path, const Callback& a_callback)
	{
		constexpr std::string_view UTF8_BOM = "\xEF\xBB\xBF";

		std::ifstream file{ a_path };
		for (std::string line; std::getline(file, line);) {
			// Only the first line can start with it
			const auto text = Trim(std::string_view{ line }.substr(line.starts_with(UTF8_BOM) ? UTF8_BOM.size() : 0));
			const auto separator = text.find('=');
			if (separator != std::string_view::npos && !text.starts_with(';')) {
				a_callback(Trim(text.substr(0, separator)), Trim(text.substr(separator + 1)));
			}
		}
	}

	void ReadFolder(const std::filesystem::path& a_folder, const Callback& a_callback)
	{
		std::set<std::filesystem::path> files;
		std::error_code                 error;
		for (const auto& file : std::filesystem::directory_iterator{ a_folder, error }) {
			if (IsSameKey(file.path().extension().string(), ".ini")) {
				files.insert(file.path());
			}
		}
		for (const auto& file : files) {
			Read(file, a_callback);
		}
	}

	bool IsSameKey(std::string_view a_left, std::string_view a_right)
	{
		return std::ranges::equal(a_left, a_right, [](unsigned char a_l, unsigned char a_r) { return std::tolower(a_l) == std::tolower(a_r); });
	}

	std::string_view Trim(std::string_view a_text)
	{
		constexpr auto BLANK = " \t\r";
		const auto     first = a_text.find_first_not_of(BLANK);
		return first == std::string_view::npos ? std::string_view{} : a_text.substr(first, a_text.find_last_not_of(BLANK) - first + 1);
	}
}
