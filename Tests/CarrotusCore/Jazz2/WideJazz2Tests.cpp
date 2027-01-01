#include "Support/Jazz2Game.h"

#include <algorithm>
#include <catch_amalgamated.hpp>
#include <memory>

using namespace Carrotus;
using namespace Carrotus::Jazz2;

namespace
{
	constexpr int32 WideView = 1708;
	constexpr int32 ViewHeight = 480;
	constexpr int32 Pixel = 0x10000;

	struct FPlayed
	{
		FPlayWorld World;
		std::unique_ptr<FPlayState> State = std::make_unique<FPlayState>();
	};

	/** Plays a level with the same keys in views of any width, and looks at it after every step. */
	template <typename TLook>
	std::unique_ptr<FPlayState> Play(const Tests::FJazz2Game& Game, std::string_view Level, int32 Width, bool bAllAwake, TLook Look)
	{
		FPlayWorld World = Tests::LoadLevel(Game, Level);
		auto State = std::make_unique<FPlayState>();
		FPlayOutput Output;
		const std::array Entrants{FEntrant{}};
		BeginLevel(World, *State, Entrants);
		FitViews(World, *State, Width, ViewHeight, bAllAwake);
		for (const FPlayerInput& Input : Tests::HeldKeys(5, 1200))
		{
			StepGame(World, *State, Output, std::span(&Input, 1));
			Look(World, *State);
		}
		return State;
	}

	/** How many events in the first player's view should be things by now and are not. */
	int32 CountAsleep(const FPlayWorld& World, const FPlayState& State)
	{
		constexpr int32 TileUnits = TileSize * Pixel;
		const FPlayer& Player = State.Players[0];
		int32 Asleep = 0;
		for (int32 TileY = std::max(Player.CameraY / TileUnits, 0); TileY <= std::min((Player.CameraY + World.ViewHeight * Pixel) / TileUnits, World.TileRows() - 2); ++TileY)
		{
			for (int32 TileX = std::max(Player.CameraX / TileUnits, 0); TileX <= std::min((Player.CameraX + World.ViewWidth * Pixel) / TileUnits, World.TileColumns() - 2); ++TileX)
			{
				const uint32 Word = State.Events[static_cast<std::size_t>(TileY * World.TileColumns() + TileX)];
				const uint32 Number = Word & EventWord::NumberMask;
				constexpr uint32 FirstThing = 33;
				Asleep += Number >= FirstThing && World.Templates[Number].Behaviour != EBehaviour::None && (Word & EventWord::Awake) == 0 ? 1 : 0;
			}
		}
		return Asleep;
	}
}

TEST_CASE("Everything a wide view shows is alive", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	for (const std::string_view Level : {"castle1", "carrot1", "labrat1", "tube1", "beach", "jung1"})
	{
		CAPTURE(Level);
		int32 Steps = 0, Asleep = 0, MostObjects = 0;
		Play(Game, Level, WideView, true, [&](const FPlayWorld& World, const FPlayState& State)
		{
			++Steps;
			Asleep = std::max(Asleep, CountAsleep(World, State));
			MostObjects = std::max(MostObjects, static_cast<int32>(std::ranges::count_if(State.Objects, [](const FObject& O) { return O.Behaviour != EBehaviour::None; })));
		});
		CHECK(Steps == 1200);
		CHECK(Asleep == 0);
		CHECK(MostObjects < FPlayState::ObjectsTogether / 2);
	}
}

TEST_CASE("With only the original's part of a wide view awake, a level is played as in the original", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	const auto Nothing = [](const FPlayWorld&, const FPlayState&) {};
	const auto Same = [](const FPlayState& A, const FPlayState& B)
	{
		const auto SamePlace = [](const FObject& First, const FObject& Second)
		{
			return First.Behaviour == Second.Behaviour && First.X == Second.X && First.Y == Second.Y && First.State == Second.State;
		};
		const FPlayer& P = A.Players[0];
		const FPlayer& Q = B.Players[0];
		return P.X == Q.X && P.Y == Q.Y && P.Health == Q.Health && P.Score == Q.Score
			&& std::ranges::equal(std::span(A.Objects).first(FPlayState::ObjectsAlone), std::span(B.Objects).first(FPlayState::ObjectsAlone), SamePlace);
	};
	const std::unique_ptr<FPlayState> Original = Play(Game, "castle1", 640, true, Nothing);
	CHECK(Same(*Play(Game, "castle1", WideView, false, Nothing), *Original));
	CHECK_FALSE(Same(*Play(Game, "castle1", WideView, true, Nothing), *Original));
}
