#include "Shell/PartyControls.h"
#include "Support/ShellRun.h"

#include <catch_amalgamated.hpp>

using namespace Carrotus;

namespace
{
	constexpr EControlSet Keyboard = EControlSet::Keyboard;
	constexpr EControlSet Second = EControlSet::SecondKeyboard;
	constexpr EControlSet One = ControllerSet(0);
	constexpr EControlSet Two = ControllerSet(1);
	constexpr EControlSet Three = ControllerSet(2);
	constexpr EControlSet Four = ControllerSet(3);
	using FSets = std::vector<EControlSet>;
}

TEST_CASE("Everybody gets something to play with by what there is", "[Shell][Party]")
{
	struct FCase
	{
		int32 Controllers;
		FSets Sets;
	};
	// Whoever is first has the keyboard only where there is no controller for each.
	for (const FCase& Case : {FCase{0, {Keyboard, Second}}, FCase{1, {Keyboard, One}}, FCase{2, {One, Two}}, FCase{4, {One, Two}}, FCase{1, {Keyboard, One, Second}},
			 FCase{2, {Keyboard, One, Two}}, FCase{3, {One, Two, Three}}, FCase{2, {Keyboard, One, Two, Second}}, FCase{3, {Keyboard, One, Two, Three}},
			 FCase{4, {One, Two, Three, Four}}, FCase{0, {Keyboard, Second, One, Two}}, FCase{1, {Keyboard, One, Second, Two}}})
	{
		CAPTURE(Case.Controllers, Case.Sets.size());
		Tests::FMadeUpHost Host;
		Host.Controllers = Case.Controllers;
		CHECK(ControlsOf(FSecondGameOptions{}, Host, static_cast<int32>(Case.Sets.size())) == Case.Sets);
		CHECK(ControlsThere(Host).size() == static_cast<std::size_t>(2 + Case.Controllers));
	}
}

TEST_CASE("What the players have chosen to play with counts as long as it is there", "[Shell][Party]")
{
	Tests::FMadeUpHost Host;
	const auto SetsFor = [&Host](const FSets& Chosen, int32 Controllers, int32 Count)
	{
		FSecondGameOptions Options;
		Options.bControlsChosen = true;
		for (std::size_t Player = 0; Player < Chosen.size(); ++Player)
		{
			Options.Players[Player].Controls = Chosen[Player];
		}
		Host.Controllers = Controllers;
		return ControlsOf(Options, Host, Count);
	};
	CHECK(SetsFor({Two, Keyboard}, 2, 2) == FSets{Two, Keyboard});
	CHECK(SetsFor({Two, Keyboard}, 1, 2) == FSets{One, Keyboard});
	CHECK(SetsFor({Two, Keyboard}, 0, 2) == FSets{Second, Keyboard});
	CHECK(SetsFor({Second, One}, 0, 2) == FSets{Second, Keyboard});
	// Two who have the same: the first keeps it.
	CHECK(SetsFor({One, One}, 1, 2) == FSets{One, Keyboard});
	CHECK(SetsFor({One, One}, 2, 2) == FSets{One, Two});
	// Somebody more takes what is left.
	CHECK(SetsFor({Keyboard, One, One}, 2, 3) == FSets{Keyboard, One, Two});
	CHECK(SetsFor({Keyboard, Second, Keyboard}, 0, 3) == FSets{Keyboard, Second, One});
}
