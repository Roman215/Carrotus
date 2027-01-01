#pragma once

#include "Guests/OpenAnnex.h"
#include "Guests/OpenGuest.h"
#include "Jazz1/Play/Annex.h"
#include "Jazz1/Play/Play.h"
#include "Jazz2/Play/ObjectState.h"
#include "Jazz2/Play/PlayState.h"
#include "Jazz2/Shell/SavedLevel.h"
#include "Support/Jazz1Game.h"
#include "Support/PlayerGames.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <array>
#include <memory>
#include <span>
#include <vector>

namespace Carrotus::Tests
{
	/** Who meets the second game's things, and by whose rules they move and shoot. */
	struct FVisitorKind
	{
		Jazz1::EHero Hero = Jazz1::EHero::Jazz;
		EPlayStyle Style = EPlayStyle::FirstGame;
		EPlayStyle Arms = EPlayStyle::FirstGame;
	};
	/** Jazz as he always was, a guest who is led, and one who moves and shoots as at home. */
	inline constexpr std::array VisitorKinds{FVisitorKind{}, FVisitorKind{Jazz1::EHero::Lori, EPlayStyle::FirstGame, EPlayStyle::FirstGame},
		FVisitorKind{Jazz1::EHero::Lori, EPlayStyle::SecondGame, EPlayStyle::SecondGame}};

	/** A long floor in a level of the first game with nothing on it but what it is lent from the second. */
	class FAnnexLevel
	{
	public:
		/** The players stand on this row from Column on, and the floor is the one below. */
		static constexpr int32 Row = 30;
		static constexpr int32 Column = 100;
		static constexpr int32 TileSize = 32;
		static constexpr uint8 Ground = 1;

		explicit FAnnexLevel(const FJazz1Game& Game, std::vector<FVisitorKind> InKinds = {{}})
			: Kinds(std::move(InKinds)), Tables(Game.Tables), World(LoadPlayWorld(Game.Folder, Game.Tables, 0, 0)), Words(std::size_t{Jazz1::LevelColumns} * Jazz1::LevelRows)
		{
			REQUIRE(World);
			Jazz1::FLevel& Level = World.Value().Level;
			Level.Grid.fill(0);
			Level.Masks[0].fill(0);
			Level.Masks[Ground].fill(0xff);
			for (int32 X = 0; X < Jazz1::LevelColumns; ++X)
			{
				Block(X, Row + 1);
			}
			Level.StartColumn = static_cast<int16>(Column * TileSize / Jazz1::PixelsPerColumn);
			Level.StartY = Row * TileSize;
			Level.View = 0;
			Level.WaterY = 9999;
			World.Value().SetView(640, 400, true);
		}

		void Block(int32 X, int32 Y) { World.Value().Level.Grid[static_cast<std::size_t>(X * Jazz1::LevelRows + Y)] = Ground; }
		void Open(int32 X, int32 Y) { World.Value().Level.Grid[static_cast<std::size_t>(X * Jazz1::LevelRows + Y)] = 0; }
		void Put(int32 X, int32 Y, uint32 Word) { Words[static_cast<std::size_t>(Y * Jazz1::LevelColumns + X)] = Word; }

		void Begin(Jazz1::EDifficulty Difficulty = Jazz1::EDifficulty::Medium)
		{
			World.Value().Level.Lent = std::make_shared<const std::vector<uint32>>(Words);
			static Guests::FGuestGames Games(*PlayerGames().Find(EEdition::Jazz2), *PlayerGames().Find(EEdition::Jazz1));
			for (std::size_t Player = 0; Player < Kinds.size(); ++Player)
			{
				TResult<std::unique_ptr<Jazz1::IGuest>> Guest = OpenGuest(Games, Kinds[Player].Hero);
				REQUIRE(Guest);
				Guest.Value()->SetStyle(Kinds[Player].Style);
				Guest.Value()->SetArms(Kinds[Player].Arms);
				Guests[Player] = std::move(Guest.Value());
			}
			TResult<std::unique_ptr<Jazz1::IAnnex>> Opened = OpenAnnex(Games, World.Value().Level);
			REQUIRE(Opened);
			Annex = std::move(Opened.Value());
			Jazz1::StartGame(*State, Difficulty, Tables.BlastAnimation, static_cast<int32>(Kinds.size()));
			Jazz1::StartLevel(World.Value(), *State);
			for (std::size_t Player = 0; Player < Kinds.size(); ++Player)
			{
				Guests[Player]->EnterLevel(World.Value());
			}
			Annex->EnterLevel(World.Value(), *State, InPlay());
		}

		void Step(int32 Keys = 0, int32 Count = 1) { StepAll({static_cast<uint32>(Keys), false}, Count); }
		void StepAll(const Jazz1::FPlayInput& Input, int32 Count = 1)
		{
			for (int32 Left = Count; Left > 0; --Left)
			{
				Jazz1::StepPlay(World.Value(), *State, Input, *Output, InPlay(), Annex.get());
			}
		}
		/** Steps until something holds; whether it came to that. */
		template <typename THolds>
		bool StepUntil(THolds Holds, int32 Keys = 0, int32 Most = 700)
		{
			for (int32 Left = Most; Left > 0; --Left)
			{
				if (Holds())
				{
					return true;
				}
				Step(Keys);
			}
			return Holds();
		}

		/** All that lives in the annex now. */
		std::shared_ptr<const Jazz2::FPlayState> Things() const { return Jazz2::ReadKeptPlay(Annex->Keep()); }
		int32 CountOf(int32 Number) const
		{
			const std::shared_ptr<const Jazz2::FPlayState> Now = Things();
			return static_cast<int32>(std::ranges::count_if(std::span(Now->Objects).subspan(1), [Number](const Jazz2::FObject& O) { return O.Behaviour != Jazz2::EBehaviour::None && O.Number == Number; }));
		}

		Jazz1::FPlayer& Player(int32 Index = 0) { return State->Of(Index).Player; }
		std::array<Jazz1::IGuest*, 4> InPlay() const
		{
			std::array<Jazz1::IGuest*, 4> All{};
			std::ranges::transform(Guests, All.begin(), [](const std::shared_ptr<Jazz1::IGuest>& Guest) { return Guest.get(); });
			return All;
		}

		std::vector<FVisitorKind> Kinds;
		Jazz1::FProgramTables Tables;
		TResult<Jazz1::FPlayWorld> World;
		std::vector<uint32> Words;
		std::array<std::shared_ptr<Jazz1::IGuest>, 4> Guests;
		std::unique_ptr<Jazz1::IAnnex> Annex;
		std::unique_ptr<Jazz1::FPlayState> State = std::make_unique<Jazz1::FPlayState>();
		std::unique_ptr<Jazz1::FPlayOutput> Output = std::make_unique<Jazz1::FPlayOutput>();
	};
}
