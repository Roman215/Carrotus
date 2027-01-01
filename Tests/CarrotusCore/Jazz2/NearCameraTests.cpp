#include "Jazz2/Shell/SavedLevel.h"
#include "Support/Jazz2Game.h"
#include "Support/Jazz2Shell.h"

#include <algorithm>
#include <catch_amalgamated.hpp>
#include <memory>
#include <tuple>

using namespace Carrotus;

namespace
{
	constexpr FDisplaySize Area{2560, 1440};
	constexpr int32 Pixel = 0x10000;
	constexpr int32 InView = Jazz2::LayerCount + 1;
	constexpr int32 Screen = Jazz2::LayerCount + 2;
	constexpr FPixelScale NearScale{7, 7};
	constexpr FPixelScale UsualScale{3, 3};

	Tests::FShellRun OpenLevel(Tests::FMadeUpHost& Host, ELike Camera, int32 Steps, FDisplaySize Size = Area)
	{
		Host.Chosen.Display.SecondCamera = Camera;
		Tests::FShellRun Run = Tests::OpenJazz2(Host, Jazz2::FStartAt{.Level = "castle1.j2l"}, Size);
		Tests::EnterLevel(Run);
		Run.Step(Steps);
		return Run;
	}

	/** What stands on the screen, and where in its own pixels. */
	std::vector<std::tuple<uint32, int32, int32, int32>> SignsOf(const Tests::FShellRun& Run)
	{
		std::vector<std::tuple<uint32, int32, int32, int32>> Signs;
		for (const FFrameItem& Item : Run.Game->Latest().Items)
		{
			if (Item.Layer == Screen)
			{
				Signs.emplace_back(Item.Key, Item.X, Item.Y, Item.Image);
			}
		}
		return Signs;
	}

	/** A level of its own, seen from nearer in the middle of a display. */
	struct FNearLevel
	{
		FNearLevel(int32 Width, int32 Height, int32 Players = 1)
			: World(Tests::LoadLevel(Game, "castle1", Players > 1 ? Jazz2::EGameMode::Cooperative : Jazz2::EGameMode::Single, 1, Players)), Picture(World, Tests::ReadArt(Game))
		{
			const std::array Entrants{Jazz2::FEntrant{}, Jazz2::FEntrant{.Character = Jazz2::Character::Spaz}, Jazz2::FEntrant{}, Jazz2::FEntrant{}};
			Jazz2::BeginLevel(World, *State, std::span(Entrants).first(static_cast<std::size_t>(Players)));
			Jazz2::FitViews(World, *State, Width, Height, true);
			Signs = {NearScale, UsualScale, {4, 5, World.ScreenWidth * NearScale.X - 9, World.ScreenHeight * NearScale.Y - 11}};
			Picture.FitSigns(Signs);
		}

		Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
		Jazz2::FPlayWorld World;
		std::unique_ptr<Jazz2::FPlayState> State = std::make_unique<Jazz2::FPlayState>();
		Jazz2::FPlayPicture Picture;
		Jazz2::FSignsFit Signs;
	};
}

TEST_CASE("The first game's camera shows a level from nearer, and what stands on the screen as ever", "[Jazz2][Shell][Camera]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	constexpr int32 LettersAreThere = 160;
	for (const int32 Steps : {LettersAreThere, 500})
	{
		CAPTURE(Steps);
		Tests::FMadeUpHost UsualHost;
		const Tests::FShellRun Usual = OpenLevel(UsualHost, ELike::SecondGame, Steps);
		CHECK(Usual.Game->Scale() == UsualScale);
		CHECK_FALSE(Usual.Game->Latest().Layers[Screen].HasOwnScale());
		Tests::FMadeUpHost Host;
		const Tests::FShellRun Run = OpenLevel(Host, ELike::FirstGame, Steps);
		CHECK(Run.Game->Scale() == NearScale);
		const FFrame& Frame = Run.Game->Latest();
		CHECK((Frame.Width == 366 && Frame.Height == 206));
		CHECK(Frame.Layers[Screen].Scale == UsualScale);
		CHECK(Frame.Layers[Screen].Window == FBox{1, 1, Area.Width, Area.Height});
		CHECK(SignsOf(Run).size() > 7);
		const bool bSameSigns = SignsOf(Run) == SignsOf(Usual);
		CHECK(bSameSigns);
	}
}

