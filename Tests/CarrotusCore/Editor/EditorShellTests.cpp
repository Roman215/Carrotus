#include "Editor/EditorShell.h"
#include "Episodes/LevelBuild.h"
#include "Episodes/OwnEpisode.h"
#include "Guests/FirstThings.h"
#include "Support/OwnEpisodes.h"
#include "Support/PlayerGames.h"
#include "Support/VisitRun.h"

#include <catch_amalgamated.hpp>

#include <algorithm>

using namespace Carrotus;

namespace
{
	/** On a display of this size a pixel of the editor is one of the display, so that places are easily told. */
	constexpr FDisplaySize Display{853, 480};

	/** On the shelf: the way to a new episode, then the player's first. */
	constexpr FPointerPlace NewEpisode{100, 80};
	constexpr FPointerPlace OwnEpisode{300, 100};
	/** On an episode's page: its name and author, the pictures of its first world's first levels, and how one more is added after none. */
	constexpr FPointerPlace NameOfEpisode{80, 13};
	constexpr FPointerPlace Author{260, 13};
	constexpr FPointerPlace FirstLevel{280, 45};
	constexpr FPointerPlace SecondLevel{440, 45};
	constexpr FPointerPlace TrashOfFirst{238, 76};
	constexpr FPointerPlace AddLevel{230, 80};
	/** The first line of a list with two, and the first level of an episode's. */
	constexpr FPointerPlace FirstOfTwo{426, 227};
	constexpr FPointerPlace FirstOfLevels{426, 167};
	/** In the middle of a question's button that says yes. */
	constexpr FPointerPlace Yes{328, 278};
	/** On a level's page: somewhere in the level, and beside it whose things are shown, and the first of them. */
	constexpr FPointerPlace InLevel{300, 200};
	constexpr FPointerPlace WhoseThings{680, 62};
	constexpr FPointerPlace FirstThing{556, 137};

	Tests::FShellRun OpenEditor(Tests::FMadeUpHost& Host, const FEditorEntry& Entry = {})
	{
		Tests::FShellRun Run(Editor::FEditorShell::Open(Host, Entry), Host);
		Run.Game->SetArea(Display);
		Run.Step(5);
		return Run;
	}

	/** Seeks a line of a list that is open, and takes the first there is. */
	void Seek(Tests::FShellRun& Run, std::string_view Text)
	{
		Run.Type(Text);
		Run.Step(2);
		Run.Tap("Enter");
	}

	std::optional<Episodes::FOwnEpisode> OnlyEpisode(const Tests::FScratchFolder& Files)
	{
		const std::vector<Episodes::FOwnEpisode> All = Episodes::FindEpisodes(Files.Path, {});
		CHECK(All.size() == 1);
		return All.empty() ? std::nullopt : std::optional(All.front());
	}

	void WriteTwo(const Tests::FScratchFolder& Files, std::string_view First, std::string_view Second)
	{
		Tests::WriteEpisode(Files, "Two", "name = \"Two\"\nworld 1 = \"Here\"\nworld 1 levels = \"one, two\"\n");
		Tests::WriteLevel(Files, "Two", "one", First);
		Tests::WriteLevel(Files, "Two", "two", Second);
	}

	/** From the shelf to the first level of the player's only episode. */
	void OpenFirstLevel(Tests::FShellRun& Run)
	{
		Run.Click(OwnEpisode);
		Run.Click(FirstLevel);
	}
}

