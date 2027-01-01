#pragma once

#include <filesystem>
#include <string>

namespace Carrotus
{
	/**
	 * A path as the player reads it: UTF-8, with the separators of their system. Path's own text would end the program where a
	 * name has letters the system's code page lacks.
	 */
	inline std::string PathText(const std::filesystem::path& Path)
	{
		const std::u8string Name = std::filesystem::path(Path).make_preferred().u8string();
		return std::string(Name.begin(), Name.end());
	}
}
