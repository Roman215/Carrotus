#include "Jazz2/Formats/DataLibrary.h"
#include "Jazz2/Formats/EpisodeFile.h"
#include "Jazz2/Formats/LanguageFile.h"
#include "Jazz2/Formats/LevelFile.h"
#include "Jazz2/Formats/Tileset.h"
#include "Jazz2/Play/Game.h"
#include "Jazz2/Formats/RecordingFile.h"
#include "Jazz2/Sound/Module.h"
#include "Support/Jazz2Game.h"
#include "Support/Jazz2Shell.h"
#include "Support/PlayerGames.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <set>

using namespace Carrotus;

namespace
{
	/** Where the flakes are that the latest picture of the menus shows. */
	std::vector<int32> FlakesAcross(const Tests::FShellRun& Run)
	{
		constexpr uint32 OfSnow = 0x80000000;
		std::vector<int32> Places;
		for (const FFrameItem& Item : Run.Game->Latest().Items)
		{
			if (Item.Key >= OfSnow)
			{
				Places.push_back(Item.X / Run.Game->Latest().PartsOfPixel);
			}
		}
		return Places;
	}

	int32 FlakesIn(std::span<const int32> Places, int32 From, int32 To)
	{
		return static_cast<int32>(std::ranges::count_if(Places, [=](int32 X) { return X >= From && X < To; }));
	}

	Tests::FShellRun OpenChristmas(Tests::FMadeUpHost& Host, std::optional<Jazz2::FStartAt> StartAt = Jazz2::FStartAt{}, FDisplaySize Size = {640, 480})
	{
		return Tests::OpenJazz2(Host, std::move(StartAt), Size, EEdition::ChristmasChronicles);
	}
}

TEST_CASE("Everything in the folder of The Christmas Chronicles can be read", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::ChristmasChronicles);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::ChristmasChronicles);
	const auto Each = [&](std::string_view Ending, const auto& Check)
	{
		const std::vector<std::string> Names = Folder.Names(Ending);
		CHECK_FALSE(Names.empty());
		for (const std::string& Name : Names)
		{
			CAPTURE(Name);
			Check(Folder.Read(Name).Value());
		}
	};
	std::set<std::string> Songs;
	Each(".j2l", [&](const std::vector<uint8>& Bytes)
	{
		const TResult<Jazz2::FLevelFile> Level = Jazz2::ReadLevelFile(Bytes);
		REQUIRE(Level);
		CHECK(Folder.Has(Level->Tileset));
		Songs.insert(Level->Music);
	});
	std::set<std::string> SongsNotThere;
	for (const std::string& Song : Songs)
	{
		CAPTURE(Song);
		const TResult<std::vector<uint8>> Bytes = Folder.Read(Song.find('.') != std::string::npos ? Song : Song + ".j2b");
		if (!Bytes)
		{
			SongsNotThere.insert(Song);
			continue;
		}
		CHECK(Jazz2::ReadModule(Bytes.Value(), Game.Tables.AmigaTuning));
	}
	// A level that a player made for it asks for one that did not come with it.
	CHECK(SongsNotThere == std::set<std::string>{"Happyfq.mod"});
	Each(".j2t", [](const std::vector<uint8>& Bytes) { CHECK(Jazz2::ReadTileset(Bytes)); });
	Each(".j2s", [](const std::vector<uint8>& Bytes) { CHECK(Jazz2::ReadLanguageFile(Bytes)); });
	Each(".j2e", [](const std::vector<uint8>& Bytes) { CHECK(Jazz2::ReadEpisodeFile(Bytes)); });
	Each(".j2m", [](const std::vector<uint8>& Bytes) { CHECK(Jazz2::ReadRecording(Bytes)); });
	for (int32 Set = 0; Set < Game.Animations.SetCount(); ++Set)
	{
		CAPTURE(Set);
		CHECK(Game.Animations.ReadSet(Set));
	}
	const TResult<Jazz2::FDataLibrary> Library = Jazz2::FDataLibrary::Open(Folder.Read("Data.j2d").Value());
	REQUIRE(Library);
	CHECK(std::ranges::all_of(Library->Names(), [&](const std::string& Name) { return static_cast<bool>(Library->Read(Name)); }));
}