TEST_CASE("An episode is made from nothing in the editor", "[Editor][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FScratchFolder Files("EditorNew");
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz1);
	Host.Player = Files.Path;
	Tests::FShellRun Run = OpenEditor(Host);
	CHECK_FALSE(Run.Game->IsPlaying());

	Run.Click(NewEpisode);
	Run.Click(FirstOfTwo);
	Run.Click(NameOfEpisode);
	for (int32 Letter = 0; Letter < 12; ++Letter)
	{
		Run.Type("\b");
	}
	Run.Type("Carrot Hill");
	// Another field takes over from one that is being written.
	Run.Click(Author);
	Run.Type("Somebody");
	Run.Tap("Enter");
	Run.Click(AddLevel);
	Seek(Run, "Turtle Terror");
	Run.Click(FirstOfLevels);
	Run.Click(FirstOfTwo);
	Run.Click(FirstLevel);
	Run.Click(InLevel);
	Run.Tap("Escape");
	Run.Tap("Escape");
	CHECK_FALSE(Host.WentTo);

	const std::optional<Episodes::FOwnEpisode> Made = OnlyEpisode(Files);
	REQUIRE(Made);
	CHECK(Made->Name == "Carrot Hill");
	CHECK(Made->Author == "Somebody");
	CHECK(Made->Game == EGame::Jazz1);
	REQUIRE(Made->Worlds.size() == 1);
	REQUIRE(Made->Worlds.front().Levels.size() == 1);
	const TResult<Episodes::FLevelText> Level = Made->ReadLevel(Made->Worlds.front().Levels.front());
	REQUIRE(Level);
	const std::vector<uint8> Bytes = Level.Value().Write("");
	const std::string Text(Bytes.begin(), Bytes.end());
	CHECK(Text.find("jazz1/level") != std::string::npos);
	CHECK(Text.find("[tiles]") != std::string::npos);

	SECTION("which leaves to the menus it was opened from")
	{
		Run.Tap("Escape");
		REQUIRE(Host.WentTo);
		CHECK((Host.WentTo->Game == EEdition::Jazz1 && Host.WentTo->bToMenus && !Host.WentTo->Editor));
	}
}

TEST_CASE("A controller works the editor with a pointer of its own", "[Editor][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FScratchFolder Files("EditorController");
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz1);
	Host.Player = Files.Path;
	Tests::FShellRun Run = OpenEditor(Host);
	using enum IGameShell::EPointer;
	CHECK(Run.Game->Pointer() == Mouse);
	const uint32 Shelf = Run.Game->SheetNumber();
	// From the upper left corner to the card of the first game's first episode.
	Run.PointAt({60, 40});
	Run.Step(2);
	Run.Press("Gamepad_LeftStick_Down");
	for (int32 Step = 0; Step < 400 && Run.Game->Pointer() == Mouse; ++Step)
	{
		Run.Step();
	}
	CHECK(Run.Game->Pointer() == Own);
	Run.Step(60);
	Run.Release("Gamepad_LeftStick_Down");
	Run.Tap("Gamepad_FaceButton_Bottom");
	CHECK(Run.Game->SheetNumber() == Shelf + 1);
	Run.Tap("Gamepad_FaceButton_Right");
	CHECK(Run.Game->SheetNumber() == Shelf + 2);
	Run.PointAt({61, 40});
	Run.Step(2);
	CHECK(Run.Game->Pointer() == Mouse);
}

TEST_CASE("A game's own episode opens as a copy, which has no files before it is changed", "[Editor][Shell]")
{
	const EEdition Edition = GENERATE(EEdition::Jazz1, EEdition::Jazz2);
	if (Tests::PlayerGames().Find(Edition) == nullptr)
	{
		SKIP("the player's copy was not found");
	}
	const Tests::FScratchFolder Files("EditorCopy");
	Tests::FMadeUpHost Host = Tests::HostOf(Edition);
	Host.Lent = {*Tests::PlayerGames().Find(Edition)};
	Host.Player = Files.Path;
	Tests::FShellRun Run = OpenEditor(Host, {Edition, {}});
	// The first card of the first game below the player's own. Each page has a sheet of its own.
	const uint32 Shelf = Run.Game->SheetNumber();
	Run.Click({130, 180});
	CHECK(Run.Game->SheetNumber() == Shelf + 1);
	Run.Click(FirstLevel);
	CHECK(Run.Game->SheetNumber() == Shelf + 2);
	Run.Tap("Escape");
	Run.Tap("Escape");
	CHECK(Run.Game->SheetNumber() == Shelf + 4);
	CHECK(Episodes::FindEpisodes(Files.Path, {}).empty());
	Run.Click({130, 180});
	Run.Click(FirstLevel);
	Run.Click(InLevel);
	Run.Tap("Escape");
	const std::optional<Episodes::FOwnEpisode> Copy = OnlyEpisode(Files);
	REQUIRE(Copy);
	CHECK(Copy->Worlds.size() > 1);
	CHECK(Copy->BuiltFrom() == Edition);
}

