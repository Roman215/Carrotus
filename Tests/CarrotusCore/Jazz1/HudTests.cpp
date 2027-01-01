#include "Jazz1/Picture/PlayPicture.h"
#include "Jazz1/Shell/Shell.h"
#include "Support/Jazz1Game.h"
#include "Support/ShellRun.h"

#include <catch_amalgamated.hpp>

#include <algorithm>

using namespace Carrotus;
using namespace Carrotus::Jazz1;

namespace
{
	constexpr FDisplaySize Area{2560, 1440};

	/** Whatever a level begins with is gone then. */
	constexpr int32 AfterGreeting = 400;

	Tests::FShellRun OpenLevel(Tests::FMadeUpHost& Host, FStartAt StartAt, int32 StepsBefore = AfterGreeting)
	{
		TResult<std::unique_ptr<IGameShell>> Shell = FShell::Open(*Tests::PlayerGames().Find(EEdition::Jazz1), Host, StartAt);
		REQUIRE(Shell);
		Tests::FShellRun Run(std::move(Shell.Value()), Host);
		Run.Game->SetArea(Area);
		Run.Step(StepsBefore);
		REQUIRE(Run.Game->IsPlaying());
		return Run;
	}

	int32 CountIn(const Tests::FShellRun& Run, uint8 Colours)
	{
		return static_cast<int32>(std::ranges::count_if(Run.Game->Latest().Items, [&](const FFrameItem& Item) { return Item.Ink.Colours == Colours && Item.Layer == Run.Game->Latest().Layers.size() - 1; }));
	}
}

TEST_CASE("The first game shows what the player has as the second does", "[Jazz1][Jazz2][Hud][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	Tests::FMadeUpHost UsualHost;
	UsualHost.Lent = {*Tests::PlayerGames().Find(EEdition::Jazz1), *Tests::PlayerGames().Find(EEdition::Jazz2)};
	Tests::FMadeUpHost Host;
	Host.Lent = UsualHost.Lent;
	Host.Chosen.Display.FirstHud = EHud::SecondGame;
	Tests::FShellRun Usual = OpenLevel(UsualHost, {0, 0});
	Tests::FShellRun Run = OpenLevel(Host, {0, 0});
	CHECK(Usual.Game->Latest().Height == 200);
	CHECK(CountIn(Usual, 2) == 0);

	// The level takes the panel's place, and its pixels are as large as before.
	CHECK(Run.Game->Scale() == Usual.Game->Scale());
	CHECK(Run.Game->Latest().Height == 206);
	CHECK(Run.Game->Latest().Width == Usual.Game->Latest().Width);
	const FFrame& Frame = Run.Game->Latest();
	CHECK(Frame.Layers[0].Window.Height == 206);
	CHECK((Frame.Layers.back().Window.Width == Area.Width && Frame.Layers.back().Window.Height == Area.Height));
	CHECK(Frame.Layers.back().Scale == FPixelScale{3, 3});
	// Seven digits of the score, six signs of the time, the weapon, its two, four hearts, and two for the lives; Jazz has his own face.
	CHECK(CountIn(Run, 2) == 7 + 6 + 1 + 2 + 4 + 2);
	CHECK(CountIn(Run, 0) == 1);
	CHECK(Run.Brightness() > 0.3);

	// With the second game's camera only the level changes.
	Host.Chosen.Display.FirstCamera = ELike::SecondGame;
	Run.Step(1);
	CHECK(Run.Game->Scale() == FPixelScale{3, 3});
	CHECK(Run.Game->Latest().Layers[0].Window.Height == 480);
	CHECK(CountIn(Run, 2) == 22);
	Host.Chosen.Display.FirstCamera = ELike::FirstGame;

	// The options change it in the middle of a level.
	const uint32 SheetBefore = Run.Game->SheetNumber();
	Host.Chosen.Display.FirstHud = EHud::FirstGame;
	Run.Tap("Escape", 60);
	Run.Tap("Up", 20);
	Run.Tap("Up", 20);
	Run.Tap("Enter", 60);
	Run.Tap("Escape", 60);
	Run.Step(60);
	REQUIRE(Run.Game->IsPlaying());
	CHECK(Run.Game->Latest().Height == 200);
	CHECK(CountIn(Run, 2) == 0);
	CHECK(Run.Game->SheetNumber() != SheetBefore);
}

