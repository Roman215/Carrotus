#include "Jazz1/Play/Waking.h"

#include "Jazz1/Formats/Blocks.h"
#include "Jazz1/Play/Objects.h"

#include <algorithm>
#include <cstdlib>
#include <optional>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int32 ColumnsBefore = 4;
		constexpr int32 ColumnsBehind = 2;
		constexpr int32 RowsAbove = 2;
		constexpr int32 RowsBelow = 2;

		constexpr int32 NoRoom = -1;

		int32 FreeObject(const FPlayContext& C)
		{
			const std::span<const uint8> Used = C.Room(C.S.ObjectUsed, OriginalRoom::Objects);
			const auto Free = std::find(Used.begin(), Used.end(), uint8{0});
			return Free == Used.end() ? NoRoom : static_cast<int32>(Free - Used.begin());
		}

		bool AppearsOn(EDifficulty Difficulty, uint8 Wanted)
		{
			switch (Wanted)
			{
			case 3:
				return Difficulty == EDifficulty::Easy || Difficulty == EDifficulty::Turbo;
			case 4:
				return Difficulty == EDifficulty::Medium;
			case 5:
				return Difficulty < EDifficulty::Hard;
			default:
				return Wanted <= static_cast<uint8>(Difficulty);
			}
		}

		/** Things of the level itself, which never come alive. */
		bool IsScenery(uint8 Behaviour)
		{
			return Behaviour == ObjectBehaviour::Scenery || Behaviour == ObjectBehaviour::TubeBehind || Behaviour == ObjectBehaviour::TubeInFront
				|| Behaviour == ObjectBehaviour::Shades || Behaviour == ObjectBehaviour::Glass;
		}

		int32 TilesFromPlayer(const FPlayContext& C, int32 TileX, int32 TileY)
		{
			int32 Least = LevelColumns;
			for (int32 Index = 0; Index < C.S.PlayerCount; ++Index)
			{
				const FPlayer& Player = C.S.Of(Index).Player;
				if (!Player.bOut)
				{
					Least = std::min(Least, std::max(std::abs(TileX - Player.X / FBlocks::Size), std::abs(TileY - Player.Y / FBlocks::Size)));
				}
			}
			return Least;
		}

		/** A larger view can hold more blocks that break than there is room for: the farthest makes way for one that is nearer. */
		void MakeRoomForBlock(FPlayContext& C, int32 TileX, int32 TileY)
		{
			int32 Farthest = NoRoom;
			int32 Most = TilesFromPlayer(C, TileX, TileY);
			for (int32 Index = 0; Index < ObjectCount; ++Index)
			{
				const FObject& Object = C.S.Objects[static_cast<std::size_t>(Index)];
				if (C.S.ObjectUsed[static_cast<std::size_t>(Index)] == 0 || Object.Behaviour != ObjectBehaviour::BreakingBlock)
				{
					continue;
				}
				if (const int32 Away = TilesFromPlayer(C, Object.TileX, Object.TileY); Away > Most)
				{
					Most = Away;
					Farthest = Index;
				}
			}
			if (Farthest != NoRoom)
			{
				PutToSleep(C, Farthest);
			}
		}

		/** A block that breaks becomes one of the last sixteen, whose picture and cells can be changed for it alone. */
		bool WakeBreakingBlock(FPlayContext& C, FObject& Object, uint32 TileX, uint32 TileY)
		{
			FPlayState& S = C.S;
			if (C.SeesMore() && std::ranges::find(S.BreakingUsed, uint8{0}) == S.BreakingUsed.end())
			{
				MakeRoomForBlock(C, static_cast<int32>(TileX), static_cast<int32>(TileY));
			}
			const auto Free = std::find(S.BreakingUsed.begin(), S.BreakingUsed.end(), uint8{0});
			if (Free == S.BreakingUsed.end())
			{
				return false;
			}
			*Free = 1;
			const std::size_t Slot = static_cast<std::size_t>(Free - S.BreakingUsed.begin());
			uint16& Tile = S.Grid[GridIndex(TileX, TileY)];
			Object.E = static_cast<uint8>(Tile & Tile::BlockMask);
			S.BreakingPictures[Slot] = S.BlockPictures[Object.E];
			S.BlockPictures[FirstBreakingBlock + Slot] = S.BlockPictures[Object.E];
			S.BreakingMasks[Slot] = MaskOf(C, Object.E);
			Tile = static_cast<uint16>(FirstBreakingBlock + Slot + (Tile & ~Tile::BlockMask));
			Object.F = static_cast<uint8>(Slot);
			Object.X = Object.HomeX;
			Object.Y = Object.HomeY;
			return true;
		}

		/** This game's floors begin where a block does. Those of another level may lie lower, or higher, and what stands on them goes along. */
		void SettleOnGround(const FPlayContext& C, FObject& Object)
		{
			std::optional<int32> Down;
			if (Object.Behaviour == ObjectBehaviour::Bridge)
			{
				// It hangs between two floors.
				const std::optional<int32> AtLeft = C.Ground->GroundFrom(Object.HomeY, Object.HomeX - 1);
				Down = AtLeft ? AtLeft : C.Ground->GroundFrom(Object.HomeY, Object.HomeX + Object.A * Object.C);
			}
			else
			{
				const int32 Middle = Object.X + C.SpriteWidth(C.Animation(Object.AnimationLeft).Sprites[0]) / 2;
				Down = C.Ground->GroundFrom(Object.HomeY + FBlocks::Size, Middle);
				// Goodies hang in rows, some of them over a pit.
				Down = Object.Kind == ObjectKind::Item && Down > 0 ? std::nullopt : Down;
			}
			Object.HomeY = static_cast<int16>(Object.HomeY + Down.value_or(0));
			Object.Y = static_cast<int16>(Object.Y + Down.value_or(0));
		}

		void WakeTile(FPlayContext& C, int32 TileX, int32 TileY)
		{
			FPlayState& S = C.S;
			if (TileX < 0 || TileX >= LevelColumns || TileY < 0 || TileY >= LevelRows)
			{
				return;
			}
			const uint32 X = static_cast<uint32>(TileX);
			const uint32 Y = static_cast<uint32>(TileY);
			const uint8 Number = C.EventAt(X, Y);
			if (Number == 0 || Number > LastWakingEvent)
			{
				return;
			}
			const FEvent& Event = C.Event(Number);
			uint8& Awake = S.Awake[GridIndex(X, Y)];
			if (!IsThere(S.Difficulty, Event) || Awake != 0)
			{
				return;
			}
			const int32 Place = FreeObject(C);
			if (Place == NoRoom)
			{
				return;
			}
			const std::size_t Index = static_cast<std::size_t>(Place);
			FObject& Object = S.Objects[Index];
			const int16 HomeX = static_cast<int16>(TileX << 3);
			const int16 HomeY = static_cast<int16>(TileY << 5);
			static_cast<FEvent&>(Object) = Event;
			if (Event.Behaviour == ObjectBehaviour::BreakingBlock)
			{
				Object.HomeX = HomeX;
				Object.HomeY = HomeY;
				if (!WakeBreakingBlock(C, Object, X, Y))
				{
					return;
				}
			}
			else
			{
				if (Event.Behaviour != ObjectBehaviour::Bridge)
				{
					S.Player.PlatformObject = static_cast<int16>(Place);
					Object.Frame = static_cast<uint8>(C.Random(0x1f));
				}
				Object.HomeX = HomeX;
				Object.HomeY = HomeY;
				Object.X = HomeX;
				Object.Y = static_cast<int16>(HomeY + 0x20 - C.Animation(Object.AnimationLeft).Height);
				if (C.Ground != nullptr)
				{
					SettleOnGround(C, Object);
				}
			}
			Object.TileX = static_cast<uint8>(TileX);
			Object.TileY = static_cast<uint8>(TileY);
			S.ObjectUsed[Index] = 1;
			S.ObjectFrozen[Index] = 0;
			Awake = 1;
			if (Event.Behaviour == ObjectBehaviour::Bridge)
			{
				HangBridge(C, Object);
			}
		}

		int32 FirstTileDown(const FPlayContext& C)
		{
			return C.S.Camera.TileY - RowsAbove;
		}

		int32 RowsToLast(const FPlayContext& C)
		{
			return (C.World.AwakeHeight + C.World.AwakeBelow + 31) / 32 + RowsBelow;
		}

		int32 LastTileDown(const FPlayContext& C)
		{
			return C.S.Camera.TileY + RowsToLast(C);
		}

		void WakeColumn(FPlayContext& C, int32 TileX)
		{
			for (int32 TileY = FirstTileDown(C); TileY <= LastTileDown(C); ++TileY)
			{
				WakeTile(C, TileX, TileY);
			}
		}

		int32 FirstTile(const FPlayContext& C)
		{
			return C.S.Camera.TileX - ColumnsBefore;
		}

		int32 ColumnsToLast(const FPlayContext& C)
		{
			return (C.World.AwakeWidth + 31) / 32 + ColumnsBehind;
		}

		int32 LastTile(const FPlayContext& C)
		{
			return C.S.Camera.TileX + ColumnsToLast(C);
		}

		/** Those that there was no room for when they came into view. */
		void WakeBlocksAroundPlayer(FPlayContext& C)
		{
			constexpr int32 TilesAside = 6;
			constexpr int32 TilesUpAndDown = 5;
			const int32 MiddleX = C.S.Player.X / FBlocks::Size;
			const int32 MiddleY = C.S.Player.Y / FBlocks::Size;
			for (int32 TileX = std::max(MiddleX - TilesAside, 0); TileX <= std::min(MiddleX + TilesAside, LevelColumns - 1); ++TileX)
			{
				for (int32 TileY = std::max(MiddleY - TilesUpAndDown, 0); TileY <= std::min(MiddleY + TilesUpAndDown, LevelRows - 1); ++TileY)
				{
					const uint8 Number = C.EventAt(static_cast<uint32>(TileX), static_cast<uint32>(TileY));
					if (Number <= LastWakingEvent && C.Event(Number).Behaviour == ObjectBehaviour::BreakingBlock)
					{
						WakeTile(C, TileX, TileY);
					}
				}
			}
		}

		void WakeRow(FPlayContext& C, int32 TileY)
		{
			for (int32 TileX = FirstTile(C); TileX <= LastTile(C); ++TileX)
			{
				WakeTile(C, TileX, TileY);
			}
		}
	}

	bool IsThere(EDifficulty Difficulty, const FEvent& Event)
	{
		return AppearsOn(Difficulty, Event.Difficulty) && !IsScenery(Event.Behaviour);
	}

	const std::array<uint8, 8>& MaskOf(const FPlayContext& C, uint8 Block)
	{
		return Block < FirstBreakingBlock ? C.World.Level.Masks[Block] : C.S.BreakingMasks[Block - FirstBreakingBlock];
	}

	int32 SpawnObject(FPlayContext& C, int8 Direction, int32 Y, int32 Column, int32 Number)
	{
		FPlayState& S = C.S;
		const int32 Place = FreeObject(C);
		if (Number <= 0 || Number > LastWakingEvent || Place == NoRoom)
		{
			return NoRoom;
		}
		S.ObjectUsed[static_cast<std::size_t>(Place)] = 1;
		S.ObjectFrozen[static_cast<std::size_t>(Place)] = 0;
		S.Player.PlatformObject = static_cast<int16>(Place);
		FObject& Object = S.Objects[static_cast<std::size_t>(Place)];
		static_cast<FEvent&>(Object) = C.Event(Number);
		// It goes by the number of its place, not of its event: whatever asks for its event later asks for another's.
		Object.Number = static_cast<uint8>(Place);
		Object.Frame = 0;
		Object.Direction = Direction;
		Object.HomeX = static_cast<int16>(Column);
		Object.HomeY = static_cast<int16>(Y);
		Object.X = Object.HomeX;
		Object.Y = static_cast<int16>(Object.HomeY + 0x20 - C.Animation(Object.AnimationLeft).Height);
		Object.TileX = static_cast<uint8>(static_cast<uint16>(Column) >> 3);
		Object.TileY = static_cast<uint8>(static_cast<uint16>(Y) >> 5);
		return Place;
	}

	void WakeWindow(FPlayContext& C)
	{
		FCamera& Camera = C.S.Camera;
		C.FindViewTile();
		for (int32 TileX = FirstTile(C); TileX <= LastTile(C); ++TileX)
		{
			WakeColumn(C, TileX);
		}
		Camera.WokenTileX = Camera.TileX;
		Camera.WokenTileY = Camera.TileY;
	}

	bool IsHomeAwake(const FPlayContext& C, const FObject& Object)
	{
		const auto IsAround = [&](int32 View, int32 ViewY, int32) {
			const int32 Across = Object.TileX - (View >> 3);
			const int32 Down = Object.TileY - (ViewY >> 5);
			return Across >= -ColumnsBefore && Across <= ColumnsToLast(C) && Down >= -RowsAbove && Down <= RowsToLast(C);
		};
		return C.EventAt(Object.TileX, Object.TileY) == Object.Number && C.IsInAnyView(IsAround);
	}

	void WakeEdges(FPlayContext& C)
	{
		FCamera& Camera = C.S.Camera;
		if (C.SeesMore() && (Camera.WokenTileX != Camera.TileX || Camera.WokenTileY != Camera.TileY))
		{
			WakeBlocksAroundPlayer(C);
		}
		if (Camera.WokenTileX != Camera.TileX)
		{
			if (Camera.MovedX != 0)
			{
				WakeColumn(C, Camera.MovedX < 0 ? FirstTile(C) : LastTile(C));
			}
			Camera.WokenTileX = Camera.TileX;
		}
		if (Camera.WokenTileY != Camera.TileY)
		{
			if (Camera.MovedY != 0)
			{
				WakeRow(C, Camera.MovedY < 0 ? FirstTileDown(C) : LastTileDown(C));
			}
			Camera.WokenTileY = Camera.TileY;
		}
	}
}
