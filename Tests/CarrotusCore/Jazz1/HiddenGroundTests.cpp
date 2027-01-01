#include "Jazz1/Picture/HiddenGround.h"
#include "Jazz1/Picture/PlayPicture.h"
#include "Presentation/FrameLayout.h"
#include "Presentation/FrameRaster.h"
#include "Support/Jazz1Game.h"
#include "Support/PlayedKeys.h"

#include <algorithm>
#include <catch_amalgamated.hpp>
#include <memory>

using namespace Carrotus;
using namespace Carrotus::Jazz1;

namespace
{
	constexpr uint8 Nothing = 0;
	constexpr uint8 Stone = 1;
	constexpr uint8 Writing = 2;
	constexpr uint8 Floor = 3;
	constexpr uint8 Edge = 4;
	constexpr std::size_t BlockArea = std::size_t{FBlocks::Size} * FBlocks::Size;

	std::size_t PlaceAt(int32 TileX, int32 TileY)
	{
		return static_cast<std::size_t>(TileX * LevelRows + TileY);
	}

	/** Nothing at all but blocks to build with: sky, a solid one, one that is only half there, another solid one, and one that is half solid. */
	struct FMadeUpLevel
	{
		FMadeUpLevel() : Level(std::make_unique<FLevel>())
		{
			Blocks.Pixels.assign(FBlocks::Count * BlockArea, FBlocks::SkyPixel);
			std::fill_n(Blocks.Pixels.begin() + Stone * BlockArea, BlockArea, uint8{5});
			std::fill_n(Blocks.Pixels.begin() + Writing * BlockArea, BlockArea / 2, uint8{6});
			std::fill_n(Blocks.Pixels.begin() + Floor * BlockArea, BlockArea, uint8{7});
			std::fill_n(Blocks.Pixels.begin() + Edge * BlockArea, BlockArea / 2, uint8{8});
			Level->Masks[Stone].fill(0xff);
			Level->Masks[Floor].fill(0xff);
			std::fill_n(Level->Masks[Edge].begin(), Level->Masks[Edge].size() / 2, uint8{0xff});
		}

		void Build(int32 TileX, int32 TileY, int32 Width, int32 Height, uint8 Block)
		{
			for (int32 X = TileX; X < TileX + Width; ++X)
			{
				std::fill_n(Level->Grid.begin() + static_cast<std::ptrdiff_t>(PlaceAt(X, TileY)), Height, uint16{Block});
			}
		}

		std::unique_ptr<FLevel> Level;
		FBlocks Blocks;
	};

	struct FPlayedLevel
	{
		FPlayedLevel(const Tests::FJazz1Game& Game, int32 WorldNumber, int32 Number)
			: World(LoadPlayWorld(Game.Folder, Game.Tables, WorldNumber, Number).Value())
			, Art(LoadPlayArt(Game.Folder, World).Value())
			, Hidden(World.Level, Art.Blocks)
		{
		}

		std::ptrdiff_t CoveredCount() const
		{
			std::ptrdiff_t Count = 0;
			for (std::size_t Place = 0; Place < World.Level.Grid.size(); ++Place)
			{
				Count += Hidden.Covered(Place) ? 1 : 0;
			}
			return Count;
		}

		bool IsSky(uint16 Word) const
		{
			const std::span<const uint8> Pixels = Art.Blocks.Block(Word & Tile::BlockMask);
			return std::ranges::all_of(Pixels, [](uint8 Pixel) { return Pixel == FBlocks::SkyPixel; });
		}

		uint16 ShownAt(int32 TileX, int32 TileY) const
		{
			const std::size_t Place = PlaceAt(TileX, TileY);
			return Hidden.Shown(Place, World.Level.Grid[Place]);
		}

		FPlayWorld World;
		FPlayArt Art;
		FHiddenGround Hidden;
	};
}

TEST_CASE("Behind the walls of a room there is more wall, and what was left there is gone", "[Jazz1]")
{
	FMadeUpLevel Made;
	Made.Build(10, 10, 60, 30, Stone);
	Made.Build(18, 15, 44, 20, Nothing);
	Made.Build(90, 40, 3, 3, Writing);
	Made.Level->StartColumn = 20 * 8;
	Made.Level->StartY = 20 * 32;
	const FHiddenGround Hidden(*Made.Level, Made.Blocks);
	for (int32 TileX = 0; TileX < LevelColumns; ++TileX)
	{
		for (int32 TileY = 0; TileY < LevelRows; ++TileY)
		{
			const std::size_t Place = PlaceAt(TileX, TileY);
			const bool bInRoom = TileX >= 18 && TileX < 62 && TileY >= 15 && TileY < 35;
			CAPTURE(TileX, TileY);
			REQUIRE(Hidden.Shown(Place, Made.Level->Grid[Place]) == (bInRoom ? Nothing : Stone));
		}
	}
	CHECK(Hidden.Below(100, 0) == Stone);
}