TEST_CASE("The second game's camera changes at once, in a pause too, and never for a recording", "[Jazz2][Shell][Camera]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	Tests::FMadeUpHost Host;
	Tests::FShellRun Run = OpenLevel(Host, ELike::SecondGame, 100);
	const auto Rows = [&Run] { return Run.Game->Latest().Height; };
	CHECK(Rows() == 480);
	Host.Chosen.Display.SecondCamera = ELike::FirstGame;
	Run.Step();
	CHECK(Rows() == 206);
	CHECK(Run.Game->Previous() == nullptr);
	Run.Step();
	CHECK(Run.Game->Previous() != nullptr);

	// The menu in play stands where it does with the usual camera.
	Run.Tap("Escape", 40);
	CHECK(Rows() == 206);
	const FFrame& Paused = Run.Game->Latest();
	const auto Pane = std::ranges::find(Paused.Items, EFrameItem::Pane, &FFrameItem::Kind);
	REQUIRE(Pane != Paused.Items.end());
	CHECK((Pane->X / Pixel == 854 / 2 - 80 && Pane->Y / Pixel == 480 / 2 - 85));
	CHECK(Paused.Layers[Pane->Layer].Scale == UsualScale);
	Host.Chosen.Display.SecondCamera = ELike::SecondGame;
	Run.Step();
	CHECK(Rows() == 480);
	const auto Usual = std::ranges::find(Run.Game->Latest().Items, EFrameItem::Pane, &FFrameItem::Kind);
	REQUIRE(Usual != Run.Game->Latest().Items.end());
	CHECK((Usual->X / Pixel == 854 / 2 - 80 && Usual->Y / Pixel == 480 / 2 - 85));

	Host.Chosen.Display.SecondCamera = ELike::FirstGame;
	Tests::FShellRun Recorded = Tests::OpenJazz2(Host, Jazz2::FStartAt{}, Area);
	REQUIRE(Tests::WaitFor(Recorded, [&] { return Tests::ShowsLevel(Recorded); }, 3000));
	Recorded.Step(20);
	CHECK(Recorded.Game->Latest().Height == 480);
	CHECK(Recorded.Game->Scale() == UsualScale);
}

TEST_CASE("From nearby a coin flies from where it was, and a player in the dark stays there", "[Jazz2][Camera]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	FNearLevel Near(366, 206);
	Jazz2::FPlayer& P = Near.State->Players[0];
	constexpr int32 CoinX = 100, CoinY = 50;
	P.MessagesShown[0] = {.Kind = Jazz2::FMessage::Coins, .Time = 0, .Number = 0, .X = CoinX * Pixel, .Y = CoinY * Pixel};
	Near.Picture.Step(*Near.State, {});
	const auto Coin = std::ranges::find_if(Near.Picture.Latest().Items, [](const FFrameItem& Item) { return Item.Layer == Screen && (Item.Key & 0xff) == 0xff && Item.Key >> 28 == 8; });
	REQUIRE(Coin != Near.Picture.Latest().Items.end());
	const FFrameLayer& Signs = Near.Picture.Latest().Layers[Screen];
	CHECK(std::abs(Signs.Window.X + Coin->X / Pixel * UsualScale.X - CoinX * NearScale.X) <= UsualScale.X);
	CHECK(std::abs(Signs.Window.Y + Coin->Y / Pixel * UsualScale.Y - CoinY * NearScale.Y) <= UsualScale.Y);

	P.DeathShown = 100;
	Near.Picture.Step(*Near.State, {});
	const FFrame& Dark = Near.Picture.Latest();
	const auto Hidden = std::ranges::find_if(Dark.Items, [](const FFrameItem& Item) { return Item.Layer == Screen && Item.Kind == EFrameItem::Fill; });
	const auto Player = std::ranges::find_if(Dark.Items, [](const FFrameItem& Item) { return Item.Layer == InView; });
	REQUIRE((Hidden != Dark.Items.end() && Player != Dark.Items.end()));
	CHECK(Hidden < Player);
	CHECK((Hidden->Source.Width * UsualScale.X >= Near.Signs.Seen.Width && Hidden->Source.Height * UsualScale.Y >= Near.Signs.Seen.Height));
	CHECK((Player->X == P.X - P.CameraX && Player->Y == P.Y - P.CameraY));
	CHECK_FALSE(Dark.Layers[InView].HasOwnScale());
}