TEST_CASE("With the second game's HUD the first greets as that does", "[Jazz1][Jazz2][Hud][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	constexpr int32 Signs = 22;
	constexpr int32 InTheMiddle = 170;
	const auto OwnLetters = [](const Tests::FShellRun& Run)
	{ return std::ranges::count_if(Run.Game->Latest().Items, [](const FFrameItem& Item) { return Item.Layer == PlayLayer::OnScreen || Item.Layer == PlayLayer::OverWater; }); };
	Tests::FMadeUpHost UsualHost;
	const Tests::FShellRun Usual = OpenLevel(UsualHost, {0, 0}, 40);
	CHECK(OwnLetters(Usual) == 8);

	Tests::FMadeUpHost Host;
	Host.Lent = {*Tests::PlayerGames().Find(EEdition::Jazz1), *Tests::PlayerGames().Find(EEdition::Jazz2)};
	Host.Chosen.Display.FirstHud = EHud::SecondGame;
	Tests::FShellRun Run = OpenLevel(Host, {0, 0}, 40);
	CHECK(OwnLetters(Run) == 0);
	Run.Step(InTheMiddle - 40);
	CHECK(CountIn(Run, 2) > Signs + 5);
	Run.Step(AfterGreeting - InTheMiddle);
	CHECK(CountIn(Run, 2) == Signs);
}

TEST_CASE("A HUD hears of each level and each life that begins", "[Jazz1][Hud]")
{
	struct FHeard final : IPlayHud
	{
		void SetHero(EHero) override {}
		void PutOn(FImageSheet&) override {}
		const FColourSet& Colours() const override { return None; }
		void Begin() override { ++Levels; }
		void Greet() override { ++Greetings; }
		void Step(const FHudContent&) override {}
		void Show(int32, int32, std::vector<FFrameItem>&) override {}

		FColourSet None{};
		int32 Levels = 0;
		int32 Greetings = 0;
	};
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const FPlayWorld World = LoadPlayWorld(Folder, Tests::OpenJazz1(EEdition::Jazz1).Tables, 0, 0).Value();
	const auto State = std::make_unique<FPlayState>();
	const auto Output = std::make_unique<FPlayOutput>();
	StartLevel(World, *State);
	FPlayPicture Picture(World, LoadPlayArt(Folder, World).Value());
	FHeard Hud;
	Picture.SetHud(*State, &Hud);
	CHECK((Hud.Levels == 1 && Hud.Greetings == 0));
	Picture.Begin(*State);
	CHECK((Hud.Levels == 2 && Hud.Greetings == 1));

	for (const int16 Wait : std::array<int16, 3>{0, 2, 1})
	{
		State->Player.RespawnWait = Wait;
		Picture.Step(*State, *Output);
		CHECK(Hud.Greetings == 1);
	}
	State->Player.RespawnWait = 0;
	Picture.Step(*State, *Output);
	Picture.Step(*State, *Output);
	CHECK(Hud.Greetings == 2);
}

TEST_CASE("Without the second game the first has its panel, whatever is chosen", "[Jazz1][Hud][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FMadeUpHost Host;
	Host.Chosen.Display.FirstHud = EHud::SecondGame;
	const Tests::FShellRun Run = OpenLevel(Host, {0, 0});
	CHECK(Run.Game->Latest().Height == 200);
	CHECK(CountIn(Run, 2) == 0);
}

TEST_CASE("The panel has the face of whoever plays", "[Jazz1][Jazz2][Hud][Guests]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	std::vector<std::vector<uint8>> Faces;
	for (const EHero Hero : {EHero::Jazz, EHero::Spaz, EHero::Lori, EHero::SecondJazz})
	{
		CAPTURE(static_cast<int32>(Hero));
		Tests::FMadeUpHost Host;
		Host.Lent = {*Tests::PlayerGames().Find(EEdition::Jazz1), *Tests::PlayerGames().Find(EEdition::Jazz2)};
		const Tests::FShellRun Run = OpenLevel(Host, {0, 0, EDifficulty::Medium, Hero});
		const FFrame& Frame = Run.Game->Latest();
		const auto Face = std::ranges::find_if(Frame.Items, [&](const FFrameItem& Item) { return Item.Layer == Frame.Layers.size() - 1 && Item.Ink.Colours == 1; });
		if (Hero == EHero::Jazz)
		{
			CHECK(Face == Frame.Items.end());
			continue;
		}
		REQUIRE(Face != Frame.Items.end());
		CHECK((Face->X == 88 && Face->Y == 17));
		const FImageSheet::FPlace& Place = Run.Game->Sheet().Place(Face->Image);
		std::vector<uint8>& Pixels = Faces.emplace_back();
		for (int32 Pixel = 0; Pixel < Place.Width * Place.Height; ++Pixel)
		{
			Pixels.push_back(Run.Game->Sheet().At(Place.X + Pixel % Place.Width, Place.Y + Pixel / Place.Width));
		}
		// As large as the one that is painted on the panel, in colours that are a figure's in every level of the second game.
		CHECK((Place.Width == 17 && Place.Height == 14));
		CHECK(std::ranges::all_of(Pixels, [](uint8 Number) { return Number == 0 || (Number >= 0x10 && Number < 0x60); }));
	}
	REQUIRE(Faces.size() == 3);
	CHECK((Faces[0] != Faces[1] && Faces[1] != Faces[2] && Faces[0] != Faces[2]));
}