TEST_CASE("A page is there from its first picture on", "[Editor][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FScratchFolder Files("EditorPages");
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz1);
	Host.Player = Files.Path;
	WriteTwo(Files, "from = \"jazz1/level0.000\"\n", "from = \"jazz1/level0.000\"\n");
	Tests::FShellRun Run(Editor::FEditorShell::Open(Host, {}), Host);
	/** Planets come one after another: all but them is as it stays. */
	const auto IsNearlyWhole = [&Run]
	{
		constexpr double Nearly = 0.9;
		const FColourRaster First = Run.OnDisplay();
		Run.Step(30);
		const FColourRaster Later = Run.OnDisplay();
		std::size_t Alike = 0;
		for (std::size_t Pixel = 0; Pixel < First.Pixels.size(); ++Pixel)
		{
			Alike += First.Pixels[Pixel] == Later.Pixels[Pixel] ? 1 : 0;
		}
		return static_cast<double>(Alike) > Nearly * static_cast<double>(First.Pixels.size());
	};
	Run.Game->SetArea(Display);
	CHECK(IsNearlyWhole());

	Run.Click(OwnEpisode);
	const uint32 Episode = Run.Game->SheetNumber();
	Run.PointAt({1, 300});
	Run.Press("Escape");
	for (int32 Step = 0; Step < 10 && Run.Game->SheetNumber() == Episode; ++Step)
	{
		Run.Step();
	}
	REQUIRE(Run.Game->SheetNumber() == Episode + 1);
	CHECK(IsNearlyWhole());
}

TEST_CASE("A level is seen from far away, also one with the tiles of another world", "[Editor][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	std::array<int32, 3> Pictures{};
	constexpr std::array<std::string_view, 3> Seconds{"from = \"jazz1/level0.099\"\n", "from = \"jazz1/level0.000\"\n", "from = \"jazz1/level0.018\"\n"};
	for (std::size_t Each = 0; Each < Seconds.size(); ++Each)
	{
		const Tests::FScratchFolder Files("EditorSketches");
		Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz1);
		Host.Player = Files.Path;
		WriteTwo(Files, "from = \"jazz1/level0.000\"\n", Seconds[Each]);
		Tests::FShellRun Run = OpenEditor(Host);
		Run.Click(OwnEpisode);
		Pictures[Each] = Run.Game->Sheet().ImageCount();
	}
	// Nothing is seen of a level that is not there.
	CHECK(Pictures[1] == Pictures[0] + 1);
	CHECK(Pictures[2] == Pictures[1]);
}

TEST_CASE("A level is brought things of another world", "[Editor][Shell][Brought]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FScratchFolder Files("EditorBrought");
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz1);
	Host.Player = Files.Path;
	WriteTwo(Files, "from = \"jazz1/level0.000\"\n", "from = \"jazz1/level0.000\"\n");
	Tests::FShellRun Run = OpenEditor(Host);
	OpenFirstLevel(Run);
	Run.Tap("Tab");
	Run.Click(WhoseThings);
	Seek(Run, "Medivo");
	Run.Click(FirstThing);
	Run.Click(InLevel);
	Run.Tap("Escape");
	const auto LineOf = [&Files](std::string_view Name)
	{
		const TResult<Episodes::FLevelText> Text = OnlyEpisode(Files)->ReadLevel("one");
		return Text ? Text.Value().Word(Name).value_or(std::string()) : std::string();
	};
	const std::string Source = LineOf("thing.128");
	CHECK(Source.starts_with("jazz1/level"));
	CHECK(Source.find(".002/") != std::string::npos);
	CHECK(LineOf("thing.129").empty());

	// It is among the level's own the next time, and gone from the file with the last of it.
	Tests::FShellRun Again = OpenEditor(Host);
	OpenFirstLevel(Again);
	Again.PointAt(InLevel);
	Again.Tap("Tab");
	Again.Press("RightMouseButton");
	Again.Step(3);
	Again.Release("RightMouseButton");
	Again.Step(3);
	Again.Tap("Escape");
	CHECK(LineOf("thing.128").empty());
}

