#include "Jazz1/Picture/PictureContext.h"
#include "Jazz1/Picture/PlayPicture.h"
#include "Presentation/FrameLayout.h"
#include "Presentation/FrameRaster.h"
#include "Support/GuestVisit.h"
#include "Support/PlayedKeys.h"

#include <algorithm>
#include <cmath>
#include <set>

using namespace Carrotus;
using namespace Carrotus::Jazz1;

namespace
{
	/** The events that mean the block they stand on is in front of what moves. */
	constexpr uint8 Flickering = 0x7b;
	constexpr uint8 Whole = 0x7c;
	constexpr uint8 WithSky = 0x7d;

	constexpr double Times[] = {0.25, 0.5, 0.75, 1.0};

	constexpr int32 FarAway = 100000;

	/** A level that is played and drawn, and what of it is hidden by blocks in front. */
	struct FCoveredLevel
	{
		FCoveredLevel(const Tests::FJazz1Game& Game, int32 World, int32 Number, std::shared_ptr<IGuest> Guest)
			: Level(Game, World, Number, std::move(Guest))
			, Art(LoadPlayArt(Game.Folder, Level.World.Value()).Value())
			, Picture(Level.World.Value(), Art)
		{
			Picture.SetGuest(*Level.State, Level.Guest.get());
			Picture.Begin(*Level.State);
		}

		void Step(int32 Keys)
		{
			Level.StepAlone(Keys);
			Picture.Step(*Level.State, *Level.Output);
		}

		bool IsHidden(int32 X, int32 Y) const
		{
			const FPlayState& State = *Level.State;
			if (X < 0 || Y < 0 || X >= LevelColumns * FBlocks::Size || Y >= LevelRows * FBlocks::Size)
			{
				return false;
			}
			const uint16 Word = State.Grid[static_cast<std::size_t>(X / FBlocks::Size * LevelRows + Y / FBlocks::Size)];
			const auto Event = static_cast<uint8>((Word & Tile::EventMask) >> 8);
			if (Event != Flickering && Event != Whole && Event != WithSky)
			{
				return false;
			}
			const FEvent& Two = State.Events[Event];
			const uint8 Block = State.BlockPictures[Event != Flickering ? Word & Tile::BlockMask : State.bOddStep ? Two.A : Two.B];
			const uint8 Pixel = Art.Blocks.Block(Block)[static_cast<std::size_t>(Y % FBlocks::Size * FBlocks::Size + X % FBlocks::Size)];
			return Pixel != (Event == Whole ? 0xff : FBlocks::SkyPixel);
		}

		/** The frame with everything that moves behind the blocks far away. */
		FFrame Empty(FFrame Frame) const
		{
			std::set<uint32> InFront;
			for (const FPicture& Shown : Level.Output->Pictures)
			{
				if ((Shown.Mode & FPicture::InFront) != 0)
				{
					InFront.insert(static_cast<uint32>(Shown.Key));
				}
			}
			for (FFrameItem& Item : Frame.Items)
			{
				Item.OffsetX += Item.Key != 0 && Item.Layer == PlayLayer::InLevel && !InFront.contains(Item.Key) ? FarAway : 0;
			}
			return Frame;
		}

		FRaster Draw(const FFrame& Now, const FFrame& Then, double Time)
		{
			Layout.LayOut(Now, &Then, Time, Picture.Sheet(), {1, 1});
			FRaster Raster{Now.Width, Now.Height, std::vector<uint8>(static_cast<std::size_t>(Now.Width * Now.Height))};
			DrawQuads(Layout.AllQuads(), Picture.Sheet(), Raster);
			return Raster;
		}

		/** Whether the block there has something of its own, which the moon is behind. */
		bool HidesMoon(int32 X, int32 Y) const
		{
			const uint16 Word = Level.State->Grid[static_cast<std::size_t>(X / FBlocks::Size * LevelRows + Y / FBlocks::Size)];
			const std::span<const uint8> Block = Art.Blocks.Block(Level.State->BlockPictures[Word & Tile::BlockMask]);
			return Block[static_cast<std::size_t>(Y % FBlocks::Size * FBlocks::Size + X % FBlocks::Size)] < FBlocks::SkyPixel;
		}

