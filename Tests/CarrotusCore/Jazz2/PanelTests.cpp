#include "Jazz2/Picture/PlayPanel.h"
#include "Jazz2/Shell/SavedLevel.h"
#include "Presentation/FrameLayout.h"
#include "Presentation/FrameRaster.h"
#include "Support/Jazz2Game.h"
#include "Support/Jazz2Shell.h"

#include <algorithm>
#include <catch_amalgamated.hpp>
#include <functional>
#include <memory>
#include <numeric>

using namespace Carrotus;

namespace
{
	constexpr FDisplaySize Area{2560, 1440};
	constexpr int32 RowsOfLevel = 403;
	constexpr int32 Layers = Jazz2::LayerCount + 3;

	void Lend(Tests::FMadeUpHost& Host)
	{
		Host.Lent = {*Tests::PlayerGames().Find(EEdition::Jazz1), *Tests::PlayerGames().Find(EEdition::Jazz2)};
	}

	bool HasPanel(const Tests::FShellRun& Run) { return Run.Game->Latest().Layers.size() > Layers; }

	/** A digit on the panel by the place of its corner there; -1 where there is none. */
	int32 DigitAt(const Tests::FShellRun& Run, int32 X, int32 Y)
	{
		constexpr int32 FirstDigit = 8;
		constexpr int32 DigitRow = 48;
		const FFrame& Frame = Run.Game->Latest();
		const auto Found = std::ranges::find_if(Frame.Items, [&](const FFrameItem& Item)
			{ return Item.Layer == Layers && Item.Source.Y == DigitRow && Item.X == X * Frame.PartsOfPixel && Item.Y == Y * Frame.PartsOfPixel; });
		return Found == Frame.Items.end() ? -1 : (Found->Source.X - FirstDigit) / Found->Source.Width;
	}

	/** What stands on the screen of the level's view. */
	std::ptrdiff_t SignsOnScreen(const Tests::FShellRun& Run)
	{
		return std::ranges::count_if(Run.Game->Latest().Items, [](const FFrameItem& Item) { return Item.Layer == Layers - 1; });
	}

	/** A panel with nothing on it. */
	class FBarePanel final : public Jazz2::IPlayPanel
	{
	public:
		void PutOn(FImageSheet&, const Jazz2::FLook*) override {}
		const FColourSet& Colours() const override { return None; }
		void GoTo(const Jazz2::FPlayWorld&, const Jazz2::FPlayState&, const Jazz2::FPlaceInGame&) override {}
		void Show(uint8, uint8, std::vector<FFrameItem>&) const override {}
		void Greet(uint8, std::vector<FFrameItem>&) const override {}

	private:
		FColourSet None{};
	};

	/** Until then the words a level begins with are gone. */
	constexpr int32 AfterGreeting = 500;

	Tests::FShellRun OpenSecondLevel(Tests::FMadeUpHost& Host, int32 StepsBefore = AfterGreeting)
	{
		Tests::FShellRun Run = Tests::OpenJazz2(Host, Jazz2::FStartAt{.Level = "castle1n.j2l"}, Area);
		Tests::EnterLevel(Run);
		Run.Step(StepsBefore);
		return Run;
	}
}