TEST_CASE("A level of the first game is painted with things of the second", "[Editor][Shell][Lent]")
{
	CARROTUS_REQUIRE_EDITION(Second, EEdition::Jazz2);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FScratchFolder Files("EditorLent");
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz1);
	Host.Lent.push_back(*Tests::PlayerGames().Find(EEdition::Jazz2));
	Host.Player = Files.Path;
	WriteTwo(Files, "from = \"jazz1/level0.000\"\n", "from = \"jazz1/level0.000\"\n");
	const auto Written = [&Files]
	{
		const TResult<Episodes::FLevelText> Text = OnlyEpisode(Files)->ReadLevel("one");
		const std::vector<uint8> Bytes = Text ? Text.Value().Write("") : std::vector<uint8>();
		return std::string(Bytes.begin(), Bytes.end());
	};
	Tests::FShellRun Run = OpenEditor(Host);
	OpenFirstLevel(Run);
	Run.Tap("Tab");
	Run.Click(WhoseThings);
	Seek(Run, "Jazz Jackrabbit 2");
	Run.Click(FirstThing);
	Run.Click(InLevel);
	Run.Tap("Escape");
	const std::string Text = Written();
	CHECK(Text.find('@') != std::string::npos);
	CHECK(Text.find("thing.128") == std::string::npos);

	// It can be taken out again, by whoever opens the level the next time.
	Tests::FShellRun Again = OpenEditor(Host);
	OpenFirstLevel(Again);
	Again.PointAt(InLevel);
	Again.Tap("Tab");
	Again.Press("RightMouseButton");
	Again.Step(3);
	Again.Release("RightMouseButton");
	Again.Step(3);
	Again.Tap("Escape");
	CHECK(Written().find('@') == std::string::npos);
}

TEST_CASE("A level of the second game is painted with things of the first", "[Editor][Shell][Lent]")
{
	CARROTUS_REQUIRE_EDITION(First, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FScratchFolder Files("EditorLentToSecond");
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz2);
	Host.Player = Files.Path;
	const std::string Model = "from = \"jazz2/castle1.j2l\"\n";
	WriteTwo(Files, Model, Model);
	const auto LineOf = [&Files](std::string_view Name)
	{
		const TResult<Episodes::FLevelText> Text = OnlyEpisode(Files)->ReadLevel("one");
		return Text ? Text.Value().Word(Name).value_or(std::string()) : std::string();
	};
	{
		Tests::FShellRun Run = OpenEditor(Host);
		OpenFirstLevel(Run);
		Run.Tap("Tab");
		Run.Click(WhoseThings);
		Seek(Run, "Medivo");
		Run.Click(FirstThing);
		Run.Click(InLevel);
		// Another one of the same, which needs no other name.
		Run.Click({InLevel.X + 64, InLevel.Y});
		Run.Tap("Escape");
	}
	CHECK(LineOf("thing.128").find(".002/") != std::string::npos);
	CHECK(LineOf("thing.129").empty());
	const TResult<Episodes::FLevelText> Text = OnlyEpisode(Files)->ReadLevel("one");
	REQUIRE(Text);
	const TResult<Episodes::FSecondBuild> Built = Episodes::BuildSecond(Folder, Text.Value(), {}, [&Host](EEdition Edition) { return Host.Installed(Edition); });
	REQUIRE(Built);
	CHECK(Built.Value().Unread == 0);
	REQUIRE(Built.Value().Level.Lent != nullptr);
	CHECK(Built.Value().Level.Lent->Placed.size() == 2);

	// It is known the next time, and without the first game there is nothing to choose from.
	const bool bHasFirstGame = GENERATE(true, false);
	CAPTURE(bHasFirstGame);
	if (!bHasFirstGame)
	{
		std::erase_if(Host.Lent, [](const FInstalledEdition& Each) { return EditionOf(Each.Edition).Game == EGame::Jazz1; });
	}
	Tests::FShellRun Again = OpenEditor(Host);
	OpenFirstLevel(Again);
	Again.PointAt(InLevel);
	Again.Tap("Tab");
	for (const FPointerPlace Place : {InLevel, FPointerPlace{InLevel.X + 64, InLevel.Y}})
	{
		Again.PointAt(Place);
		Again.Step(3);
		Again.Press("RightMouseButton");
		Again.Step(3);
		Again.Release("RightMouseButton");
		Again.Step(3);
	}
	Again.Tap("Escape");
	CHECK(LineOf("thing.128").empty());
}