TEST_CASE("Floors and edges of a cave that nobody sees go with it, and those of a room stay", "[Jazz1]")
{
	FMadeUpLevel Made;
	Made.Build(0, 0, LevelColumns, LevelRows, Stone);
	Made.Build(18, 15, 44, 20, Nothing);
	Made.Build(18, 35, 44, 1, Floor);
	Made.Build(61, 15, 1, 20, Edge);
	// The original's view just comes to its first two columns.
	Made.Build(66, 20, 40, 8, Nothing);
	Made.Build(66, 28, 40, 1, Floor);
	Made.Build(65, 20, 1, 8, Edge);
	Made.Level->StartColumn = 20 * 8;
	Made.Level->StartY = 20 * 32;
	const FHiddenGround Hidden(*Made.Level, Made.Blocks);
	for (int32 TileX = 0; TileX < LevelColumns; ++TileX)
	{
		for (int32 TileY = 0; TileY < LevelRows; ++TileY)
		{
			const std::size_t Place = PlaceAt(TileX, TileY);
			CAPTURE(TileX, TileY);
			REQUIRE(Hidden.Shown(Place, Made.Level->Grid[Place]) == (TileX < 62 ? Made.Level->Grid[Place] : uint16{Stone}));
		}
	}
}

TEST_CASE("An open sky stays one, however far it goes", "[Jazz1]")
{
	FMadeUpLevel Made;
	Made.Build(0, 60, 200, 4, Stone);
	Made.Build(40, 30, 6, 1, Stone);
	Made.Level->StartColumn = 20 * 8;
	Made.Level->StartY = 57 * 32;
	const FHiddenGround Hidden(*Made.Level, Made.Blocks);
	for (std::size_t Place = 0; Place < Made.Level->Grid.size(); ++Place)
	{
		REQUIRE_FALSE(Hidden.Covered(Place));
	}
	CHECK(Hidden.Below(100, 0) == Stone);
	CHECK(Hidden.Below(100, 20) == Stone);
	CHECK(Hidden.Below(230, 0) == Nothing);
}

TEST_CASE("Where the levels end in nothing behind their walls, the walls go on", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	struct FExpected
	{
		int32 World;
		int32 Number;
		bool bGoesOn;
	};
	for (const FExpected& Expected : {FExpected{2, 1, true}, FExpected{12, 2, true}, FExpected{22, 0, true}, FExpected{38, 0, true}, FExpected{39, 0, true},
			 FExpected{0, 0, false}, FExpected{4, 0, false}, FExpected{9, 0, false}, FExpected{34, 2, false}})
	{
		CAPTURE(Expected.World, Expected.Number);
		const FPlayedLevel Played(Game, Expected.World, Expected.Number);
		CHECK((Played.CoveredCount() > 5000) == Expected.bGoesOn);
		CHECK((Played.CoveredCount() == 0) != Expected.bGoesOn);
	}
}

TEST_CASE("What a level's makers wrote where nobody would see it stays unseen", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	const auto CountBuilt = [](const FPlayedLevel& Played, const FBox& Tiles) {
		int32 Built = 0;
		int32 Seen = 0;
		for (int32 TileX = Tiles.X; TileX < Tiles.X + Tiles.Width; ++TileX)
		{
			for (int32 TileY = Tiles.Y; TileY < Tiles.Y + Tiles.Height; ++TileY)
			{
				const uint16 Word = Played.World.Level.Grid[PlaceAt(TileX, TileY)];
				Built += Played.IsSky(Word) ? 0 : 1;
				Seen += !Played.IsSky(Word) && Played.ShownAt(TileX, TileY) == Word ? 1 : 0;
			}
		}
		return std::pair(Built, Seen);
	};
	const auto [InSky, SeenInSky] = CountBuilt(FPlayedLevel(Game, 33, 0), {135, 48, 50, 8});
	CHECK(InSky > 50);
	CHECK(SeenInSky == 0);
	const auto [InWall, SeenInWall] = CountBuilt(FPlayedLevel(Game, 39, 0), {38, 0, 20, LevelRows});
	CHECK(InWall > 400);
	CHECK(SeenInWall == 0);
}

