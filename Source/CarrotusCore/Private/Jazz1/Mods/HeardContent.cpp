#include "HeardContent.h"

#include "Jazz1/Mods/GameArt.h"
#include "Jazz1/Mods/GameContent.h"
#include "Jazz1/Sound/SoundFiles.h"
#include "Library/GameFolder.h"
#include "Mods/ModFiles.h"
#include "Mods/OtherSounds.h"

#include <algorithm>
#include <iterator>
#include <optional>

namespace Carrotus::Jazz1
{
	std::vector<std::string> EndingsOf(const FGameFolder& Folder, std::string_view Name)
	{
		std::vector<std::string> Endings;
		for (const std::string& File : Folder.Names())
		{
			if (File.starts_with(Name))
			{
				Endings.push_back(File.substr(Name.size()));
			}
		}
		return Endings;
	}

	bool IsWorld(std::string_view Ending) { return Ending.size() == 3 && std::ranges::all_of(Ending, [](char Letter) { return Letter >= '0' && Letter <= '9'; }); }

	Mods::FContentFile WordsFile(std::string_view Name, std::span<const Mods::FNamedWord> Words)
	{
		constexpr std::string_view Heading = "# What the game says, a line for each text. Lines that are left out stay as they are.\n";
		return {std::string(Mods::Folder::Words) + "/" + std::string(Name) + ".txt", Mods::WriteWords(Heading, Words)};
	}

	Mods::FContent SoundContent(const FGameFolder& Folder)
	{
		Mods::FContent Content;
		for (const auto& [Name, Own] : LoadAllSounds(Folder))
		{
			if (Own.Samples.empty())
			{
				continue;
			}
			Sound::FWave Wave;
			Wave.Rate = Own.Rate;
			std::ranges::transform(Own.Samples, std::back_inserter(Wave.Values), [](int8 Value) { return static_cast<int16>(Value * 0x100); });
			Content.Others.push_back({Mods::SoundPath(Mods::SoundFileName(Name)), Sound::WriteWave(Wave)});
		}
		return Content;
	}

	Mods::FContent SongContent(const FGameFolder& Folder)
	{
		Mods::FContent Content;
		for (const std::string& File : Folder.Names(".psm"))
		{
			if (TResult<std::vector<uint8>> Bytes = Folder.Read(File))
			{
				Content.Others.push_back({std::string(Mods::Folder::Music) + "/" + File, std::move(Bytes.Value())});
			}
		}
		return Content;
	}

	Mods::FContent ProgramWords(const FGameFolder& Folder, const std::string& Program)
	{
		Mods::FContent Content;
		const TResult<std::vector<uint8>> Bytes = Folder.Read(Program);
		if (!Bytes)
		{
			return Content;
		}
		if (TResult<FMenuWords> Menus = ReadMenuWords(Bytes.Value()))
		{
			Content.Others.push_back(WordsFile("menus", WordsOf(Menus.Value())));
		}
		if (TResult<FProgramTables> Tables = ReadProgramTables(Bytes.Value()))
		{
			Content.Others.push_back(WordsFile("play", WordsOf(Tables.Value())));
		}
		return Content;
	}

	Mods::FContent PlanetWords(const FGameFolder& Folder)
	{
		std::vector<FPlanet> Planets;
		std::vector<std::string> Numbers;
		for (const std::string& Ending : EndingsOf(Folder, "planet."))
		{
			std::optional<FPlanet> Planet = IsWorld(Ending) ? LoadPlanet(Folder, std::stoi(Ending)) : std::nullopt;
			if (Planet && !Planet->Name.empty())
			{
				Planets.push_back(std::move(*Planet));
				Numbers.push_back(Ending);
			}
		}
		std::vector<Mods::FNamedWord> Words;
		for (std::size_t Index = 0; Index < Planets.size(); ++Index)
		{
			Words.push_back({Numbers[Index], &Planets[Index].Name});
		}
		Mods::FContent Content;
		Content.Others.push_back(WordsFile("planets", Words));
		return Content;
	}
}
