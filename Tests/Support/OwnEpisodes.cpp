#include "Support/OwnEpisodes.h"

#include "Episodes/LevelBuild.h"
#include "Episodes/OwnLevel.h"
#include "Jazz1/Formats/Blocks.h"
#include "Jazz1/Formats/Sprites.h"
#include "Support/PlayerGames.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <format>

namespace Carrotus::Tests
{
	namespace
	{
		struct FCell
		{
			int32 X = 0;
			int32 Y = 0;
		};

		std::vector<uint8> BytesOf(const Episodes::FGameLevel& Level)
		{
			TResult<std::vector<uint8>> Bytes = PlayerGames().Find(Level.Edition)->Files().Read(Level.File);
			REQUIRE(Bytes);
			return std::move(Bytes.Value());
		}

		Jazz1::FLevel FirstLevelOf(const Episodes::FGameLevel& Level)
		{
			const std::optional<Episodes::FFirstPlace> Place = Episodes::FirstPlaceOf(Level.File);
			REQUIRE(Place);
			TResult<Jazz1::FLevel> Read = Jazz1::ReadLevel(BytesOf(Level), Place->Level, Place->World);
			REQUIRE(Read);
			return std::move(Read.Value());
		}

		FCell StartOf(const Episodes::FGameLevel& Level)
		{
			if (EditionOf(Level.Edition).Game == EGame::Jazz1)
			{
				const Jazz1::FLevel Read = FirstLevelOf(Level);
				return {Read.StartColumn / (Jazz1::FBlocks::Size / Jazz1::PixelsPerColumn), Read.StartY / Jazz1::FBlocks::Size};
			}
			constexpr uint32 JazzStart = 0x1d;
			const TResult<Jazz2::FLevelFile> Read = Jazz2::ReadLevelFile(BytesOf(Level));
			REQUIRE(Read);
			const std::vector<uint32>& Events = Read.Value().Events;
			const auto Found = std::ranges::find(Events, JazzStart, [](uint32 Word) { return Word & Jazz2::EventWord::NumberMask; });
			REQUIRE(Found != Events.end());
			const auto Place = static_cast<int32>(Found - Events.begin());
			const int32 Width = Read.Value().Layers[Jazz2::PlayLayer].Width;
			return {Place % Width, Place / Width};
		}
	}

	std::string LevelAround(std::string_view Level, std::string_view Event, std::string_view Lines)
	{
		const std::optional<Episodes::FGameLevel> Model = Episodes::ReadGameLevel(Level);
		REQUIRE(Model);
		const FCell Start = StartOf(*Model);
		std::string Text = std::format("from = \"{}\"\nbegins = \"as it is\"\n{}\n[events]\n", Level, Lines);
		for (int32 Y = std::max(Start.Y - 1, 0); Y <= Start.Y + 2; ++Y)
		{
			const int32 Before = std::max(Start.X - 1, 0);
			const std::string Kept = Before == 0 ? "" : std::format(".*{} ", Before);
			// The start itself has to stay in the second game, where it is an event too.
			const bool bIsStart = Y == Start.Y && Before != Start.X && EditionOf(Model->Edition).Game == EGame::Jazz2;
			Text += std::format("{}: {}{} {} {}\n", Y, Kept, Event, bIsStart ? std::string(".") : std::string(Event), Event);
		}
		return Text;
	}

	int32 EventOfKind(std::string_view Level, uint8 Kind)
	{
		return EventWhere(Level, [Kind](const Jazz1::FEvent& Event) { return Event.Kind == Kind; });
	}

	Jazz1::FEvent EventOf(std::string_view Level, int32 Number)
	{
		return FirstLevelOf(*Episodes::ReadGameLevel(Level)).Events[static_cast<std::size_t>(Number)];
	}

	int32 EventWhere(std::string_view Level, const std::function<bool(const Jazz1::FEvent&)>& Is)
	{
		const std::optional<Episodes::FGameLevel> Model = Episodes::ReadGameLevel(Level);
		REQUIRE(Model);
		const Jazz1::FLevel Read = FirstLevelOf(*Model);
		const auto Found = std::find_if(Read.Events.begin() + 1, Read.Events.end(), Is);
		return Found != Read.Events.end() ? static_cast<int32>(Found - Read.Events.begin()) : 0;
	}
}
