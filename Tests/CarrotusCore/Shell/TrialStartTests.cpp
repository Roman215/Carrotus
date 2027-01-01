#include "Jazz2/Play/PlayerState.h"
#include "Shell/GameRun.h"

#include <catch_amalgamated.hpp>

using namespace Carrotus;

TEST_CASE("A level to try out is written shortly", "[Shell]")
{
	const std::optional<FGameStart> First = StartInLevel("3,1,2,1,2");
	REQUIRE(First);
	CHECK(First->Edition == EEdition::Jazz1);
	REQUIRE(First->Jazz1Level);
	CHECK(First->Jazz1Level->World == 3);
	CHECK(First->Jazz1Level->Level == 1);
	CHECK(First->Jazz1Level->Difficulty == Jazz1::EDifficulty::Hard);
	CHECK(First->Jazz1Level->Party.Count == 2);
	CHECK(First->Jazz1Level->Party.Of(1) == Jazz1::EHero::Lori);

	const std::optional<FGameStart> Second = StartInLevel("Castle1.j2l,0,2");
	REQUIRE(Second);
	CHECK(Second->Edition == EEdition::Jazz2);
	REQUIRE(Second->Jazz2Level);
	CHECK(Second->Jazz2Level->Level == "Castle1.j2l");
	CHECK(Second->Jazz2Level->Difficulty == 0);
	CHECK(Second->Jazz2Level->Character == Jazz2::Character::Lori);
	CHECK(StartInLevel("castle1")->Jazz2Level->Level == "castle1.j2l");

	const std::optional<FGameStart> Own = StartInLevel("*Mine/Meadow,3,2,3");
	REQUIRE(Own);
	REQUIRE(Own->From);
	REQUIRE(Own->From->Visit);
	CHECK(Own->From->Visit->Episode == "*Mine/Meadow");
	CHECK(Own->From->Visit->Difficulty == 3);
	CHECK(Own->From->Visit->Who == std::vector<FVisitor>{EVisitor::Spaz, EVisitor::Lori});

	REQUIRE(StartInLevel("editor"));
	CHECK(StartInLevel("editor")->From->Editor);
	CHECK_FALSE(StartInLevel(""));
	CHECK_FALSE(StartInLevel("3"));
	// What is out of its bounds is within them.
	CHECK(StartInLevel("0,0,9,9")->Jazz1Level->Party.Of(0) == Jazz1::EHero::SecondJazz);
}

TEST_CASE("A level of one game does not begin in the other", "[Shell]")
{
	FGameStart Level = *StartInLevel("castle1");
	Level.PlayIn(EEdition::ChristmasChronicles);
	CHECK(Level.Edition == EEdition::ChristmasChronicles);
	Level.PlayIn(EEdition::Jazz1);
	CHECK(Level.Edition == EEdition::ChristmasChronicles);

	FGameStart Own = *StartInLevel("*Mine");
	Own.PlayIn(EEdition::Jazz2);
	CHECK(Own.Edition == EEdition::Jazz2);
	CHECK(Own.From->Game == EEdition::Jazz2);
	CHECK(Own.From->Visit->Home == EEdition::Jazz2);
	FGameStart Editor = *StartInLevel("editor");
	Editor.PlayIn(EEdition::Jazz2);
	CHECK(Editor.From->Editor->Home == EEdition::Jazz2);

	FGameStart Any;
	Any.PlayIn(EEdition::Jazz2);
	CHECK(Any.Edition == EEdition::Jazz2);
}
