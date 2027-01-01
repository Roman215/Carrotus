#include "Support/StrewnEpisodes.h"

#include "Episodes/ThingSource.h"
#include "Support/OwnEpisodes.h"

#include <format>

namespace Carrotus::Tests
{
	void WriteStrewn(const FScratchFolder& Files, const std::string& Key, std::string_view Model, FXorShift32& Dice)
	{
		constexpr uint32 SourceCount = 24;
		const auto Any = [&Dice](uint32 Count) { return Dice.Below(Count); };
		std::string Lines = std::format("from = \"{}\"\nbegins = \"as it is\"\n", Model);
		for (uint32 Source = 0; Source < SourceCount; ++Source)
		{
			const uint32 Level = Any(3);
			const uint32 World = Any(18);
			Lines += std::format("thing.{} = \"jazz1/level{}.{:03}/{}\"\n", Episodes::FirstBroughtThing + Source, Level, World, 1 + Any(60));
		}
		Lines += "[events]\n";
		for (uint32 Row = 4 + Any(4); Row < 60; Row += 1 + Any(5))
		{
			Lines += std::format("{}:", Row);
			for (uint32 Thing = 0; Thing < 30; ++Thing)
			{
				const uint32 Away = 1 + Any(8);
				const bool bOfOther = Any(3) != 0;
				const uint32 Number = Any(3) == 0 ? Episodes::FirstBroughtThing + Any(SourceCount) : 1 + Any(255);
				const std::string Said = Any(4) == 0 ? std::format(":{:x}", Dice.Next() & 0xfffff) : std::string();
				Lines += std::format(" .*{} {}{}{}", Away, bOfOther ? "@" : "", Number, Said);
			}
			Lines += "\n";
		}
		const std::string_view Game = Model.starts_with("jazz1") ? "jazz 1" : "jazz 2";
		WriteEpisode(Files, Key, std::format("name = \"{}\"\ngame = \"{}\"\nworld 1 = \"Here\"\nworld 1 levels = \"one, two\"\n", Key, Game));
		WriteLevel(Files, Key, "one", Lines);
		WriteLevel(Files, Key, "two", std::format("from = \"{}\"\n", Model));
	}
}
