#pragma once

#include "Guests/OpenFirstJazz.h"
#include "Support/Jazz2Game.h"

#include <catch_amalgamated.hpp>

#include <memory>

namespace Carrotus::Tests
{
	/** The first game's Jazz, and with him its weapons. */
	inline std::shared_ptr<const Jazz2::FFirstJazz> InviteFirstJazz(const FJazz2Game& Game)
	{
		TResult<Jazz2::FFirstJazz> Jazz = OpenFirstJazz(*PlayerGames().Find(EEdition::Jazz1), Game.Animations);
		REQUIRE(Jazz);
		return std::make_shared<const Jazz2::FFirstJazz>(std::move(Jazz.Value()));
	}

	/** A level of the second game that knows him, unless he is nothing. */
	inline Jazz2::FPlayWorld LevelWith(const FJazz2Game& Game, std::string_view Name, std::shared_ptr<const Jazz2::FFirstJazz> Jazz, EPlayStyle Style = EPlayStyle::FirstGame,
		EPlayStyle Arms = EPlayStyle::SecondGame)
	{
		Jazz2::FPlayWorld World = LoadLevel(Game, Name);
		World.Style = Style;
		World.Arms = Arms;
		if (Jazz != nullptr)
		{
			World.Bank.Add(Jazz2::Character::FirstJazz, Jazz2::PicturesOf(Jazz));
			World.Samples = World.Bank.SampleLengths();
			World.FirstJazz = std::move(Jazz);
		}
		return World;
	}

	/** A level of the second game with somebody at the keys. */
	struct FSecondVisit
	{
		FSecondVisit(const Jazz2::FPlayWorld& InWorld, int32 Character) : World(InWorld)
		{
			const Jazz2::FEntrant Entrant{Character};
			BeginLevel(World, *State, std::span(&Entrant, 1));
		}

		void Step(const Jazz2::FPlayerInput& Input = {}, int32 Count = 1)
		{
			for (int32 Left = Count; Left > 0; --Left)
			{
				StepGame(World, *State, Output, std::span(&Input, 1));
			}
		}

		Jazz2::FPlayer& Player() { return State->Players[0]; }

		const Jazz2::FPlayWorld& World;
		std::unique_ptr<Jazz2::FPlayState> State = std::make_unique<Jazz2::FPlayState>();
		Jazz2::FPlayOutput Output;
	};
}
