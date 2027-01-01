#include "Jazz1/Formats/SavedGame.h"
#include "Jazz1/Play/ThingsLeft.h"
#include "Support/GuestVisit.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <vector>

using namespace Carrotus;
using namespace Carrotus::Jazz1;

namespace
{
	/** A level somebody goes all over, shielded, with a finger on the trigger. */
	struct FClearedLevel : Tests::FGuestLevel
	{
		FClearedLevel(const Tests::FJazz1Game& Game, int32 WorldNumber, int32 Number, bool bKeeps = false)
			: FGuestLevel(Game, WorldNumber, Number, nullptr, EDifficulty::Turbo)
		{
			World.Value().bKeepsProgress = bKeeps;
			World.Value().bEndlessTime = true;
			for (std::size_t Tile = 0; Tile < State->Grid.size(); ++Tile)
			{
				if (IsCounted(World.Value().Level.Events[EventAt(Tile)]))
				{
					Counted.push_back(Tile);
				}
			}
		}

		std::size_t EventAt(std::size_t Tile) const { return static_cast<std::size_t>((State->Grid[Tile] & Tile::EventMask) >> 8); }

		/** So many of what counts are gone. */
		int32 Gone() const
		{
			return static_cast<int32>(std::ranges::count_if(Counted, [&](std::size_t Tile) { return EventAt(Tile) == 0; }));
		}

		/** Visits every one of those places, or the first few. Whether anything came back meanwhile. */
		bool GoAllOver(std::size_t Most = LevelColumns * LevelRows)
		{
			bool bCameBack = false;
			for (std::size_t Place = 0; Place < std::min(Counted.size(), Most); ++Place)
			{
				for (int32 Count = 0; Count < 24; ++Count)
				{
					if (Count < 4)
					{
						PutAt({static_cast<int16>(Counted[Place] / LevelRows * 32), static_cast<int16>(Counted[Place] % LevelRows * 32)});
					}
					FPlayer& Who = State->Player;
					Who.ShieldHits = 4;
					Who.SafeTime = 0;
					Who.Health = Who.FullHealth;
					const int32 Before = Gone();
					Step(Count % 4 < 2 ? PlayKey::Fire : 0);
					bCameBack = bCameBack || Gone() < Before;
					REQUIRE(Who.Dying == 0);
				}
			}
			return bCameBack;
		}

		void LoseLife()
		{
			const int32 Lives = Player().Lives;
			State->Player.Dying = 1;
			Step(0, 200);
			REQUIRE(Player().Lives == Lives - 1);
			REQUIRE(Player().RespawnWait == 0);
		}

		std::vector<std::size_t> Counted;
	};
}

TEST_CASE("What is beaten or taken stays gone for as long as a life lasts, also in a game that is saved and loaded", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	for (const auto& [World, Number] : {std::pair{0, 1}, std::pair{12, 1}, std::pair{15, 1}})
	{
		CAPTURE(World, Number);
		FClearedLevel Level(Game, World, Number);
		CHECK_FALSE(Level.GoAllOver());
		const int32 Gone = Level.Gone();
		CHECK(Gone > static_cast<int32>(Level.Counted.size()) / 2);

		FSavedGame Saved{.Name = "A GAME", .World = static_cast<int16>(World), .Level = static_cast<int16>(Number), .Difficulty = EDifficulty::Turbo};
		const FPlayWorld& Was = Level.World.Value();
		Saved.Moment = std::make_shared<FSavedMoment>(FSavedMoment{nullptr, {FBelongings::Of(Level.Player())}, Was.AwakeWidth, Was.AwakeHeight, std::make_shared<FPlayState>(*Level.State)});
		const TResult<FSavedGame> Read = ReadSavedGame(WriteSavedGame(Saved, 5));
		REQUIRE(Read);
		REQUIRE(Read->Moment->Play != nullptr);
		FClearedLevel Later(Game, World, Number);
		GoOnFrom(Later.World.Value(), *Later.State, *Read->Moment->Play, Read->Moment->AwakeWidth, Read->Moment->AwakeRows);
		CHECK(Later.Gone() == Gone);
		CHECK(Later.Player().Items == Level.Player().Items);
		CHECK(Later.Player().Kills == Level.Player().Kills);
		CHECK_FALSE(Later.GoAllOver(40));
	}
}

TEST_CASE("After a death everything is back and counted anew, or what counts stays gone for who wants it", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	constexpr std::size_t Some = 60;
	for (const bool bKeeps : {false, true})
	{
		CAPTURE(bKeeps);
		FClearedLevel Level(Game, 0, 1, bKeeps);
		Level.GoAllOver(Some);
		const int32 Gone = Level.Gone();
		const int32 Items = Level.Player().Items;
		const int32 Kills = Level.Player().Kills;
		REQUIRE(Gone > 20);
		REQUIRE(Items > 0);
		REQUIRE(Kills > 0);
		const std::array<uint16, LevelColumns * LevelRows> First = Level.World.Value().Level.Grid;
		Level.LoseLife();
		CHECK(Level.Gone() == (bKeeps ? Gone : 0));
		CHECK(Level.Player().Items == (bKeeps ? Items : 0));
		CHECK(Level.Player().Kills == (bKeeps ? Kills : 0));
		// All that counts for nothing is back either way: ammunition, springs, what breaks.
		int32 Missing = 0;
		for (std::size_t Tile = 0; Tile < First.size(); ++Tile)
		{
			const bool bCounts = IsCounted(Level.World.Value().Level.Events[static_cast<std::size_t>((First[Tile] & Tile::EventMask) >> 8)]);
			const bool bAwake = Level.State->Awake[Tile] != 0;
			Missing += !bCounts && !bAwake && Level.State->Grid[Tile] != First[Tile] ? 1 : 0;
		}
		CHECK(Missing == 0);

		// The rest can still be had, and the sums come out as in one life.
		Level.GoAllOver();
		if (bKeeps)
		{
			CHECK(Level.Player().Items <= Level.World.Value().Level.Items);
			CHECK(Level.Player().Items > Items);
		}
	}
}
