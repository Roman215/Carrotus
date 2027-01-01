#include "Jazz2/Play/FirstWay.h"
#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/PlayerSpeeds.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 SplashAnimation = 3;
		constexpr int32 SplashSound = 0xb2;

		int32 LimitedBy(int32 Speed, int32 Most)
		{
			return std::clamp(Speed, -Most, Most);
		}

		/** What falls gets faster; what still rises does so sooner. */
		void Fall(FStepContext& C, FPlayer& P, bool bFloatsInWater)
		{
			if (!P.bRoomBelow)
			{
				P.SpeedY += std::min(P.AccelerationY, 0);
			}
			else if (P.Weightless != 0)
			{
				P.SpeedY += P.AccelerationY;
			}
			else if (bFloatsInWater && P.Y > C.S.WaterLevel)
			{
				P.SpeedY += P.AccelerationY + 0x400;
			}
			else
			{
				P.SpeedY += P.AccelerationY + (P.SpeedY < 0 ? 0x6000 : 0x2000);
			}
		}

		FMove MoveOfRabbit(FStepContext& C, FPlayer& P)
		{
			FMove Move;
			const bool bFast = P.ReversedTime == 0 && P.Helpless == 0 && (P.RunCharge != 0 || P.Dash < 0 || P.Special != 0);
			if (P.ReversedTime != 0)
			{
				P.SpeedX = LimitedBy(P.SpeedX, 0x20000);
			}
			else if (P.Helpless == 0)
			{
				P.SpeedX = LimitedBy(P.SpeedX, bFast ? 0x100000 : MovesFirstWay(C, P) ? 0x60000 : 0x40000);
			}
			Move.X = P.PushX + P.SpeedX;
			if (bFast)
			{
				Move.X = LimitedBy(Move.X, 0x80000);
			}

			std::optional<int32> GoneByOwnRules;
			if (P.Stomp < FPlayer::NoStomp)
			{
				constexpr int32 Falls = 0x28;
				P.SpeedX = 0;
				P.SpeedY = 0x1000;
				if (P.Stomp >= Falls)
				{
					if (P.Stomp == Falls && P.Character == Character::Spaz)
					{
						C.PlaySoundAt(P.X, P.Y, 0x1b9);
					}
					P.SpeedY = 0xa0000;
					P.Spring = 0;
				}
			}
			else if (P.StandsOn == 0 || P.StandsHow == 0)
			{
				if (P.CopterTime > 0)
				{
					P.SpeedY += P.bRoomBelow ? P.AccelerationY : 0;
				}
				else if (P.Hanging == 0)
				{
					GoneByOwnRules = MovesFirstWay(C, P) ? FallFirstWay(C, P) : std::nullopt;
					if (!GoneByOwnRules)
					{
						Fall(C, P, true);
					}
					if (P.SpringStep + 0x23 < C.S.Steps && P.SpeedY > 0x8000)
					{
						P.Spring = 0;
					}
				}
			}
			P.SpeedY = std::clamp(P.SpeedY, -0x200000, FastestFall);
			Move.Y = std::clamp(P.PushY + GoneByOwnRules.value_or(P.SpeedY), -0x80000, FastestFall);
			return Move;
		}
	}

	void EnterWater(FStepContext& C, FPlayer& P)
	{
		if (C.S.WaterLevel >= FPlayState::LowestWater)
		{
			P.bUnderWater = false;
		}
		else if (P.Y > C.S.WaterLevel + 0xc0000)
		{
			if (!P.bUnderWater)
			{
				AddEffect(C, P.X, C.S.WaterLevel, C.AnimationOf(AnimationSet::Bubbles, SplashAnimation));
				C.PlaySoundAt(P.X, C.S.WaterLevel, SplashSound);
				P.Riding = FPlayer::RidesNothing;
			}
			P.bUnderWater = true;
			if ((C.S.Steps & 0x3f) < 0x1f && (C.Random() & 7) == 0)
			{
				AddObject(C, P.Direction * 0x100000 + P.X, P.Y - 0x80000, Thing::Breath, 0);
			}
		}
		else if (P.Y < C.S.WaterLevel + 0x40000)
		{
			P.bUnderWater = false;
		}
	}

	FMove MoveOf(FStepContext& C, FPlayer& P)
	{
		if (P.Character == Character::Bird)
		{
			P.SpeedX = LimitedBy(P.SpeedX, 0x40000);
			P.SpeedY = LimitedBy(P.SpeedY, 0x40000);
			return {P.SpeedX, P.SpeedY};
		}
		if (P.Character == Character::Frog)
		{
			P.SpeedX = LimitedBy(P.SpeedX, 0x40000);
			Fall(C, P, false);
			P.SpeedY = std::clamp(P.SpeedY, -0x200000, FastestFall);
			return {P.SpeedX, std::max(P.SpeedY, -0x80000)};
		}
		return MoveOfRabbit(C, P);
	}

	void RideBelt(FStepContext& C, FPlayer& P, FMove& Move)
	{
		if (P.bRoomBelow)
		{
			return;
		}
		const int32 TileX = TileOf(P.X + 0x0f0000);
		const int32 TileY = TileOf(P.Y + 0x140000);
		const int32 Belt = C.EventAt(TileX, TileY);
		if (Belt < Event::BeltRight || Belt > Event::FastBeltLeft)
		{
			return;
		}
		const int32 Given = C.EventParameter(TileX, TileY, 0, -8);
		const int32 Speed = Given == 0 ? 2 * Pixel : Given * Pixel;
		const int32 Along = Belt == Event::BeltRight || Belt == Event::FastBeltRight ? Speed : -Speed;
		Move.X += Along;
		if (Belt >= Event::FastBeltRight)
		{
			P.SpeedX += Along;
		}
	}

	void FeelWind(FStepContext& C, FPlayer& P, FMove& Move)
	{
		const int32 FirstX = TileOf(P.X);
		const int32 FirstY = TileOf(P.Y);
		for (int32 TileY = FirstY; TileY < FirstY + 2; ++TileY)
		{
			for (int32 TileX = FirstX; TileX < FirstX + 2; ++TileX)
			{
				const int32 Number = C.EventAt(TileX, TileY);
				if (Number == Event::WindLeft || Number == Event::WindRight)
				{
					const int32 Given = C.EventParameter(TileX, TileY, 0, -8);
					Move.X += Given != 0 ? Given * 0x4000 : Number == Event::WindLeft ? -Pixel : Pixel;
					P.IdleTime = 0;
				}
				else if (Number == Event::FloatUp)
				{
					P.SpeedY += std::abs(P.SpeedY) - 0x80000;
					P.AccelerationY = -0x8000;
					Move.Y = std::min(P.SpeedY, 0x40000);
					P.IdleTime = 0;
				}
			}
		}
	}
}
