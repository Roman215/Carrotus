#include "Jazz1/Bonus/BonusContext.h"
#include "Jazz1/Sines.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int16 Boost = 0x3c;
		constexpr uint32 MapMask = 0xffffff;

		/** What the ground does to who walks on it, told by the colours it is painted in. */
		enum class EGround : uint8
		{
			Plain,
			Wall,
			/** Too high to walk over, low enough to jump over. */
			Low,
			Slow,
			Springs,
			Spins,
		};

		EGround GroundAt(const FBonusWorld& World, uint32 X, uint32 Y)
		{
			constexpr std::array<EGround, 16> ByColour{EGround::Plain, EGround::Plain, EGround::Plain, EGround::Plain, EGround::Plain,
				EGround::Plain, EGround::Plain, EGround::Spins, EGround::Plain, EGround::Plain, EGround::Plain, EGround::Plain, EGround::Wall,
				EGround::Low, EGround::Slow, EGround::Springs};
			const uint8 Tile = World.Map.Tiles[static_cast<uint16>((Y >> 16 << 8) + (X >> 16))];
			const uint32 Pixel = Tile * uint32{FBonusGround::TilePixels} + (Y >> 11 & 31) * BonusTileSize + (X >> 11 & 31);
			return ByColour[World.Ground.Tiles[static_cast<uint16>(Pixel)] >> 4];
		}

		void ReadRecording(FBonusContext& C)
		{
			FBonusState& S = C.S;
			if ((S.Step & 3) != 0)
			{
				return;
			}
			S.Stick = {};
			if (S.DemoPlace < 0 || S.DemoPlace >= static_cast<int32>(C.World.Demo.size()))
			{
				return;
			}
			constexpr uint8 FireBit = 0x10;
			constexpr uint8 JumpBit = 0x40;
			constexpr uint8 LastByte = 0x80;
			const uint8 Recorded = C.World.Demo[static_cast<std::size_t>(S.DemoPlace++)];
			S.Stick.X = static_cast<int16>((Recorded & 3) - 1);
			S.Stick.Y = static_cast<int16>((Recorded >> 2 & 3) - 1);
			S.Stick.bFire = (Recorded & FireBit) != 0;
			S.Stick.bJump = (Recorded & JumpBit) != 0;
			if ((Recorded & LastByte) != 0)
			{
				S.DemoPlace = -1;
				C.Leave(EBonusEnd::DemoOver, EBonusFade::ToBlack);
			}
		}

		void SteerAcross(FBonusContext& C)
		{
			FBonusState& S = C.S;
			const bool bLeft = C.IsDown(PlayKey::Left) || S.Stick.X == -1;
			const bool bRight = C.IsDown(PlayKey::Right) || S.Stick.X == 1;
			const int16 EveryOther = S.bOddStep ? 1 : 0;
			const bool bEveryFourth = (S.Step & 3) == 0;
			if (bLeft && S.Fall == 0)
			{
				S.Idle = 0;
				if (S.Stick.X == -1)
				{
					S.Turn = static_cast<int16>(S.Turn - (S.Turn > -4 && bEveryFourth ? 1 : 0));
				}
				else if (S.Turn > -5)
				{
					S.Turn = static_cast<int16>(S.Turn - EveryOther);
				}
			}
			else if (!bRight && S.Turn < 0)
			{
				// To the left a turn dies away twice as fast as to the right.
				++S.Turn;
			}
			if (bRight && S.Fall == 0)
			{
				S.Idle = 0;
				if (S.Stick.X == 1)
				{
					S.Turn = static_cast<int16>(S.Turn + (S.Turn < 4 && bEveryFourth ? 1 : 0));
				}
				else if (S.Turn < 5)
				{
					S.Turn = static_cast<int16>(S.Turn + EveryOther);
				}
			}
			else if (!bLeft && S.Turn > 0)
			{
				S.Turn = static_cast<int16>(S.Turn - EveryOther);
			}
		}

		void SteerAhead(FBonusContext& C)
		{
			FBonusState& S = C.S;
			const bool bBack = C.IsDown(PlayKey::Down) || S.Stick.Y == 1;
			if (++S.SinceAhead > 10000)
			{
				S.SinceAhead = 1000;
			}
			if ((C.IsDown(PlayKey::Up) || S.Stick.bFire) && S.Fall == 0)
			{
				const auto Since = static_cast<uint8>(S.SinceAhead);
				if (Since > 1 && Since < 6)
				{
					S.Dash = Boost;
					S.Stick.bFire = false;
					C.UseUp(PlayKey::Up);
				}
				S.SinceAhead = 0;
				S.Idle = 0;
				if (S.Speed < 10)
				{
					S.Speed = static_cast<int16>(S.Speed + (S.bOddStep ? 1 : 0));
				}
			}
			else if (!bBack && S.Dash == 0 && S.Speed > 0 && (S.Step & 3) == 1)
			{
				--S.Speed;
			}
		}

		void SteerBack(FBonusContext& C)
		{
			FBonusState& S = C.S;
			const int16 EveryOther = S.bOddStep ? 1 : 0;
			if (!C.IsDown(PlayKey::Down) && S.Stick.Y != 1)
			{
				if (!C.IsDown(PlayKey::Up) && S.Speed < 0)
				{
					S.Speed = static_cast<int16>(S.Speed + EveryOther);
				}
				return;
			}
			S.Idle = 0;
			if (S.Speed <= -8)
			{
				return;
			}
			if (S.Height == FBonusState::GroundHeight)
			{
				if (S.Speed > 7)
				{
					C.PlaySound(BonusSound::Brakes);
					S.Speed = 7;
				}
				S.bBrakes = S.Speed > -2 && !S.Stick.bFire;
			}
			S.Speed = static_cast<int16>(S.Speed - EveryOther);
		}
	}

	void FBonusContext::Jump()
	{
		S.Height = FBonusState::GroundHeight;
		S.Rise = 0;
		S.HeightSpeed = -8;
		S.RiseSpeed = -4;
		S.JumpPhase = static_cast<int16>(S.Step & 7);
		PlaySound(BonusSound::Jump);
	}

	void Steer(FBonusContext& C)
	{
		FBonusState& S = C.S;
		ReadRecording(C);
		if (S.Leaving != 0)
		{
			S.Stick = {};
			S.Dash = 0;
			return;
		}
		S.bBrakes = false;
		SteerAcross(C);
		if (C.IsDown(PlayKey::Fire) && S.Fall == 0)
		{
			S.Idle = 0;
			S.Dash = Boost;
			C.UseUp(PlayKey::Fire);
		}
		SteerAhead(C);
		SteerBack(C);
		if (C.IsDown(PlayKey::Jump) || S.Stick.bJump)
		{
			S.Idle = 0;
			if (S.Fall == 0 && S.HeightSpeed > 7)
			{
				C.Jump();
			}
		}
	}

	void GoOn(FBonusContext& C)
	{
		constexpr int16 Highest = 400;
		FBonusState& S = C.S;
		if (S.Dash > 0 && --S.Dash > 0x14 && S.Speed < 0x14)
		{
			++S.Speed;
		}
		if (S.HeightSpeed < 8)
		{
			if (S.JumpPhase >= 0 && (S.Step & 7) == S.JumpPhase)
			{
				++S.RiseSpeed;
			}
			S.Rise = std::min<int16>(static_cast<int16>(S.Rise + S.RiseSpeed), 0);
			if ((S.Step & 3) == (S.JumpPhase & 3))
			{
				++S.HeightSpeed;
			}
			S.Height = std::clamp(static_cast<int16>(S.Height + S.HeightSpeed), Highest, FBonusState::GroundHeight);
		}
		else
		{
			S.Height = FBonusState::GroundHeight;
			S.Rise = 0;
		}
		if (S.Leaving != 0)
		{
			++S.Leaving;
			S.Speed = 0;
			S.Turn = std::min<int16>(static_cast<int16>(S.Turn + 1), 0x1e);
		}
		++S.Idle;
	}

	namespace
	{
		/** What the first ground met does to the player. */
		void Meet(FBonusContext& C, EGround Ground)
		{
			FBonusState& S = C.S;
			switch (Ground)
			{
			case EGround::Plain:
				return;
			case EGround::Wall:
				if (S.Speed > 12 && S.Fall == 0)
				{
					S.Fall = 1;
					S.FallPhase = static_cast<int16>(S.Step & 3);
					S.Speed = static_cast<int16>(-S.Speed);
					S.Dash = 0;
					C.UseUp(PlayKey::Fire);
				}
				return;
			default:
				break;
			}
			if (C.IsAboveLowThings())
			{
				return;
			}
			switch (Ground)
			{
			case EGround::Springs:
				S.Idle = 0;
				if (S.HeightSpeed > 7)
				{
					C.Jump();
				}
				return;
			case EGround::Spins:
				// The angle may leave its circle for the rest of the step.
				++S.Angle;
				S.Turn = static_cast<int16>(S.Turn + (S.Turn < 8 ? 1 : 0));
				return;
			default:
				S.Speed = std::min<int16>(S.Speed, S.Dash < 1 ? 5 : 10);
				return;
			}
		}
	}

	void Move(FBonusContext& C)
	{
		FBonusState& S = C.S;
		S.Angle = static_cast<int16>((S.Angle + S.Turn) & (FBonusState::AngleCount - 1));
		int32 AcrossStep = FullSine(S.Angle * 2) / 0x80;
		int32 DownStep = -FullSine((S.Angle + FBonusState::AngleCount / 4) * 2) / 0x80;
		int32 Count = S.Speed - S.Rise / 0x10;
		if (Count < 0)
		{
			AcrossStep = -AcrossStep;
			DownStep = -DownStep;
			Count = -Count;
		}
		// The original looks a step further than it goes.
		uint32 X = S.X + static_cast<uint32>(AcrossStep);
		uint32 Y = S.Y + static_cast<uint32>(DownStep);
		uint32 MovedX = 0;
		uint32 MovedY = 0;
		EGround Met = Count == 0 ? GroundAt(C.World, X, Y) : EGround::Plain;
		const auto Go = [&](int32& Way, uint32& Place, uint32& Moved) {
			if (Way == 0)
			{
				return;
			}
			Place += static_cast<uint32>(Way);
			const EGround Ground = GroundAt(C.World, X, Y);
			if (Met == EGround::Plain)
			{
				Met = Ground;
			}
			if (Ground == EGround::Wall || (Ground == EGround::Low && S.Height < FBonusContext::LowHeight))
			{
				Place -= static_cast<uint32>(Way);
				Way = 0;
				return;
			}
			Moved += static_cast<uint32>(Way);
		};
		for (int32 Index = 0; Index < Count; ++Index)
		{
			Go(AcrossStep, X, MovedX);
			Go(DownStep, Y, MovedY);
		}
		Meet(C, Met);
		S.X = (S.X + MovedX) & MapMask;
		S.Y = (S.Y + MovedY) & MapMask;
	}
}
