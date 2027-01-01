#include "Episodes/FirstLevel.h"
#include "Episodes/SecondLevel.h"
#include "Support/Jazz1Game.h"
#include "Support/Jazz2Game.h"
#include "Support/Jazz2Shell.h"
#include "Support/OwnEpisodes.h"
#include "Support/PlayedKeys.h"
#include "Support/VisitRun.h"

#include <catch_amalgamated.hpp>

#include <algorithm>

using namespace Carrotus;

namespace
{
	/** Out of an empty level, through a file. */
	template <typename TLevel>
	TLevel BuiltAnew(const TLevel& Level)
	{
		const TLevel Empty = Episodes::WithoutCells(Level);
		Episodes::FLevelText Text;
		Episodes::PutInto(Text, Level, Empty);
		int32 Unread = 0;
		TLevel Built = Episodes::LayOver(Episodes::FLevelText(Text.Write("")), Empty, Unread);
		REQUIRE(Unread == 0);
		return Built;
	}

	/** An episode of one level that has nothing in it but what Lines say, and somebody in it who runs there and back. */
	Tests::FShellRun RunInEmpty(Tests::FMadeUpHost& Host, const Tests::FScratchFolder& Files, EEdition Edition, const std::string& Model, const std::string& Lines)
	{
		Tests::WriteEpisode(Files, "Empty", "world 1 levels = \"one\"\n");
		Tests::WriteLevel(Files, "Empty", "one", "from = \"" + Model + "\"\nbegins = \"empty\"\n" + Lines);
		Host = Tests::HostOf(Edition);
		Host.Player = Files.Path;
		Tests::FShellRun Run = Tests::Enter(Host, {Edition, false, FVisit{Edition, "*Empty", 1, {EVisitor::FirstJazz}}});
		constexpr int32 LongWait = 1500;
		REQUIRE(Tests::WaitFor(Run, [&] { return Run.Game->IsPlaying(); }, LongWait));
		Run.Play("100:+Right 300:-Right 310:+Left 700:-Left 710:+Right 720:J 800:-Right", 900);
		return Run;
	}
}

TEST_CASE("A level of the first game that was built anew plays as it did", "[Episodes][Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	const TResult<Jazz1::FPlayWorld> World = Jazz1::LoadPlayWorld(Game.Folder, Game.Tables, 0, 0);
	REQUIRE(World);
	const TResult<Jazz1::FLevel> Level = Jazz1::ReadLevel(Game.Folder.Read(Jazz1::LevelFile(0, 0)).Value(), 0, 0);
	REQUIRE(Level);
	const TResult<Jazz1::FPlayWorld> Anew = Jazz1::LoadPlayWorld(Game.Folder, Game.Tables, BuiltAnew(Level.Value()), 0, 0);
	REQUIRE(Anew);
	const auto Play = [&Game](const Jazz1::FPlayWorld& In)
	{
		auto State = std::make_unique<Jazz1::FPlayState>();
		auto Output = std::make_unique<Jazz1::FPlayOutput>();
		StartGame(*State, Jazz1::EDifficulty::Medium, Game.Tables.BlastAnimation, 1);
		StartLevel(In, *State);
		std::vector<int32> Way;
		for (const uint16 Keys : Tests::PlayedKeys(11, 3000))
		{
			StepPlay(In, *State, {Keys, false}, *Output);
			Way.insert(Way.end(), {State->Player.X, State->Player.Y, static_cast<int32>(State->Player.Score), State->Player.Health});
		}
		return Way;
	};
	const std::vector<int32> Was = Play(World.Value());
	CHECK(std::ranges::equal(Play(Anew.Value()), Was));
	// It is a way worth comparing.
	CHECK(std::ranges::count(Was, Was.front()) < static_cast<std::ptrdiff_t>(Was.size()) / 2);
}

TEST_CASE("A level of the second game that was built anew plays as it did", "[Episodes][Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	const auto Play = [&Game](const std::function<void(Jazz2::FLevelFile&)>& Change)
	{
		const Jazz2::FPlayWorld World = Tests::LoadLevel(Game, "castle1", Jazz2::EGameMode::Single, 1, 1, Change);
		auto State = std::make_unique<Jazz2::FPlayState>();
		Jazz2::FPlayOutput Output;
		const std::array Entrants{Jazz2::FEntrant{}};
		BeginLevel(World, *State, Entrants);
		std::vector<int32> Way;
		for (const Jazz2::FPlayerInput& Input : Tests::HeldKeys(11, 3000))
		{
			StepGame(World, *State, Output, std::span(&Input, 1));
			const Jazz2::FPlayer& Player = State->Players[0];
			Way.insert(Way.end(), {Player.X, Player.Y, Player.Score, Player.Health});
		}
		return Way;
	};
	const std::vector<int32> Was = Play({});
	CHECK(std::ranges::equal(Play([](Jazz2::FLevelFile& Level) { Level = BuiltAnew(Level); }), Was));
	CHECK(std::ranges::count(Was, Was.front()) < static_cast<std::ptrdiff_t>(Was.size()) / 2);
}

TEST_CASE("Nobody comes to grief in the program where a level is empty", "[Episodes][Shell][Jazz1][Jazz2]")
{
	if (!Tests::HasAllGames())
	{
		SKIP("not all games were found");
	}
	const Tests::FScratchFolder Files("Emptiness");
	Tests::FMadeUpHost Host;
	SECTION("In the first game they fall out of it, again and again")
	{
		const std::string Model = GENERATE("jazz1/level0.000", "jazz1/level0.016", "jazz1/level0.003");
		CAPTURE(Model);
		const Tests::FShellRun Run = RunInEmpty(Host, Files, EEdition::Jazz1, Model, {});
		CHECK_FALSE(Run.Game->Failure());
	}
	SECTION("In the second they come down on its lower edge")
	{
		const auto [Model, Lines] = GENERATE(table<std::string, std::string>({{"jazz2/castle1.j2l", ""}, {"jazz2/carrot1.j2l", "layer 4 size = \"8, 8\"\n"}, {"jazz2/colon1.j2l", "layer 4 size = \"1, 1\"\n"}}));
		CAPTURE(Model);
		const Tests::FShellRun Run = RunInEmpty(Host, Files, EEdition::Jazz2, Model, Lines);
		CHECK_FALSE(Run.Game->Failure());
		CHECK(Run.Game->IsPlaying());
	}
}
