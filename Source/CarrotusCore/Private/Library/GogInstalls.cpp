#include "Library/GogInstalls.h"

#include "Library/Editions.h"

#include <algorithm>
#include <system_error>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <string>
#endif

namespace Carrotus
{
#ifdef _WIN32
	namespace
	{
		/** A text of the registry; empty where there is none. */
		std::wstring RegistryText(HKEY Root, const std::wstring& Key, const wchar_t* Value, DWORD View)
		{
			DWORD Size = 0;
			if (RegGetValueW(Root, Key.c_str(), Value, RRF_RT_REG_SZ | View, nullptr, nullptr, &Size) != ERROR_SUCCESS)
			{
				return {};
			}
			std::wstring Text(Size / sizeof(wchar_t), L'\0');
			if (RegGetValueW(Root, Key.c_str(), Value, RRF_RT_REG_SZ | View, nullptr, Text.data(), &Size) != ERROR_SUCCESS)
			{
				return {};
			}
			Text.resize(Text.find(L'\0') == std::wstring::npos ? Text.size() : Text.find(L'\0'));
			return Text;
		}
	}
#endif

	std::vector<std::filesystem::path> GogInstallFolders()
	{
		std::vector<std::filesystem::path> Folders;
#ifdef _WIN32
		// GOG is a 32-bit program, so its entries lie in the registry's 32-bit view; the 64-bit one costs nothing to ask too.
		for (const FEdition& Edition : KnownEditions())
		{
			const std::wstring Key = L"SOFTWARE\\GOG.com\\Games\\" + std::wstring(Edition.GogProduct.begin(), Edition.GogProduct.end());
			for (const HKEY Root : {HKEY_LOCAL_MACHINE, HKEY_CURRENT_USER})
			{
				for (const DWORD View : {static_cast<DWORD>(RRF_SUBKEY_WOW6432KEY), static_cast<DWORD>(RRF_SUBKEY_WOW6464KEY)})
				{
					const std::filesystem::path Folder = RegistryText(Root, Key, L"path", View);
					std::error_code Error;
					if (!Folder.empty() && std::filesystem::is_directory(Folder, Error)
						&& std::find(Folders.begin(), Folders.end(), Folder) == Folders.end())
					{
						Folders.push_back(Folder);
					}
				}
			}
		}
#endif
		return Folders;
	}
}
