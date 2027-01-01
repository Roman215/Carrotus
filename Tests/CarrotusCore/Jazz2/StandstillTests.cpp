#include "Support/Jazz2Game.h"

#include <catch_amalgamated.hpp>
#include <memory>

using namespace Carrotus;
using namespace Carrotus::Jazz2;

TEST_CASE("What players are told goes on while a level stands still, but for the comfort after a death", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	const FPlayWorld World = Tests::LoadLevel(Game, "castle1");
	auto State = std::make_unique<FPlayState>();
	FPlayOutput Output;
	const std::array Entrants{FEntrant{}};
	BeginLevel(World, *State, Entrants);
	const FPlayerInput None;
	for (int32 Step = 0; Step < 10; ++Step)
	{
		StepGame(World, *State, Output, std::span(&None, 1));
	}
	FPlayer& Player = State->Players[0];
	FMessage& Words = Player.Messages[0];
	FMessage& Hint = Player.Messages[1];
	Words = {.Kind = FMessage::Words, .Time = 0, .Number = 1};
	Hint = {.Kind = FMessage::Hint, .Time = FMessage::HintLasts};
	const int32 Steps = State->Steps;
	const auto At = std::pair(Player.X, Player.Y);

	for (int32 Step = 0; Step < 30; ++Step)
	{
		WaitBehind(World, *State);
	}
	CHECK(Words.Time == 30);
	CHECK(Hint.Time == FMessage::HintLasts);
	CHECK(State->Steps == Steps);
	CHECK(std::pair(Player.X, Player.Y) == At);

	// Behind a menu that hides the level nothing goes by, and then all of it at once.
	ComeBack(*State, 100);
	CHECK(Words.Time == 30);
	WaitBehind(World, *State);
	CHECK(Words.Time == 131);
	WaitBehind(World, *State);
	CHECK(Words.Time == 132);

	StepGame(World, *State, Output, std::span(&None, 1));
	CHECK(Words.Time == 133);
	CHECK(Hint.Time == FMessage::HintLasts - 1);
	ComeBack(*State, 1000);
	StepGame(World, *State, Output, std::span(&None, 1));
	CHECK(Words.Kind == 0);
	CHECK(Hint.Kind == 0);
}
