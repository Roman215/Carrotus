#include "Editor/FirstStage.h"

#include "Editor/Drawing.h"
#include "Editor/ThingSketch.h"
#include "Jazz1/Picture/PlayPicture.h"

#include <algorithm>

namespace Carrotus::Editor
{
	namespace
	{
		using Jazz1::FBlocks;

		constexpr int32 ViewWidth = 1024;
		constexpr int32 ViewHeight = 512;
		constexpr int32 EventShift = 8;
		constexpr int16 NoWater = 9999;
		/** So many tiles beside the player, who is not to be in the picture. */
		constexpr int32 Away = 11;
		constexpr FCell ThingAt{120, 30};
		/** Some take a while to be seen. */
		constexpr int32 MostSteps = 24;
		/** A block that nothing else needs here. */
		constexpr uint8 Ground = 1;

		uint16& WordAt(Jazz1::FLevel& Level, FCell Cell) { return Level.Grid[static_cast<std::size_t>(Cell.X * Jazz1::LevelRows + Cell.Y)]; }
	}

	FFirstStage::FFirstStage(const Jazz1::FProgramTables& InTables, Jazz1::FPlayWorld& InWorld, const Jazz1::FPlayArt& Art) : Tables(InTables), World(InWorld)
	{
		World.SetView(ViewWidth, ViewHeight, true);
		Jazz1::FLevel& Level = World.Level;
		// All of them come on every difficulty here.
		std::ranges::for_each(Level.Events, [](Jazz1::FEvent& Event) { Event.Difficulty = 0; });
		Level.Grid.fill(0);
		Level.WaterY = NoWater;
		Level.Masks[Ground].fill(0xff);
		Level.Masks[0].fill(0);
		for (int32 X = 0; X < Jazz1::LevelColumns; ++X)
		{
			WordAt(Level, {X, ThingAt.Y + 1}) = Ground;
		}
		Level.StartColumn = static_cast<int16>((ThingAt.X - Away) * FBlocks::Size / Jazz1::PixelsPerColumn);
		Level.StartY = static_cast<int16>(ThingAt.Y * FBlocks::Size);
		Picture = std::make_unique<Jazz1::FPlayPicture>(World, Art);
		Picture->SetFit(FPartyFit::Alone({{{}, ViewWidth, ViewHeight}, {}, {0, 0, ViewWidth, ViewHeight}}));
	}

	FFirstStage::~FFirstStage() = default;

	FKitPicture FFirstStage::Look(uint32 Thing)
	{
		WordAt(World.Level, ThingAt) = static_cast<uint16>(Thing << EventShift);
		Jazz1::StartGame(*State, Jazz1::EDifficulty::Medium, Tables.BlastAnimation);
		Jazz1::StartLevel(World, *State);
		Picture->Begin(*State, std::nullopt);
		FKitPicture Seen;
		for (int32 Step = 0; Step < MostSteps && !Seen.IsThere(); ++Step)
		{
			Jazz1::StepPlay(World, *State, {0}, *Output);
			Picture->Step(*State, *Output);
			Seen = SketchThing(Picture->Latest(), Picture->Sheet(), {.Layer = Jazz1::PlayLayer::InLevel, .Cell = ThingAt, .TileImages = FBlocks::Count});
		}
		return Seen;
	}

	const FColourSet& FFirstStage::Colours() const { return Picture->Latest().Colours.front(); }
}