TEST_CASE("Levels are put in another order, and taken out", "[Editor][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FScratchFolder Files("EditorOrder");
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz1);
	Host.Player = Files.Path;
	constexpr std::string_view Empty = "from = \"jazz1/level0.000\"\nname = \"Any\"\n";
	WriteTwo(Files, Empty, Empty);
	Tests::FShellRun Run = OpenEditor(Host);
	Run.Click(OwnEpisode);

	SECTION("by drawing one behind another")
	{
		Run.PointAt(FirstLevel);
		Run.Step(2);
		Run.Press("LeftMouseButton");
		Run.Step(2);
		Run.PointAt({SecondLevel.X + 40, SecondLevel.Y});
		Run.Step(5);
		Run.Release("LeftMouseButton");
		Run.Step(5);
		Run.Tap("Escape");
		CHECK(OnlyEpisode(Files)->Worlds.front().Levels == std::vector<std::string>{"two", "one"});
	}

	SECTION("and out of it, but not off the disk")
	{
		Run.Click(TrashOfFirst);
		Run.Click(Yes);
		Run.Tap("Escape");
		CHECK(OnlyEpisode(Files)->Worlds.front().Levels == std::vector<std::string>{"two"});
		CHECK(std::filesystem::exists(Files.Path / "Episodes" / "Two" / "levels" / "removed" / "one.txt"));
		CHECK_FALSE(std::filesystem::exists(Files.Path / "Episodes" / "Two" / "levels" / "one.txt"));
	}
}

TEST_CASE("A level is tried from the editor, which waits as it was", "[Editor][Shell][Episodes]")
{
	constexpr int32 LongWait = 1500;
	constexpr uint8 EndSign = 0x1b;
	const bool bIsFirst = GENERATE(true, false);
	const EEdition Edition = bIsFirst ? EEdition::Jazz1 : EEdition::Jazz2;
	if (Tests::PlayerGames().Find(Edition) == nullptr)
	{
		SKIP("the player's copy was not found");
	}
	const Tests::FScratchFolder Files("EditorTry");
	Tests::FMadeUpHost Host = Tests::HostOf(Edition);
	Host.Player = Files.Path;
	constexpr std::string_view First = "jazz1/level0.000";
	// Who begins in it is at its end at once.
	const std::string Ends = bIsFirst ? Tests::LevelAround(First, std::to_string(Tests::EventOfKind(First, EndSign))) : Tests::LevelAround("jazz2/carrot1.j2l", "17");
	WriteTwo(Files, Ends, Ends);
	Tests::FShellRun Editor = OpenEditor(Host, {Edition, {}});
	OpenFirstLevel(Editor);
	Editor.Tap("F5");
	REQUIRE(Host.WentTo);
	const FGameEntry There = *std::exchange(Host.WentTo, std::nullopt);
	REQUIRE(There.Visit);
	CHECK(There.Game == Edition);
	CHECK(There.Visit->Episode == "*Two/one");
	REQUIRE(There.Visit->Desk != nullptr);

	Tests::FShellRun Game = Tests::Enter(Host, There);
	Game.Step(3);
	CHECK(Game.Game->IsPlaying());

	SECTION("until the player wants to go on with it")
	{
		Game.Tap("F5");
	}

	SECTION("or until it is done, whatever comes after it in the episode")
	{
		for (int32 Step = 0; Step < LongWait && !Host.WentTo; Step += 20)
		{
			Game.Tap(Step % 40 == 0 ? "SpaceBar" : "Enter", 20);
		}
	}

	REQUIRE(Host.WentTo);
	const FGameEntry Back = *std::exchange(Host.WentTo, std::nullopt);
	REQUIRE(Back.Editor);
	CHECK(Back.Editor->Desk == There.Visit->Desk);
	// It is at the same level again.
	Tests::FShellRun Again = OpenEditor(Host, *Back.Editor);
	Again.Tap("F5");
	REQUIRE(Host.WentTo);
	CHECK(Host.WentTo->Visit->Episode == "*Two/one");
}

TEST_CASE("A level that is tried begins again however often it is lost", "[Editor][Shell][Episodes]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FScratchFolder Files("EditorLives");
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz1);
	Host.Player = Files.Path;
	// Nothing is below who begins there.
	constexpr std::string_view Bottomless = "from = \"jazz1/level0.000\"\n";
	WriteTwo(Files, Bottomless, Bottomless);
	Tests::FShellRun Editor = OpenEditor(Host);
	OpenFirstLevel(Editor);
	Editor.Tap("F5");
	REQUIRE(Host.WentTo);
	const FGameEntry There = *std::exchange(Host.WentTo, std::nullopt);
	Tests::FShellRun Game = Tests::Enter(Host, There);
	int32 Playing = 0;
	constexpr int32 LongEnoughForAllLives = 8000;
	for (int32 Step = 0; Step < LongEnoughForAllLives; ++Step)
	{
		Game.Step();
		Playing += Game.Game->IsPlaying() ? 1 : 0;
	}
	CHECK_FALSE(Host.WentTo);
	CHECK(Playing > LongEnoughForAllLives / 2);
}