		/** The frame without the moon and the blocks that are drawn over it again. */
		static FFrame Moonless(FFrame Frame)
		{
			const auto Moon = std::ranges::find(Frame.Items, uint8{PlayLayer::InSky}, &FFrameItem::Layer);
			REQUIRE(Moon != Frame.Items.end());
			const auto Index = static_cast<int32>(Moon - Frame.Items.begin());
			for (FFrameItem& Item : Frame.Items)
			{
				Item.OffsetX += Item.CutBy == Index ? FarAway : 0;
			}
			Moon->OffsetX += FarAway;
			return Frame;
		}

		std::pair<int32, int32> CountSeen(double Time)
		{
			return CountOther(Time, [this](const FFrame& Frame) { return Empty(Frame); }, [this](int32 X, int32 Y) { return IsHidden(X, Y); });
		}

		std::pair<int32, int32> CountMoon(double Time)
		{
			return CountOther(Time, Moonless, [this](int32 X, int32 Y) { return HidesMoon(X, Y); });
		}

		/** How many pixels of what is taken away are seen, where a block hides them and elsewhere. */
		template <typename TWithout, typename THides>
		std::pair<int32, int32> CountOther(double Time, TWithout TakeAway, THides Hides)
		{
			const FFrame& Now = Picture.Latest();
			REQUIRE(Picture.Previous() != nullptr);
			const FFrame& Then = *Picture.Previous();
			const FRaster With = Draw(Now, Then, Time);
			const FRaster Without = Draw(TakeAway(Now), TakeAway(Then), Time);
			const FFrameLayer& View = Now.Layers.front();
			const FFrameLayer& Before = Then.Layers.front();
			const auto Corner = [Time](int32 From, int32 To) { return static_cast<int32>(std::lround(From + (To - From) * Time)); };
			const int32 Left = Corner(Before.X, View.X) - View.Window.X;
			const int32 Top = Corner(Before.Y, View.Y) - View.Window.Y;
			std::pair<int32, int32> Seen{};
			for (int32 Y = View.Window.Y; Y < View.Window.Y + View.Window.Height; ++Y)
			{
				for (int32 X = View.Window.X; X < View.Window.X + View.Window.Width; ++X)
				{
					const std::size_t At = static_cast<std::size_t>(Y * Now.Width + X);
					if (With.Numbers[At] != Without.Numbers[At])
					{
						++(Hides(X + Left, Y + Top) ? Seen.first : Seen.second);
					}
				}
			}
			return Seen;
		}

		Tests::FGuestLevel Level;
		FPlayArt Art;
		FPlayPicture Picture;
		FFrameLayout Layout;
	};
}

TEST_CASE("Nothing in a covered room is seen through its wall, not between two steps either", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	constexpr int32 UntilStanding = 60;
	constexpr int32 Steps = 60;
	for (const bool bGuest : {false, true})
	{
		for (const FPoint Tile : {FPoint{13, 2}, FPoint{13, 5}, FPoint{16, 4}})
		{
			CAPTURE(bGuest, Tile.X, Tile.Y);
			FCoveredLevel Room(Game, 0, 0, bGuest ? Tests::OpenAny(EHero::Spaz) : nullptr);
			Room.Level.PutAt({static_cast<int16>(Tile.X * FBlocks::Size), static_cast<int16>(Tile.Y * FBlocks::Size - FBlocks::Size / 2)});
			for (int32 Step = 0; Step < UntilStanding; ++Step)
			{
				Room.Step(0);
			}
			int32 Hidden = 0;
			for (int32 Step = 0; Step < Steps; ++Step)
			{
				Room.Step((Step % 30 < 15 ? PlayKey::Right : PlayKey::Left) | (Step % 10 < 3 ? PlayKey::Fire : 0));
				for (const double Time : Times)
				{
					Hidden += Room.CountSeen(Time).first;
				}
			}
			CHECK(Hidden == 0);
		}
	}
}

