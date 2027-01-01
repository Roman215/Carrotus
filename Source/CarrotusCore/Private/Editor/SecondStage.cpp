#include "Editor/SecondStage.h"

#include "Editor/ThingSketch.h"
#include "Foundation/AtOnce.h"
#include "Jazz2/Picture/ViewContext.h"
#include "Jazz2/Shell/GameFiles.h"

#include <algorithm>
#include <array>

namespace Carrotus::Editor
{
	namespace
	{
		using Jazz2::FLevelFile;
		using Jazz2::FPlayWorld;

		constexpr int32 Width = 64;
		constexpr int32 Height = 32;
		/** So many tiles beside the player, who is not to be in the picture. */
		constexpr int32 Away = 11;
		constexpr FCell ThingAt{32, 16};
		constexpr int32 ViewWidth = 1024;
		constexpr int32 ViewHeight = 512;
		constexpr uint8 FullLight = 64;
		constexpr uint32 PlayersStart = 29;
		/** A tile that nothing else needs here. */
		constexpr uint16 Ground = 1;

		/** The level with nothing in it but what things are loaded by: one of each, in its first rows. */
		FLevelFile Emptied(FLevelFile Level, const std::vector<FThingKind>& Things)
		{
			for (std::size_t Number = 0; Number < Level.Layers.size(); ++Number)
			{
				Jazz2::FLayer& Layer = Level.Layers[Number];
				Layer.bHasTiles = Number == Jazz2::PlayLayer;
				Layer.Groups.clear();
			}
			Jazz2::FLayer& Play = Level.Layers[Jazz2::PlayLayer];
			Play.Width = Width;
			Play.RepeatedWidth = Width;
			Play.Height = Height;
			Play.Flags = 0;
			Play.Groups.assign(static_cast<std::size_t>(Play.GroupsAcross()) * Height, 0);
			Level.Groups = {{}, {Ground, Ground, Ground, Ground}};
			std::fill_n(Play.Groups.begin() + static_cast<std::ptrdiff_t>((ThingAt.Y + 1) * Play.GroupsAcross()), Play.GroupsAcross(), uint16{1});
			Level.Events.assign(static_cast<std::size_t>(Width) * Height, 0);
			std::ranges::transform(Things, Level.Events.begin(), &FThingKind::Number);
			Level.TileEvents.assign(Level.TileEvents.size(), 0);
			Level.StartLight = FullLight;
			Level.LeastLight = FullLight;
			return Level;
		}

		/** Who looks at one thing after another. */
		class FLooker
		{
		public:
			FLooker(const FPlayWorld& InWorld, const Jazz2::FPlayArt& Art) : World(InWorld), Picture(World, Art), TileImages(static_cast<int32>(World.Tileset.Tiles.size())) {}

			FKitPicture Look(const FThingKind& Kind);

		private:
			FKitPicture AsLoaded(const Jazz2::FObject& Thing) const;
			uint32& EventAt(FCell Cell) { return World.Level.Events[static_cast<std::size_t>(Cell.Y * Width + Cell.X)]; }

			FPlayWorld World;
			Jazz2::FPlayPicture Picture;
			int32 TileImages;
			Jazz2::FPlayState State;
			Jazz2::FPlayOutput Output;
		};
	}

	TResult<std::unique_ptr<FSecondStage>> FSecondStage::Open(const Jazz2::FGameFiles& Stock, const FLevelFile& Level, const std::vector<FThingKind>& Things)
	{
		Jazz2::FPlaySetup Setup;
		Setup.ViewWidth = ViewWidth;
		Setup.ViewHeight = ViewHeight;
		Setup.ScreenWidth = ViewWidth;
		Setup.ScreenHeight = ViewHeight;
		// All things together are in nearly all sets.
		Stock.Animations.ReadAll();
		TResult<FPlayWorld> World = Stock.MakeWorld(Emptied(Level, Things), std::move(Setup));
		if (!World)
		{
			return World.Error();
		}
		TResult<Jazz2::FPlayArt> Art = Jazz2::ReadPlayArt(Stock.Data, Stock.Words, Stock.IsEnglish());
		if (!Art)
		{
			return Art.Error();
		}
		return std::unique_ptr<FSecondStage>(new FSecondStage(std::move(World.Value()), std::move(Art.Value())));
	}

	FSecondStage::FSecondStage(FPlayWorld InWorld, Jazz2::FPlayArt InArt) : World(std::move(InWorld)), Art(std::move(InArt))
	{
		World.AwakeWidth = ViewWidth;
		std::fill_n(World.SolidRows.begin() + Ground * Jazz2::TileSize, Jazz2::TileSize, ~uint32{0});
	}

	void FSecondStage::LookAt(std::span<FThingKind> Kinds) const
	{
		constexpr std::size_t MostLookers = 16;
		ForEachAtOnce(std::min(MostLookers, Kinds.size()),
			[&](std::size_t First)
			{
				const auto Looker = std::make_unique<FLooker>(World, Art);
				for (std::size_t Index = First; Index < Kinds.size(); Index += MostLookers)
				{
					Kinds[Index].Picture = Looker->Look(Kinds[Index]);
				}
			});
	}

	FKitPicture FLooker::Look(const FThingKind& Kind)
	{
		constexpr std::array<Jazz2::FPlayerInput, 1> NoKeys{};
		// Some take a while to be seen.
		constexpr int32 MostSteps = 24;
		const uint32 Thing = Kind.Number;
		// It looks the same whatever was looked at before.
		State = {};
		std::ranges::fill(World.Level.Events, uint32{0});
		EventAt({ThingAt.X - Away, ThingAt.Y}) = PlayersStart;
		EventAt(ThingAt) = Thing;
		Jazz2::BeginLevel(World, State, std::array{Jazz2::FEntrant{}});
		Picture.BeginAnew();
		FKitPicture Seen;
		for (int32 Step = 0; Step < MostSteps && !Seen.IsThere(); ++Step)
		{
			Jazz2::StepGame(World, State, Output, NoKeys);
			Picture.Step(State, Output);
			Seen = SketchThing(Picture.Latest(), Picture.Sheet(), {.Layer = Jazz2::ViewLayer::Things, .Cell = ThingAt, .TileImages = TileImages});
		}
		return Seen.IsThere() || Kind.Group != EThingGroup::Enemies ? Seen : AsLoaded(World.Templates[Thing]);
	}

	/** For enemies that wait to be woken, such as bosses: their first picture, standing in the cell. */
	FKitPicture FLooker::AsLoaded(const Jazz2::FObject& Thing) const
	{
		const Jazz2::FLoadedFrame& Frame = World.Bank.Drawn(Thing.Frame);
		if (Thing.Frame <= 0 || Frame.Width == 0 || Frame.Height == 0)
		{
			return {};
		}
		std::vector<int16> Pixels(std::size_t{Frame.Width} * Frame.Height, int16{-1});
		const Jazz2::FAnimationSet& Set = World.Bank.SetOf(Frame);
		for (int32 Row = 0; Row < Frame.Height; ++Row)
		{
			Set.EachRun(Set.Sprites[Frame.Sprite], Row,
				[&](int32 Column, std::span<const uint8> Run) { std::ranges::copy(Run, Pixels.begin() + Row * Frame.Width + Column); });
		}
		return MakeKitPicture(Pixels, Frame.Width, (FKitTile::Size - Frame.Width) / 2, FKitTile::Size - Frame.Height);
	}
}
