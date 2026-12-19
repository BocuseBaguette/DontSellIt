#include "Settings.h"

namespace Settings
{
	namespace
	{
		Values values;

		// Keeps the default value when the .ini or the key is missing, or when the value is not a number
		void ReadBool(const std::filesystem::path& a_file, const wchar_t* a_key, bool& a_value)
		{
			wchar_t buffer[16]{};
			REX::W32::GetPrivateProfileStringW(L"General", a_key, a_value ? L"1" : L"0", buffer, static_cast<std::uint32_t>(std::size(buffer)), a_file.c_str());

			wchar_t*   end = nullptr;
			const auto number = std::wcstol(buffer, std::addressof(end), 10);
			if (end == buffer) {
				logs::warn("The value of {} in DontSellIt.ini is not a number, default value kept", std::filesystem::path(a_key).string());
				return;
			}
			a_value = number != 0;
		}
	}

	void Load()
	{
		const auto file = std::filesystem::absolute(L"Data\\SKSE\\Plugins\\DontSellIt.ini");
		ReadBool(file, L"bEnabled", values.enabled);
		ReadBool(file, L"bFavoriteAnyItem", values.favoriteAnyItem);
		ReadBool(file, L"bBarterFavoriteKey", values.barterFavoriteKey);
		ReadBool(file, L"bFixItemOrder", values.fixItemOrder);
		ReadBool(file, L"bDebugLog", values.debugLog);

		logs::info("bEnabled={:d}, bFavoriteAnyItem={:d}, bBarterFavoriteKey={:d}, bFixItemOrder={:d}, bDebugLog={:d}", values.enabled, values.favoriteAnyItem, values.barterFavoriteKey, values.fixItemOrder, values.debugLog);
	}

	const Values& Get()
	{
		return values;
	}
}