TEST_CASE("The second game shows what the player has on the first one's panel", "[Jazz1][Jazz2][Hud]")
{
	CARROTUS_REQUIRE_EDITION(FirstFolder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	Tests::FMadeUpHost Host;
	Lend(Host);
	Host.Chosen.Display.SecondHud = EHud::FirstGame;
	Tests::FShellRun Run = OpenSecondLevel(Host);
	REQUIRE(HasPanel(Run));
	const FFrame& Frame = Run.Game->Latest();
	CHECK(Frame.Height == 480);
	// The level goes on beside the panel, and what stands on the screen lies above it.
	CHECK(Frame.Views[0].Window.Height == 480);
	CHECK(Frame.Layers[Jazz2::LayerCount].Window.Height == 480);
	CHECK(Frame.Layers[Layers - 1].Window.Height == RowsOfLevel);
	CHECK(Frame.Layers.back().Scale == FPixelScale{6, 7});
	CHECK((Frame.Layers.back().Window.Width == 320 * 6 && Frame.Layers.back().Window.Height == 33 * 7));
	CHECK(SignsOnScreen(Run) == 0);

	// The first episode's second level.
	CHECK((DigitAt(Run, 168, 20) == 0 && DigitAt(Run, 176, 20) == 1 && DigitAt(Run, 188, 20) == 2));
	CHECK((DigitAt(Run, 108, 20) == 0 && DigitAt(Run, 116, 20) == 3));
	const int32 Seconds = DigitAt(Run, 120, 6) * 10 + DigitAt(Run, 128, 6);
	CHECK((Seconds >= 7 && Seconds <= 9));

	// The level's rows are free again at once, and its signs back.
	Host.Chosen.Display.SecondHud = EHud::SecondGame;
	Run.Step(2);
	CHECK_FALSE(HasPanel(Run));
	CHECK(Run.Game->Latest().Views[0].Window.Height == 480);
	CHECK(SignsOnScreen(Run) > 7);
	Host.Chosen.Display.SecondHud = EHud::FirstGame;
	Run.Step(2);
	CHECK(HasPanel(Run));

	// A game that is saved keeps a picture of the level alone.
	Run.Tap("F6", 20);
	Run.Tap("Enter");
	Run.Type("Panel");
	Run.Step(3);
	Run.Tap("Enter", 5);
	REQUIRE(Host.Files.contains("SAVEGAME.000"));
	const TResult<Jazz2::FSavedLevel> Saved = Jazz2::ReadSavedLevel(Host.Files.find("SAVEGAME.000")->second);
	REQUIRE(Saved);
	REQUIRE(Saved.Value().HasPicture());
	constexpr uint8 Black = 15;
	const auto LastRow = Saved.Value().Picture.end() - Jazz2::FSavedLevel::PictureWidth;
	CHECK(std::ranges::any_of(LastRow, Saved.Value().Picture.end(), [](uint8 Shade) { return Shade != Black; }));
}

TEST_CASE("The second game's levels go on beside the first one's panel, where they end too", "[Jazz2][Hud]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	const Jazz2::FPlayArt Art = Tests::ReadArt(Game);
	constexpr int32 Width = 1708;
	constexpr int32 Height = 480;
	constexpr int32 Pixel = 0x10000;
	FBarePanel Panel;
	const auto Look = [&](std::string_view Name, bool bAtLowerEnd, bool bBeside)
	{
		Jazz2::FPlayWorld World = Tests::LoadLevel(Game, Name);
		const auto State = std::make_unique<Jazz2::FPlayState>();
		const std::array Entrants{Jazz2::FEntrant{}};
		Jazz2::BeginLevel(World, *State, Entrants);
		Jazz2::FitViews(World, *State, Width, RowsOfLevel, true, bBeside ? Height - RowsOfLevel : 0);
		State->Players[0].CameraY = bAtLowerEnd ? World.BottomEnd() - RowsOfLevel * Pixel : State->Players[0].CameraY;
		Jazz2::FPlayPicture Picture(World, Art, &Panel);
		Picture.SetAmbientLight(false);
		Picture.FitPanel({.Rows = Height - RowsOfLevel, .bIsBesideLevel = bBeside});
		Picture.Step(*State, {});
		FFrameLayout Layout;
		Layout.LayOut(Picture.Latest(), nullptr, 1.0, Picture.Sheet(), {});
		FColourRaster Seen;
		DrawFrame(Layout, Picture.Latest(), Picture.Sheet(), {}, Seen);
		return Seen;
	};
	// A wall behind it, layers that move at paces of their own, and a sky that is a flat ground with stars strewn over all of it.
	constexpr int32 MostStars = Width / 8 * 2;
	for (const auto& [Name, Stars] : {std::pair<std::string_view, int32>{"castle1", 0}, {"medivo1", 0}, {"town2", MostStars}})
	{
		for (const bool bAtLowerEnd : {false, true})
		{
			CAPTURE(Name, bAtLowerEnd);
			const FColourRaster Without = Look(Name, bAtLowerEnd, false);
			const FColourRaster With = Look(Name, bAtLowerEnd, true);
			REQUIRE((With.Width == Width && With.Height == Height && Without.Pixels.size() == With.Pixels.size()));
			const auto Below = static_cast<std::ptrdiff_t>(RowsOfLevel) * Width;
			CHECK(std::transform_reduce(With.Pixels.begin(), With.Pixels.begin() + Below, Without.Pixels.begin(), 0, std::plus<>(), std::not_equal_to<>()) <= Stars);
			const auto LitIn = [&With](int32 Row)
			{
				const auto First = With.Pixels.begin() + static_cast<std::ptrdiff_t>(Row) * Width;
				return std::count_if(First, First + Width, [](const FColour& Colour) { return Colour != FColour{}; });
			};
			for (int32 Row = RowsOfLevel; Row < Height; ++Row)
			{
				CAPTURE(Row);
				CHECK(LitIn(Row) > Width / 4);
			}
		}
	}
}

TEST_CASE("A life for gems is told over their number, and its face goes to those of the others", "[Jazz2][Hud]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	constexpr int32 Pixel = 0x10000;
	constexpr int32 PanelRows = 77;
	constexpr uint32 OneMore = 0x80;
	constexpr uint32 Face = 0xff;
	using Jazz2::FMessage;
	FBarePanel Panel;
	for (const auto& [Width, Height, FaceColumn] : {std::array{640, 480, 0}, std::array{320, 200, 0}, std::array{640, 480 - PanelRows, 212}, std::array{1708, 480 - PanelRows, 746}})
	{
		Jazz2::FPlayWorld World = Tests::LoadLevel(Game, "castle1");
		World.Fixes.bLifeForGems = true;
		const auto State = std::make_unique<Jazz2::FPlayState>();
		const std::array Entrants{Jazz2::FEntrant{}};
		Jazz2::BeginLevel(World, *State, Entrants);
		Jazz2::FitViews(World, *State, Width, Height, true);
		Jazz2::FPlayPicture Picture(World, Tests::ReadArt(Game), &Panel);
		Picture.FitPanel({.Rows = FaceColumn != 0 ? PanelRows : 0, .FaceColumn = FaceColumn});
		State->Players[0].Gems[0] = 100;
		State->Players[0].MessagesShown[0] = {.Kind = FMessage::Coins, .Time = 0x100, .Number = 1};
		int32 LastFace = Width;
		for (int32 Time = 2 * FMessage::LifeArrives; Time > FMessage::LifeEnds; --Time)
		{
			CAPTURE(Width, FaceColumn, Time);
			State->Players[0].MessagesShown[1] = {.Kind = FMessage::Life, .Time = Time, .Number = 10};
			Picture.Step(*State, {});
			int32 LowestWord = 0;
			int32 HighestSign = 2 * Height;
			int32 HighestGem = Height;
			int32 Words = 0;
			for (const FFrameItem& Item : Picture.Latest().Items)
			{
				const uint32 Kind = Item.Key >> 12 & 0xf;
				const uint32 Part = Item.Key & 0xff;
				const int32 X = Item.X / Pixel;
				const int32 Top = Item.Y / Pixel + Item.OffsetY;
				if (Item.Layer != Layers - 1 || Item.Key == 0)
				{
					continue;
				}
				if (Kind == FMessage::Coins && Part != Face)
				{
					HighestGem = std::min(HighestGem, Top);
				}
				else if (Kind == FMessage::Life && Part < OneMore)
				{
					++Words;
					LowestWord = std::max(LowestWord, Top + Item.Source.Height);
				}
				else if (Kind == FMessage::Life && Part == Face)
				{
					CHECK((X > FaceColumn && X <= LastFace));
					LastFace = X;
				}
				else if (Kind == FMessage::Life && Time <= FMessage::LifeArrives)
				{
					CHECK((X + Item.OffsetX >= FaceColumn + 30 && X + Item.OffsetX < FaceColumn + 60));
					HighestSign = std::min(HighestSign, Top);
				}
			}
			CHECK(Words == 9);
			if (FaceColumn != 0 && Time <= FMessage::LifeArrives)
			{
				CHECK(LowestWord <= HighestSign);
			}
			if (Time < 0x58 && Time >= 0x20)
			{
				CHECK(LowestWord <= HighestGem);
			}
		}
		CHECK(LastFace < FaceColumn + Width / 50);
	}
}

TEST_CASE("Seen from nearby the second game's level goes on beside the first one's panel, with its words above", "[Jazz1][Jazz2][Hud][Camera]")
{
	CARROTUS_REQUIRE_EDITION(FirstFolder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	Tests::FMadeUpHost Host;
	Lend(Host);
	Host.Chosen.Display.SecondHud = EHud::FirstGame;
	const Tests::FShellRun Usual = OpenSecondLevel(Host);
	const FBox Panel = Usual.Game->Latest().Layers.back().Window;
	Host.Chosen.Display.SecondCamera = ELike::FirstGame;
	const Tests::FShellRun Run = OpenSecondLevel(Host);
	REQUIRE(HasPanel(Run));
	const FFrame& Frame = Run.Game->Latest();
	constexpr FPixelScale Large{7, 7};
	constexpr int32 Rows = 206;
	CHECK(Run.Game->Scale() == Large);
	CHECK(Frame.Height == Rows);
	CHECK(Frame.Views[0].Window.Height == Rows);
	// The panel lies where it does with the usual camera, and the signs end at its upper edge.
	const FFrameLayer& Shown = Frame.Layers.back();
	CHECK(Shown.Scale == Usual.Game->Latest().Layers.back().Scale);
	const auto OnDisplay = [](const FBox& Box, const Tests::FShellRun& Of)
	{
		const FFrame& Its = Of.Game->Latest();
		const FPixelScale Scale = Of.Game->Scale();
		return FBox{Box.X - (Its.Width * Scale.X - Area.Width) / 2, Box.Y - (Its.Height * Scale.Y - Area.Height) / 2, Box.Width, Box.Height};
	};
	CHECK(OnDisplay(Shown.Window, Run) == OnDisplay(Panel, Usual));
	const FFrameLayer& Signs = Frame.Layers[Layers - 1];
	CHECK(Signs.Scale == Usual.Game->Scale());
	CHECK(OnDisplay(Signs.Window, Run) == FBox{0, 0, Area.Width, OnDisplay(Panel, Usual).Y});
	CHECK(SignsOnScreen(Run) == 0);
}

TEST_CASE("With the first game's panel the second greets as that game does", "[Jazz1][Jazz2][Hud]")
{
	CARROTUS_REQUIRE_EDITION(FirstFolder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	Tests::FMadeUpHost Host;
	Lend(Host);
	CHECK(SignsOnScreen(OpenSecondLevel(Host, 140)) > SignsOnScreen(OpenSecondLevel(Host)) + 5);

	Host.Chosen.Display.SecondHud = EHud::FirstGame;
	// The white of the way there lies over the first steps.
	Tests::FShellRun Run = OpenSecondLevel(Host, 26);
	const auto LettersAt = [&Run](int32 Y)
	{
		const FFrame& Frame = Run.Game->Latest();
		return std::ranges::count_if(Frame.Items, [&](const FFrameItem& Item) { return Item.Layer == Layers + 1 && Item.Y == Y * Frame.PartsOfPixel; });
	};
	CHECK(LettersAt(0x53) == 8);
	CHECK(SignsOnScreen(Run) == 0);
	const FFrameLayer& Words = Run.Game->Latest().Layers.back();
	const FFrameLayer& Panel = Run.Game->Latest().Layers[Layers];
	CHECK((Words.Scale == Panel.Scale && Words.Window.Width == Panel.Window.Width && Words.Window.Y + Words.Window.Height == Panel.Window.Y));
	// They stand still for a second and are out of sight within another.
	Run.Step(14);
	CHECK(LettersAt(0x53) == 8);
	Run.Step(100);
	CHECK(Run.Game->Latest().Layers.size() == Layers + 1);
	CHECK(SignsOnScreen(Run) == 0);
}

TEST_CASE("The first game's panel is for who plays the second alone, and never for its recordings", "[Jazz1][Jazz2][Hud]")
{
	CARROTUS_REQUIRE_EDITION(FirstFolder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	Tests::FMadeUpHost Host;
	Host.Chosen.Display.SecondHud = EHud::FirstGame;
	CHECK_FALSE(HasPanel(OpenSecondLevel(Host)));
	Lend(Host);
	Tests::FShellRun Run = Tests::OpenJazz2(Host, Jazz2::FStartAt{});
	REQUIRE(Tests::WaitFor(Run, [&] { return Tests::ShowsLevel(Run); }, 3000));
	Run.Step(100);
	CHECK_FALSE(HasPanel(Run));
}
