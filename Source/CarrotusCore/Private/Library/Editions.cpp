#include "Library/Editions.h"

#include <algorithm>
#include <array>

namespace Carrotus
{
	namespace
	{
		constexpr std::array<std::string_view, 7> Jazz1Files{
			"mainchar.000", "menu.000", "panel.000", "sounds.000", "level0.000", "blocks.000", "sprites.000"};
		constexpr std::array<std::string_view, 7> HolidayHareFiles{
			"mainchar.000", "menu.000", "panel.000", "sounds.000", "level0.050", "blocks.050", "sprites.000"};
		constexpr std::array<std::string_view, 5> SecretFilesFiles{"anims.j2a", "data.j2d", "english.j2s", "castle1.j2l", "easter1.j2l"};
		constexpr std::array<std::string_view, 5> ChristmasFiles{"anims.j2a", "data.j2d", "english.j2s", "xmas1.j2l", "xmas99.j2e"};

		constexpr std::array Editions{
			FEdition{EEdition::Jazz1, EGame::Jazz1, "jazz1", "Jazz Jackrabbit", "1.3", "1808582759", 239872,
				"f6635dad9a6c713cb5f7ba5a5b2242bd89e79f0d", Jazz1Files},
			FEdition{EEdition::HolidayHare95, EGame::Jazz1, "holidayhare95", "Holiday Hare 1995", "1.3", "1808582759", 239616,
				"7e49387a17429fba459aa1c390872935ac34ee24", HolidayHareFiles},
			FEdition{EEdition::Jazz2, EGame::Jazz2, "jazz2", "Jazz Jackrabbit 2", "The Secret Files, 1.24", "1351891846", 1019904,
				"a68bbb2c9616bbb76c108fc3507ef73720ad2e34", SecretFilesFiles},
			FEdition{EEdition::ChristmasChronicles, EGame::Jazz2, "christmaschronicles", "The Christmas Chronicles", "1.24x", "1597842603",
				1019904, "66590df8f40d7e8518191941ce177b70865e219d", ChristmasFiles},
		};
		static_assert(Editions.size() == EditionCount);
	}

	std::span<const FEdition> KnownEditions() { return Editions; }

	const FEdition& EditionOf(EEdition Id) { return Editions[static_cast<std::size_t>(Id)]; }

	const FEdition* FindEdition(std::string_view Key)
	{
		const auto Found = std::find_if(Editions.begin(), Editions.end(), [Key](const FEdition& Edition) { return Edition.Key == Key; });
		return Found == Editions.end() ? nullptr : &*Found;
	}
}
