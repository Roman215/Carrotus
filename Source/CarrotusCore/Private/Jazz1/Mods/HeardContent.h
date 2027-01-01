#pragma once

#include "Mods/Content.h"
#include "Mods/WordFile.h"

#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Carrotus
{
	class FGameFolder;
}

namespace Carrotus::Jazz1
{
	/** The endings of the files that begin with Name, "blocks." for one. */
	std::vector<std::string> EndingsOf(const FGameFolder& Folder, std::string_view Name);
	/** Whether one is a world's number. */
	bool IsWorld(std::string_view Ending);

	Mods::FContentFile WordsFile(std::string_view Name, std::span<const Mods::FNamedWord> Words);

	/** The game's content that is no picture. */
	Mods::FContent SoundContent(const FGameFolder& Folder);
	Mods::FContent SongContent(const FGameFolder& Folder);
	Mods::FContent ProgramWords(const FGameFolder& Folder, const std::string& Program);
	Mods::FContent PlanetWords(const FGameFolder& Folder);
}
