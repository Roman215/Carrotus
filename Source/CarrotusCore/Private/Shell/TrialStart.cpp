#include "Shell/GameRun.h"

#include "Jazz2/Play/PlayerState.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <iterator>
#include <vector>

namespace Carrotus
{
	namespace
	{
		using FParts = std::vector<std::string_view>;

		FParts PartsOf(std::string_view Written)
		{
			FParts Parts;
			while (!Written.empty())
			{
				const std::size_t End = std::min(Written.find(','), Written.size());
				if (End > 0)
				{
					Parts.push_back(Written.substr(0, End));
				}
				Written.remove_prefix(std::min(End + 1, Written.size()));
			}
			return Parts;
		}

		std::optional<int32> NumberIn(std::string_view Text)
		{
			int32 Number = 0;
			const auto [End, Error] = std::from_chars(Text.data(), Text.data() + Text.size(), Number);
			return Error == std::errc() && End == Text.data() + Text.size() ? std::optional(Number) : std::nullopt;
		}

		/** One of the numbers from 0 to Last, or what is usual where there is none. */
		int32 NumberAt(const FParts& Parts, std::size_t Index, int32 Usual, int32 Last)
		{
			return Index < Parts.size() ? std::clamp(NumberIn(Parts[Index]).value_or(0), 0, Last) : Usual;
		}

		constexpr int32 LastDifficulty = 3;
		constexpr int32 UsualDifficulty = 1;

		FGameStart InOwnEpisode(const FParts& Parts)
		{
			constexpr std::array Visitors{EVisitor::FirstJazz, EVisitor::SecondJazz, EVisitor::Spaz, EVisitor::Lori};
			// Everybody after the first plays with them.
			constexpr std::size_t FirstPlayer = 2;
			std::vector<FVisitor> Who;
			for (std::size_t Player = FirstPlayer; Player == FirstPlayer || Player < Parts.size(); ++Player)
			{
				Who.emplace_back(Visitors[static_cast<std::size_t>(NumberAt(Parts, Player, 0, static_cast<int32>(std::ssize(Visitors)) - 1))]);
			}
			FGameStart Start;
			Start.Edition = EEdition::Jazz1;
			Start.From = FGameEntry{EEdition::Jazz1, false,
				FVisit{EEdition::Jazz1, std::string(Parts[0]), NumberAt(Parts, 1, UsualDifficulty, LastDifficulty), std::move(Who)}};
			return Start;
		}

		FGameStart InFirstGame(const FParts& Parts, int32 World)
		{
			constexpr std::size_t FirstPlayer = 3;
			FGameStart Start;
			Start.Edition = EEdition::Jazz1;
			Start.Jazz1Level = Jazz1::FStartAt{World, NumberIn(Parts[1]).value_or(0), static_cast<Jazz1::EDifficulty>(NumberAt(Parts, 2, UsualDifficulty, LastDifficulty))};
			// Everybody after the first plays with them.
			Jazz1::FParty& Party = Start.Jazz1Level->Party;
			Party.Count = std::clamp(static_cast<int32>(Parts.size()) - static_cast<int32>(FirstPlayer), 1, Jazz1::FParty::Most);
			for (int32 Player = 0; Player < Party.Count; ++Player)
			{
				Party.Of(Player) = static_cast<Jazz1::EHero>(NumberAt(Parts, FirstPlayer + static_cast<std::size_t>(Player), 0, static_cast<int32>(Jazz1::EHero::SecondJazz)));
			}
			return Start;
		}

		FGameStart InSecondGame(const FParts& Parts)
		{
			constexpr std::array Characters{Jazz2::Character::Jazz, Jazz2::Character::Spaz, Jazz2::Character::Lori, Jazz2::Character::FirstJazz};
			FGameStart Start;
			Start.Edition = EEdition::Jazz2;
			Start.Jazz2Level.emplace();
			Start.Jazz2Level->Level = std::string(Parts[0].substr(0, Parts[0].find('.'))) + ".j2l";
			Start.Jazz2Level->Difficulty = NumberAt(Parts, 1, UsualDifficulty, LastDifficulty);
			Start.Jazz2Level->Character = Characters[static_cast<std::size_t>(NumberAt(Parts, 2, 0, static_cast<int32>(std::ssize(Characters)) - 1))];
			return Start;
		}
	}

	void FGameStart::PlayIn(EEdition Other)
	{
		if (!From && Edition && EditionOf(*Edition).Game != EditionOf(Other).Game)
		{
			return;
		}
		Edition = Other;
		if (From)
		{
			From->Game = Other;
			if (From->Visit)
			{
				From->Visit->Home = Other;
			}
			if (From->Editor)
			{
				From->Editor->Home = Other;
			}
		}
	}

	std::optional<FGameStart> StartInLevel(std::string_view Written)
	{
		const FParts Parts = PartsOf(Written);
		if (Parts.empty())
		{
			return std::nullopt;
		}
		if (Parts[0] == "editor")
		{
			FGameStart Start;
			Start.Edition = EEdition::Jazz1;
			Start.From = FGameEntry{EEdition::Jazz1, true, {}, FEditorEntry{EEdition::Jazz1, nullptr}};
			return Start;
		}
		if (Parts[0].starts_with('*'))
		{
			return InOwnEpisode(Parts);
		}
		if (const std::optional<int32> World = NumberIn(Parts[0]))
		{
			return Parts.size() < 2 ? std::nullopt : std::optional(InFirstGame(Parts, *World));
		}
		return InSecondGame(Parts);
	}
}
