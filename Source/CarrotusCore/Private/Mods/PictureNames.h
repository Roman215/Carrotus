#pragma once

#include <format>
#include <string>
#include <string_view>

namespace Carrotus::Mods
{
	/** With a title, where it has one, for people to find it by: "sprites/shared/001-walks-right". */
	inline std::string NumberedName(std::string_view Folder, std::size_t Number, std::string_view Title = {})
	{
		return std::format("{}/{:03}{}{}", Folder, Number, Title.empty() ? "" : "-", Title);
	}

	/** A file's name in small letters, without its ending; or what the game calls something, as any system takes it for a file's. */
	inline std::string SmallName(std::string_view File)
	{
		constexpr std::string_view NotInNames = "<>:\"/\\|?*";
		std::string Name(File.substr(0, File.find('.')));
		for (char& Letter : Name)
		{
			Letter = Letter >= 'A' && Letter <= 'Z' ? static_cast<char>(Letter - 'A' + 'a') : NotInNames.find(Letter) != std::string_view::npos ? '-' : Letter;
		}
		Name.erase(Name.find_last_not_of(' ') + 1);
		Name.erase(0, Name.find_first_not_of(' '));
		return Name;
	}
}