TEST_CASE("The original's view shows hardly any of what is hidden from a wider one", "[Jazz1]")
{
	constexpr int32 MostTiles = 20;
	const EEdition Edition = GENERATE(EEdition::Jazz1, EEdition::HolidayHare95);
	CARROTUS_REQUIRE_EDITION(Folder, Edition);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(Edition);
	const auto State = std::make_unique<FPlayState>();
	const auto Output = std::make_unique<FPlayOutput>();
	for (int32 WorldNumber = 0; WorldNumber <= 52; ++WorldNumber)
	{
		for (int32 Number = 0; LoadPlayWorld(Game.Folder, Game.Tables, WorldNumber, Number); ++Number)
		{
			CAPTURE(WorldNumber, Number);
			const FPlayedLevel Played(Game, WorldNumber, Number);
			std::vector<bool> Seen(Played.World.Level.Grid.size());
			StartGame(*State, EDifficulty::Medium, Game.Tables.BlastAnimation);
			StartLevel(Played.World, *State);
			for (const uint16 Keys : Tests::PlayedKeys(static_cast<uint32>(WorldNumber * 4 + Number + 1), 1500))
			{
				StepPlay(Played.World, *State, {Keys}, *Output);
				if (IsPlayOver(*State))
				{
					break;
				}
				for (int32 TileX = State->Camera.X / 32; TileX <= (State->Camera.X + PictureWidth - 1) / 32; ++TileX)
				{
					for (int32 TileY = std::max<int32>(State->Camera.Y, 0) / 32; TileY <= (State->Camera.Y + PlayHeight - 1) / 32; ++TileY)
					{
						const std::size_t Place = PlaceAt(TileX, TileY);
						Seen[Place] = Seen[Place] || Played.Hidden.Covered(Place);
					}
				}
			}
			CHECK(std::ranges::count(Seen, true) <= MostTiles);
		}
	}
}

TEST_CASE("A wider view has the odd sky of a level with water only where the original's has it", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	const auto State = std::make_unique<FPlayState>();
	const auto StripsAt = [&](int32 Number, FPoint Start) {
		FPlayedLevel Played(Game, 38, Number);
		Played.World.Level.StartColumn = static_cast<int16>(Start.X / PixelsPerColumn);
		Played.World.Level.StartY = Start.Y;
		Played.World.SetView(712, PlayHeight, true, PictureHeight - PlayHeight);
		StartGame(*State, EDifficulty::Medium, Game.Tables.BlastAnimation);
		StartLevel(Played.World, *State);
		const auto Output = std::make_unique<FPlayOutput>();
		const auto Picture = std::make_unique<FPlayPicture>(Played.World, Played.Art);
		Picture->SetFit(FPartyFit::Alone({{{}, 712, PictureHeight}, {}, {0, 0, 712, PictureHeight}}));
		Picture->Begin(*State);
		StepPlay(Played.World, *State, {0}, *Output);
		Picture->Step(*State, *Output);
		return std::ranges::count_if(Picture->Latest().Items, [](const FFrameItem& Item) { return Item.Kind == EFrameItem::Strip; });
	};
	const FPlayedLevel Usual(Game, 38, 0);
	const FPoint Inside{static_cast<int16>(Usual.World.Level.StartColumn * PixelsPerColumn), Usual.World.Level.StartY};
	const FPoint Outside{26 * 32, Inside.Y};
	CHECK(StripsAt(0, Inside) == 0);
	CHECK(StripsAt(0, Outside) == 1);
}

