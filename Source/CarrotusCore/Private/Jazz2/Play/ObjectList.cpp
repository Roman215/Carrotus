#include "Jazz2/Play/Objects.h"

#include <algorithm>
#include <array>
#include <cstdlib>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 SleepsBeyondX = 960 * Pixel;
		constexpr int32 SleepsBeyondY = 800 * Pixel;
		constexpr int32 LevelMarginX = 320 * Pixel;
		constexpr int32 LevelMarginY = 200 * Pixel;

		/** An event becomes an object unless it is one already or says only what its tile does. */
		void Wake(FStepContext& C, int32 TileX, int32 TileY)
		{
			constexpr int32 Inside = 15 * Pixel;
			const int32 Number = C.EventAt(TileX, TileY);
			if (Number < Event::FirstObject || C.World.Templates[static_cast<std::size_t>(Number)].Behaviour == EBehaviour::None)
			{
				return;
			}
			uint32& Word = C.S.Events[static_cast<std::size_t>(TileY * C.World.TileColumns() + TileX)];
			if ((Word & EventWord::Awake) != 0)
			{
				return;
			}
			const int32 Index = AddObject(C, TileX * TileUnits + Inside, TileY * TileUnits + Inside, Number, ObjectMaker::Level);
			if (Index > 0)
			{
				Word |= EventWord::Awake;
				if ((Word & EventWord::Illuminated) != 0)
				{
					C.Object(Index).Light = 1;
				}
			}
		}

		void WakeColumn(FStepContext& C, int32 TileX, int32 MiddleY)
		{
			for (int32 TileY = MiddleY - TilesAwake; TileY <= MiddleY + TilesAwake; ++TileY)
			{
				Wake(C, TileX, TileY);
			}
		}

		void WakeRow(FStepContext& C, int32 MiddleX, int32 TileY)
		{
			for (int32 TileX = MiddleX - TilesAwake; TileX <= MiddleX + TilesAwake; ++TileX)
			{
				Wake(C, TileX, TileY);
			}
		}

		/** Belts carry along what stands on them. */
		void RideBelt(FStepContext& C, FObject& O)
		{
			constexpr int32 UsualSpeed = 2 * Pixel;
			const int32 TileX = TileOf(O.X);
			const int32 TileY = TileOf(O.Y);
			const int32 Belt = C.EventAt(TileX, TileY + 1);
			if (Belt < Event::BeltRight || Belt > Event::FastBeltLeft)
			{
				return;
			}
			// The speed is asked of the tile the object is in rather than of the belt below it.
			const int32 Given = C.EventParameter(TileX, TileY, 0, -8);
			const int32 Speed = Given == 0 ? UsualSpeed : Given * Pixel;
			O.X += Belt == Event::BeltRight || Belt == Event::FastBeltRight ? Speed : -Speed;
		}

		void StepCommon(FStepContext& C, int32 Index)
		{
			FObject& O = C.Object(Index);
			if ((O.Class & ObjectClass::NeverSleeps) == 0 && ((!C.World.IsVersus() && !IsNearPlayers(C, O.X, O.Y)) || !IsInLevel(C, O.X, O.Y)))
			{
				O.State = ObjectState::FallsAsleep;
			}
			if (O.JustHit != 0)
			{
				--O.JustHit;
			}
			if (O.Kind() == ObjectClass::Shot)
			{
				if (O.State != ObjectState::Starts && O.State != ObjectState::Bursts)
				{
					StepShotContacts(C, Index);
				}
				return;
			}
			StepPlayerContacts(C, Index);
			RideBelt(C, O);
		}
	}

	int32 AddObject(FStepContext& C, int32 X, int32 Y, int32 Number, int32 Maker)
	{
		const auto IsFree = [](const FObject& O) { return O.Behaviour == EBehaviour::None; };
		std::vector<FObject>& Objects = C.S.Objects;
		auto Place = std::find_if(Objects.begin() + std::min(C.S.FirstFreeObject, C.ObjectLimit()), Objects.end(), IsFree);
		if (Place == Objects.end())
		{
			Place = std::find_if(Objects.begin() + 1, Objects.end(), IsFree);
			if (Place == Objects.end())
			{
				return 0;
			}
		}
		const int32 Index = static_cast<int32>(Place - Objects.begin());
		C.S.FirstFreeObject = Index + 1;
		FObject& O = *Place;
		O = C.World.Templates[static_cast<std::size_t>(Number)];
		O.X = O.HomeX = X;
		O.Y = O.HomeY = Y;
		O.Maker = Maker;
		C.S.ObjectEnd = std::max(C.S.ObjectEnd, Index + 1);
		return Index;
	}

	int32 AddAtGun(FStepContext& C, int32 Index, int32 Number)
	{
		const FObject& Owner = C.Object(Index);
		const FLoadedFrame& Frame = C.FrameOf(Owner);
		const int32 Forward = Owner.Direction < 0 ? Frame.Gun.X - Frame.Hot.X : Frame.Hot.X - Frame.Gun.X;
		const int32 Added = AddObject(C, Owner.X + Forward * Pixel, Owner.Y + (Frame.Hot.Y - Frame.Gun.Y) * Pixel, Number, Index);
		if (Added > 0)
		{
			FObject& O = C.Object(Added);
			O.Direction = Owner.Direction;
			O.SpeedX *= Owner.Direction;
			O.AccelerationX *= Owner.Direction;
		}
		return Added;
	}

	void AddEffect(FStepContext& C, int32 X, int32 Y, int32 Animation)
	{
		if (const int32 Index = AddObject(C, X, Y, Thing::Effect, 0); Index > 0)
		{
			C.Object(Index).Animation = static_cast<uint16>(Animation);
		}
	}

	void AddFlash(FStepContext& C, int32 X, int32 Y)
	{
		if (const int32 Index = AddObject(C, X, Y, Thing::Bare, 0); Index > 0)
		{
			FObject& O = C.Object(Index);
			O.Class = ObjectClass::Vanishing;
			O.LightType = 8;
			O.Light = 0x0e;
			O.Behaviour = EBehaviour::FlashOfLight;
		}
	}

	void DeleteObject(FStepContext& C, int32 Index)
	{
		C.S.FirstFreeObject = std::min(C.S.FirstFreeObject, Index);
		C.Object(Index).Behaviour = EBehaviour::None;
	}

	void PutToSleep(FStepContext& C, int32 Index)
	{
		DeleteObject(C, Index);
		const FObject& O = C.Object(Index);
		if (O.Maker == ObjectMaker::Level)
		{
			C.FreeEvent(TileOf(O.HomeX), TileOf(O.HomeY), O.Number);
		}
	}

	void Defeat(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		if (O.Kind() != ObjectClass::Enemy || O.LastAnimation == 0)
		{
			DeleteObject(C, Index);
			return;
		}
		O.AnimationStep = 0;
		O.Frozen = 0;
		O.Behaviour = EBehaviour::Vanishing;
	}

	bool IsNearPlayers(const FStepContext& C, int32 X, int32 Y)
	{
		const int32 BeyondX = SleepsBeyondX / FPlayWorld::UsualWidth * C.World.AwakeWidth;
		return std::ranges::any_of(C.S.Players, [X, Y, BeyondX](const FPlayer& Player)
		{
			return Player.bPlays && X >= Player.X - BeyondX && X <= Player.X + BeyondX && Y >= Player.Y - SleepsBeyondY && Y <= Player.Y + SleepsBeyondY;
		});
	}

	bool IsInLevel(const FStepContext& C, int32 X, int32 Y)
	{
		return X >= -LevelMarginX && Y >= -LevelMarginY && X < C.World.RightEnd() + LevelMarginX && Y < C.World.BottomEnd() + LevelMarginY;
	}

	namespace
	{
		/** The square of a distance in whole pixels, or Limit where it is not under it. */
		int32 SquareWithin(int32 AcrossX, int32 DownY, int32 Limit)
		{
			const int32 Across = AcrossX / Pixel;
			const int32 Down = DownY / Pixel;
			const int32 Square = Across * Across;
			return Square < Limit ? std::min(Square + Down * Down, Limit) : Limit;
		}
	}

	FNearest FindPlayer(const FStepContext& C, int32 Index, int32 Distance)
	{
		const FObject& O = C.S.Objects[static_cast<std::size_t>(Index)];
		FNearest Nearest{-1, Distance};
		for (int32 Each = 0; Each < MostPlayers; ++Each)
		{
			const FPlayer& Player = C.S.Players[static_cast<std::size_t>(Each)];
			if (Player.bPlays)
			{
				const int32 Square = SquareWithin(Player.X - O.X, Player.Y - O.Y, Nearest.Distance);
				if (Square < Nearest.Distance)
				{
					Nearest = {Each, Square};
				}
			}
		}
		return Nearest;
	}

	int32 FindObject(const FStepContext& C, int32 X, int32 Y, int32 Distance, int32 Number, int32 State)
	{
		FNearest Nearest{-1, Distance};
		for (int32 Each = 1; Each < C.S.ObjectEnd; ++Each)
		{
			const FObject& O = C.S.Objects[static_cast<std::size_t>(Each)];
			if (O.Number == Number && O.Behaviour != EBehaviour::None && (State < 0 || O.State == State))
			{
				const int32 Square = SquareWithin(X - O.X, Y - O.Y, Nearest.Distance);
				if (Square < Nearest.Distance)
				{
					Nearest = {Each, Square};
				}
			}
		}
		return Nearest.Index;
	}

	void WakeAtStart(FStepContext& C, int32 Index)
	{
		FPlayer& Player = C.Player(Index);
		if (C.World.IsVersus())
		{
			for (int32 TileX = 0; TileX < C.World.TileColumns() - 1; ++TileX)
			{
				for (int32 TileY = 0; TileY < C.World.TileRows() - 1; ++TileY)
				{
					Wake(C, TileX, TileY);
				}
			}
			Player.WokenTileX = 0;
			Player.WokenTileY = 0;
			return;
		}
		Player.WokenTileX = std::max(TileOf(Player.X), 0);
		Player.WokenTileY = std::max(TileOf(Player.Y), 0);
		for (int32 TileX = Player.WokenTileX - TilesAwake; TileX <= Player.WokenTileX + TilesAwake; ++TileX)
		{
			WakeColumn(C, TileX, Player.WokenTileY);
		}
	}

	void WakeAround(FStepContext& C, int32 Index)
	{
		if (C.World.IsVersus())
		{
			return;
		}
		FPlayer& Player = C.Player(Index);
		const int32 TileX = std::max(TileOf(Player.X), 0);
		const int32 TileY = std::max(TileOf(Player.Y), 0);
		while (Player.WokenTileX != TileX)
		{
			const int32 Direction = TileX < Player.WokenTileX ? -1 : 1;
			Player.WokenTileX += Direction;
			WakeColumn(C, Player.WokenTileX + Direction * TilesAwake, Player.WokenTileY);
		}
		while (Player.WokenTileY != TileY)
		{
			const int32 Direction = TileY < Player.WokenTileY ? -1 : 1;
			Player.WokenTileY += Direction;
			WakeRow(C, Player.WokenTileX, Player.WokenTileY + Direction * TilesAwake);
		}
	}

	void WakeInSight(FStepContext& C, int32 Index)
	{
		/** What comes into sight has been awake for a while, as in the original's own view. */
		constexpr int32 TilesBeyond = 10;
		const FPlayer& Player = C.Player(Index);
		if (C.World.AwakeWidth <= FPlayWorld::UsualWidth || C.World.IsVersus())
		{
			return;
		}
		const int32 First = std::max(TileOf(Player.CameraX) - TilesBeyond, 0);
		const int32 Last = std::min(TileOf(Player.CameraX + C.World.AwakeWidth * Pixel) + TilesBeyond, C.World.TileColumns() - 1);
		for (int32 TileX = First; TileX <= Last; ++TileX)
		{
			if (std::abs(TileX - Player.WokenTileX) > TilesAwake)
			{
				WakeColumn(C, TileX, Player.WokenTileY);
			}
		}
	}

	void StepObjects(FStepContext& C)
	{
		const auto Last = std::find_if(C.S.Objects.rbegin(), C.S.Objects.rend() - 1, [](const FObject& O) { return O.Behaviour != EBehaviour::None; });
		C.S.ObjectEnd = std::max(static_cast<int32>(C.S.Objects.rend() - Last), 1);
		for (int32 Index = 1; Index < C.S.ObjectEnd; ++Index)
		{
			if (C.Object(Index).Behaviour == EBehaviour::None)
			{
				continue;
			}
			StepCommon(C, Index);
			StepBehaviour(C, Index);
		}
	}
}