TEST_CASE("The Christmas edition's menus lead into its first level", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::ChristmasChronicles);
	Tests::FMadeUpHost Host;
	Tests::FShellRun Run = OpenChristmas(Host);
	Tests::GoToMainPage(Run);
	CHECK(Tests::Brightness(Run) > 0.5);
	// What to play, the episode, who plays, and how hard.
	for (int32 Page = 0; Page < 5; ++Page)
	{
		CAPTURE(Page);
		CHECK_FALSE(Tests::ShowsLevel(Run));
		CHECK(FlakesAcross(Run).size() > 100);
		Run.Tap("Enter", 60);
	}
	Tests::EnterLevel(Run);
	Run.Step(100);
	CHECK(Tests::ShowsLevel(Run));
	CHECK(Tests::Brightness(Run) > 0.5);
	CHECK(Run.Loudness(3) > 1000);
}

TEST_CASE("It snows across the whole of a wide screen, as thick as on a narrow one", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::ChristmasChronicles);
	constexpr int32 Wide = 1706;
	Tests::FMadeUpHost Host;
	Tests::FShellRun Narrow = OpenChristmas(Host);
	Tests::FShellRun Run = OpenChristmas(Host, Jazz2::FStartAt{}, {Wide, 480});
	Tests::GoToMainPage(Narrow);
	Tests::GoToMainPage(Run);
	int32 Few = 0;
	std::array<int32, 3> Parts{};
	for (int32 Look = 0; Look < 20; ++Look)
	{
		Narrow.Step(5);
		Run.Step(5);
		Few += static_cast<int32>(FlakesAcross(Narrow).size());
		const std::vector<int32> Places = FlakesAcross(Run);
		for (int32 Part = 0; Part < 3; ++Part)
		{
			Parts[static_cast<std::size_t>(Part)] += FlakesIn(Places, Wide * Part / 3, Wide * (Part + 1) / 3);
		}
	}
	for (const int32 Part : Parts)
	{
		CHECK(Part * 3 * 640 / Wide > Few / 2);
		CHECK(Part * 3 * 640 / Wide < Few * 2);
	}
}

TEST_CASE("The Christmas edition's last level leads back to the menus", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::ChristmasChronicles);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::ChristmasChronicles);
	Tests::FMadeUpHost Host;
	Tests::FShellRun Run = OpenChristmas(Host, Jazz2::FStartAt{.Level = "xmas3.j2l", .Episode = "xmas99.j2e"});
	Tests::EnterLevel(Run);
	Run.Step(50);
	Run.Type(Game.Tables.Cheats[static_cast<std::size_t>(Jazz2::ECheat::NextLevel)]);
	REQUIRE(Tests::WaitFor(Run, [&] { return !Tests::ShowsLevel(Run); }));
	// No other episode and no film: the high scores, then the title, and the menus behind it lead on as ever.
	REQUIRE(Tests::WaitFor(Run, [&] { Run.Tap("Enter"); return !FlakesAcross(Run).empty(); }));
	CHECK_FALSE(Tests::ShowsLevel(Run));
	CHECK(FlakesAcross(Run).size() > 100);
}

TEST_CASE("Whatever a party chooses in the Christmas edition, it hunts for gems until its fix lets it race", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::ChristmasChronicles);
	const bool bFixed = GENERATE(false, true);
	Tests::FMadeUpHost Host;
	Host.Chosen.Rules.bAllParties = bFixed;
	Host.Chosen.SecondGame.PlayerCount = 2;
	Host.Chosen.SecondGame.Players[0].Name = "One";
	Host.Chosen.SecondGame.Players[1].Name = "Two";
	Tests::FShellRun Run = OpenChristmas(Host);
	Tests::GoToMainPage(Run);
	Run.Tap("Enter", 60);
	Run.Tap("Down");
	Run.Tap("Enter", 60);
	// From the hunt up to the race, which Enter does not take unless it is mended.
	Run.Tap("Up");
	Run.Tap("Enter", 60);
	// The hunt; so many; as they were the last time; its own level.
	for (int32 Page = bFixed ? 1 : 0; Page < 4; ++Page)
	{
		CAPTURE(Page);
		REQUIRE_FALSE(Tests::ShowsLevel(Run));
		Run.Tap("Enter", 60);
	}
	Tests::EnterLevel(Run);
	Run.Step(20);
	CHECK(Run.Game->Latest().Views.size() == 2);
}