TEST_CASE("Letters go out of sight as late from nearby as from far away", "[Jazz2][Camera]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const auto StepsOfCoin = [](int32 Width, int32 SignWidth)
	{
		FNearLevel Near(Width, 206);
		Near.World.SignWidth = SignWidth;
		auto Output = std::make_unique<Jazz2::FPlayOutput>();
		const std::array Keys{Jazz2::FPlayerInput{}};
		Near.State->Players[0].Messages[0] = {.Kind = Jazz2::FMessage::Coins, .Time = 0x7f0, .Number = 0};
		int32 Steps = 0;
		for (; Near.State->Players[0].Messages[0].Kind == Jazz2::FMessage::Coins && Steps < 1000; ++Steps)
		{
			Jazz2::StepGame(Near.World, *Near.State, *Output, Keys);
		}
		return Steps;
	};
	CHECK(StepsOfCoin(366, 854) == StepsOfCoin(854, 854));
	CHECK(StepsOfCoin(366, 366) < StepsOfCoin(366, 854));
}

TEST_CASE("From nearby each of several players has their signs in their own view, with a bar between them", "[Jazz2][Party][Camera]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const auto [Width, Height, Players] = GENERATE(std::tuple{800, 206, 2}, std::tuple{300, 400, 2}, std::tuple{900, 206, 3}, std::tuple{400, 300, 3}, std::tuple{400, 300, 4});
	CAPTURE(Width, Height, Players);
	FNearLevel Near(Width, Height, Players);
	Near.State->Steps = 100;
	Near.Picture.Step(*Near.State, {});
	const FFrame& Frame = Near.Picture.Latest();
	constexpr std::size_t OfView = Screen + 1;
	REQUIRE(Frame.Layers.size() == OfView * static_cast<std::size_t>(Players) + 1);
	const FBox& Seen = Near.Signs.Seen;
	for (int32 Player = 0; Player < Players; ++Player)
	{
		CAPTURE(Player);
		const std::size_t First = OfView * static_cast<std::size_t>(Player);
		const FBox& View = Frame.Layers[First + InView].Window;
		const FBox& Signs = Frame.Layers[First + Screen].Window;
		CHECK(Signs == Common(Seen, {View.X * NearScale.X, View.Y * NearScale.Y, View.Width * NearScale.X, View.Height * NearScale.Y}));
		CHECK(std::ranges::count(Frame.Items, static_cast<uint8>(First + Screen), &FFrameItem::Layer) > 2);
	}
	// Each bar covers the line between two views.
	const std::size_t Whole = Frame.Layers.size() - 1;
	CHECK(Frame.Layers[Whole].Window == Seen);
	const Jazz2::FPlayWorld& World = Near.World;
	const int32 EndX = World.ViewWidth * NearScale.X - Seen.X, EndY = World.ViewHeight * NearScale.Y - Seen.Y;
	const auto Covers = [&](int32 X, int32 Y)
	{
		return std::ranges::any_of(Frame.Items, [&](const FFrameItem& Item)
			{
				const auto Has = [](int32 From, int32 Size, int32 Scale, int32 Place) { return From * Scale <= Place && Place < (From + Size) * Scale; };
				return Item.Layer == Whole && Item.Kind == EFrameItem::Fill && Has(Item.OffsetX, Item.Source.Width, UsualScale.X, X) && Has(Item.OffsetY, Item.Source.Height, UsualScale.Y, Y);
			});
	};
	CHECK((World.Views().Across == 1 || (Covers(EndX, 0) && Covers(EndX - 1, 0))));
	CHECK((World.Views().Down == 1 || Covers(0, EndY)));
	if (Players == 3 && World.Views().Down == 2)
	{
		CHECK((Covers(EndX, EndY) && Covers(Seen.Width - 1, Seen.Height - 1)));
	}
}

TEST_CASE("A game that is saved from nearby keeps a picture of the level without its signs", "[Jazz2][Shell][Camera]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	Tests::FMadeUpHost Host;
	Tests::FShellRun Run = OpenLevel(Host, ELike::FirstGame, 500);
	Run.Tap("F6", 20);
	Run.Tap("Enter");
	Run.Type("Near");
	Run.Step(3);
	const FFrame Level = Run.Game->Latest();
	Run.Tap("Enter", 5);
	REQUIRE(Host.Files.contains("SAVEGAME.000"));
	const TResult<Jazz2::FSavedLevel> Saved = Jazz2::ReadSavedLevel(Host.Files.find("SAVEGAME.000")->second);
	REQUIRE((Saved && Saved.Value().HasPicture()));
	// The number of hearts would be white on the upper right.
	const std::vector<uint8>& Shades = Saved.Value().Picture;
	constexpr uint8 Black = 15;
	CHECK(std::ranges::count(Shades, Black) < static_cast<std::ptrdiff_t>(Shades.size() / 2));
	CHECK_FALSE(Run.Game->Failure());
}
