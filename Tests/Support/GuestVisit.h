#pragma once

#include "Guests/OpenGuest.h"
#include "Jazz1/Play/Play.h"
#include "Support/Jazz1Game.h"
#include "Support/Jazz2Game.h"

#include <catch_amalgamated.hpp>

#include <memory>

namespace Carrotus::Tests
{
	inline constexpr Jazz1::EHero SecondHeroes[] = {Jazz1::EHero::Spaz, Jazz1::EHero::Lori, Jazz1::EHero::SecondJazz};
	/** Those and the first game's own Jazz, who is a guest too where he moves or shoots the second's way. */
	inline constexpr Jazz1::EHero All[] = {Jazz1::EHero::Spaz, Jazz1::EHero::Lori, Jazz1::EHero::SecondJazz, Jazz1::EHero::Jazz};

	/** Open ground of the second level. */
	inline constexpr Jazz1::FPoint Flat{138 * 32, 30 * 32};

	inline std::shared_ptr<Jazz1::IGuest> OpenAny(Jazz1::EHero Hero, EPlayStyle Style = EPlayStyle::SecondGame, EPlayStyle Arms = EPlayStyle::FirstGame)
	{
		static Guests::FGuestGames Games(*PlayerGames().Find(EEdition::Jazz2), *PlayerGames().Find(EEdition::Jazz1));
		TResult<std::unique_ptr<Jazz1::IGuest>> Guest = OpenGuest(Games, Hero);
		REQUIRE(Guest);
		Guest.Value()->SetStyle(Style);
		Guest.Value()->SetArms(Arms);
		return std::move(Guest.Value());
	}

	inline std::shared_ptr<Jazz1::IGuest> Invite(Jazz1::EHero Hero)
	{
		return Hero == Jazz1::EHero::Jazz ? nullptr : OpenAny(Hero);
	}

	/** A level of the first game with whoever plays it. */
	struct FGuestLevel
	{
		FGuestLevel(const FJazz1Game& Game, int32 WorldNumber, int32 Number, std::shared_ptr<Jazz1::IGuest> InGuest, Jazz1::EDifficulty Difficulty = Jazz1::EDifficulty::Easy)
			: World(LoadPlayWorld(Game.Folder, Game.Tables, WorldNumber, Number)), Guest(std::move(InGuest))
		{
			REQUIRE(World);
			StartGame(*State, Difficulty, Game.Tables.BlastAnimation);
			StartLevel(World.Value(), *State);
			if (Guest != nullptr)
			{
				Guest->EnterLevel(World.Value());
			}
		}

		void Step(int32 Keys = 0, int32 Count = 1)
		{
			for (int32 Left = Count; Left > 0; --Left)
			{
				StepPlay(World.Value(), *State, {static_cast<uint32>(Keys), false}, *Output, Guest.get());
			}
		}

		/** The same with nobody else in the level. */
		void StepAlone(int32 Keys = 0, int32 Count = 1)
		{
			for (int32 Left = Count; Left > 0; --Left)
			{
				State->ObjectUsed.fill(0);
				Step(Keys);
			}
		}

		void PutAt(Jazz1::FPoint Place)
		{
			State->Player.X = Place.X;
			State->Player.Column = Place.X / Jazz1::PixelsPerColumn;
			State->Player.Y = Place.Y;
		}

		const Jazz1::FPlayer& Player() const { return State->Player; }

		TResult<Jazz1::FPlayWorld> World;
		std::shared_ptr<Jazz1::IGuest> Guest;
		std::unique_ptr<Jazz1::FPlayState> State = std::make_unique<Jazz1::FPlayState>();
		std::unique_ptr<Jazz1::FPlayOutput> Output = std::make_unique<Jazz1::FPlayOutput>();
	};
}