TEST_CASE("Whoever is in a covered room is seen through its wall once passages are see-through, and the wall stays as it is around them", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	constexpr int32 UntilStanding = 60;
	const auto IsLaidOver = [](const FFrameItem& Item) { return Item.Ink.Colours == ColoursOfPassages && Item.Ink.Below != 0; };
	for (const FPoint Tile : {FPoint{13, 2}, FPoint{16, 4}})
	{
		CAPTURE(Tile.X, Tile.Y);
		FCoveredLevel Room(Game, 0, 0, nullptr);
		Room.Picture.SeeThroughPassages(true);
		Room.Level.PutAt({static_cast<int16>(Tile.X * FBlocks::Size), static_cast<int16>(Tile.Y * FBlocks::Size - FBlocks::Size / 2)});
		for (int32 Step = 0; Step < UntilStanding; ++Step)
		{
			Room.Step(0);
		}
		const auto Drawn = [&](const FFrame& Frame, const FFrame* Before, double Time) {
			Room.Layout.LayOut(Frame, Before, Time, Room.Picture.Sheet(), {1, 1});
			FColourRaster Raster;
			DrawFrame(Room.Layout, Frame, Room.Picture.Sheet(), {1, 1}, Raster);
			return Raster.Pixels;
		};
		const auto CountOther = [](const std::vector<FColour>& One, const std::vector<FColour>& Other, int32 Least) {
			std::ptrdiff_t Count = 0;
			for (std::size_t Pixel = 0; Pixel < One.size(); ++Pixel)
			{
				Count += std::ranges::equal(One[Pixel], Other[Pixel], [Least](int32 Mine, int32 Its) { return std::abs(Mine - Its) < Least; }) ? 0 : 1;
			}
			return Count;
		};
		const FFrame Then = Room.Empty(*Room.Picture.Previous());
		for (const double Time : Times)
		{
			CHECK(CountOther(Drawn(Room.Picture.Latest(), Room.Picture.Previous(), Time), Drawn(Room.Empty(Room.Picture.Latest()), &Then, Time), 20) > 100);
		}
		// Where nothing is behind the wall it is the same whether it is laid over what moves or not.
		const FFrame Closed = Room.Empty(Room.Picture.Latest());
		FFrame Once = Closed;
		REQUIRE(std::ranges::any_of(Once.Items, IsLaidOver));
		for (FFrameItem& Item : Once.Items)
		{
			Item.OffsetX += IsLaidOver(Item) ? FarAway : 0;
		}
		CHECK(CountOther(Drawn(Closed, nullptr, 1.0), Drawn(Once, nullptr, 1.0), 2) == 0);

		Room.Picture.SeeThroughPassages(false);
		Room.Step(0);
		Room.Step(0);
		CHECK(Room.CountSeen(1.0).first == 0);
	}
}

TEST_CASE("Blocks in front hide what moves behind them wherever the first game is played", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	for (const auto& [World, Number] : {std::pair{0, 0}, std::pair{0, 1}, std::pair{1, 0}, std::pair{2, 0}, std::pair{4, 0}, std::pair{5, 1}, std::pair{8, 0}})
	{
		CAPTURE(World, Number);
		FCoveredLevel Played(Game, World, Number, nullptr);
		int32 Hidden = 0;
		int32 Seen = 0;
		int32 Step = 0;
		for (const uint16 Keys : Tests::PlayedKeys(11, 600))
		{
			Played.Step(Keys);
			if (IsPlayOver(*Played.Level.State))
			{
				break;
			}
			if (++Step % 5 == 0)
			{
				const auto [Behind, Free] = Played.CountSeen(0.5);
				Hidden += Behind;
				Seen += Free;
			}
		}
		CHECK(Hidden == 0);
		CHECK(Seen > 1000);
	}
}

TEST_CASE("The moon stays behind the level while the view goes past it", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	constexpr int32 Steps = 400;
	int32 Seen = 0;
	for (const auto& [World, Number] : {std::pair{0, 0}, std::pair{4, 0}, std::pair{12, 1}})
	{
		CAPTURE(World, Number);
		FCoveredLevel Night(Game, World, Number, nullptr);
		int32 Hidden = 0;
		for (int32 Step = 0; Step < Steps; ++Step)
		{
			Night.Step((Step % 200 < 120 ? PlayKey::Right : PlayKey::Left) | (Step % 50 < 20 ? PlayKey::Jump : 0));
			if (Step % 3 == 2)
			{
				const auto [Behind, Free] = Night.CountMoon(0.25);
				Hidden += Behind;
				Seen += Free;
			}
		}
		CHECK(Hidden == 0);
	}
	CHECK(Seen > 1000);
}