TEST_CASE("A level that falls apart does so beside the panel too", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	constexpr int32 Width = 712;
	constexpr int32 PanelLeft = (Width - PictureWidth) / 2;
	constexpr uint8 Black = 0x1f;
	FPlayedLevel Played(Game, 0, 0);
	Played.World.SetView(Width, PlayHeight, true, PictureHeight - PlayHeight);
	const auto State = std::make_unique<FPlayState>();
	const auto Output = std::make_unique<FPlayOutput>();
	StartGame(*State, EDifficulty::Medium, Game.Tables.BlastAnimation);
	StartLevel(Played.World, *State);
	const auto Picture = std::make_unique<FPlayPicture>(Played.World, Played.Art);
	Picture->SetFit(FPartyFit::Alone({{{}, Width, PictureHeight}, {}, {0, 0, Width, PictureHeight}}));
	Picture->Begin(*State);
	constexpr int32 UntilLit = 100;
	for (int32 Step = 0; Step < UntilLit; ++Step)
	{
		StepPlay(Played.World, *State, {0}, *Output);
		Picture->Step(*State, *Output);
	}
	const std::vector<uint8> Fallen(static_cast<std::size_t>(PictureWidth) * PictureHeight, Black);
	Picture->Cover({Fallen, {0, 0, PictureWidth, PlayHeight}, {}, true});
	FFrameLayout Layout;
	FColourRaster Seen;
	Layout.LayOut(Picture->Latest(), nullptr, 1.0, Picture->Sheet(), {});
	DrawFrame(Layout, Picture->Latest(), Picture->Sheet(), {}, Seen);
	int32 Beside = 0;
	int32 OnPanel = 0;
	for (int32 Y = 0; Y < PictureHeight; ++Y)
	{
		for (int32 X = 0; X < Width; ++X)
		{
			const bool bLit = Seen.Pixels[static_cast<std::size_t>(Y * Width + X)] != FColour{};
			const bool bOnPanel = Y >= PlayHeight && X >= PanelLeft && X < PanelLeft + PictureWidth;
			(bOnPanel ? OnPanel : Beside) += bLit ? 1 : 0;
		}
	}
	CHECK(Beside == 0);
	CHECK(OnPanel > 1000);
}

TEST_CASE("The level that is seen beside the panel changes nothing above it", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	constexpr int32 Width = 712;
	constexpr int32 PanelLeft = (Width - PictureWidth) / 2;
	constexpr int32 PanelRight = PanelLeft + PictureWidth;
	const auto Play = [&](int32 WorldNumber, int32 Number, int32 Below) {
		FPlayedLevel Played(Game, WorldNumber, Number);
		Played.World.SetView(Width, PlayHeight, false, Below);
		const auto State = std::make_unique<FPlayState>();
		const auto Output = std::make_unique<FPlayOutput>();
		StartGame(*State, EDifficulty::Medium, Game.Tables.BlastAnimation);
		StartLevel(Played.World, *State);
		const auto Picture = std::make_unique<FPlayPicture>(Played.World, Played.Art);
		Picture->SetFit(FPartyFit::Alone({{{}, Width, PictureHeight}, {}, {0, 0, Width, PictureHeight}}));
		Picture->Begin(*State);
		std::vector<FColourRaster> Seen;
		FFrameLayout Layout;
		int32 Steps = 0;
		for (const uint16 Keys : Tests::PlayedKeys(7, 400))
		{
			StepPlay(Played.World, *State, {Keys}, *Output);
			if (IsPlayOver(*State))
			{
				break;
			}
			Picture->Step(*State, *Output);
			if (++Steps % 40 == 0)
			{
				Layout.LayOut(Picture->Latest(), Picture->Previous(), 1.0, Picture->Sheet(), {});
				DrawFrame(Layout, Picture->Latest(), Picture->Sheet(), {}, Seen.emplace_back());
			}
		}
		return Seen;
	};
	// Skies of many colours, water and depths, and the backgrounds that move with the view.
	for (const auto& [WorldNumber, Number] : {std::pair{0, 0}, std::pair{4, 0}, std::pair{12, 0}, std::pair{34, 0}, std::pair{2, 2}, std::pair{38, 0}, std::pair{1, 0},
			 std::pair{5, 0}, std::pair{3, 0}})
	{
		CAPTURE(WorldNumber, Number);
		const std::vector<FColourRaster> Without = Play(WorldNumber, Number, 0);
		const std::vector<FColourRaster> With = Play(WorldNumber, Number, PictureHeight - PlayHeight);
		REQUIRE(Without.size() == With.size());
		REQUIRE_FALSE(With.empty());
		int32 Lit = 0;
		for (std::size_t Shot = 0; Shot < With.size(); ++Shot)
		{
			CAPTURE(Shot);
			int32 Other = 0;
			for (int32 Y = 0; Y < PictureHeight; ++Y)
			{
				for (int32 X = 0; X < Width; ++X)
				{
					const std::size_t At = static_cast<std::size_t>(Y * Width + X);
					const bool bBeside = Y >= PlayHeight && (X < PanelLeft || X >= PanelRight);
					Other += !bBeside && Without[Shot].Pixels[At] != With[Shot].Pixels[At] ? 1 : 0;
					Lit += bBeside && With[Shot].Pixels[At] != FColour{} ? 1 : 0;
				}
			}
			CHECK(Other == 0);
		}
		CHECK(Lit > 1000);
	}
}
