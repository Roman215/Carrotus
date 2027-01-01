#include "Episodes/ThingSource.h"

#include "CellWords.h"
#include "Jazz1/Formats/Level.h"

namespace Carrotus::Episodes
{
	namespace
	{
		std::string LineOf(uint32 Thing) { return "thing." + std::to_string(Thing); }
	}

	std::optional<FThingSource> ReadSource(std::string_view Text)
	{
		const std::size_t Slash = Text.rfind('/');
		const std::optional<FGameLevel> Level = Slash != std::string_view::npos ? ReadGameLevel(Text.substr(0, Slash)) : std::nullopt;
		const std::optional<uint32> Number = Level ? NumberUpTo(Text.substr(Slash + 1), Jazz1::EventCount - 1) : std::nullopt;
		return Number && EditionOf(Level->Edition).Game == EGame::Jazz1 ? std::optional(FThingSource{*Level, static_cast<int32>(*Number)}) : std::nullopt;
	}

	std::string WriteSource(const FThingSource& Source) { return WriteGameLevel(Source.Level) + '/' + std::to_string(Source.Number); }

	FThingSources ReadSources(const FLevelText& Text)
	{
		FThingSources Sources;
		for (uint32 Thing = FirstBroughtThing; Thing <= LastBroughtThing; ++Thing)
		{
			if (const std::optional<FThingSource> Source = ReadSource(Text.Word(LineOf(Thing)).value_or(std::string())))
			{
				Sources.emplace(Thing, *Source);
			}
		}
		return Sources;
	}

	void WriteSources(const FThingSources& Sources, FLevelText& Text)
	{
		for (uint32 Thing = FirstBroughtThing; Thing <= LastBroughtThing; ++Thing)
		{
			const auto Source = Sources.find(Thing);
			Source != Sources.end() ? Text.SetWord(LineOf(Thing), WriteSource(Source->second)) : Text.DropWord(LineOf(Thing));
		}
	}
}
