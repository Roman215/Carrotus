#include "Jazz1/Play/ObjectAct.h"

#include "Jazz1/Play/Waking.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint8 Fan = 4;
		constexpr uint8 SlowestWhirl = 0xc0;

		/** Its companions keep their distance by this. */
		void SwayCompanions(FObjectAct& Act)
		{
			Act.Object.C = static_cast<uint8>(Sine(Act.C.S.Step, 0x14) + 0x3c);
		}

		void KeepOnWater(FObjectAct& Act)
		{
			const int32 WaterY = Act.C.S.WaterY;
			Act.MoveY(WaterY < Act.Object.Y + 0x22 ? -1 : Act.Object.Y + 0x24 < WaterY ? 1 : 0);
		}

		void ShowFan(FObjectAct& Act, int32 StepsPerFrame)
		{
			const uint16 X = static_cast<uint16>(Act.Object.HomeX + 0x0b);
			Act.C.ShowAnimation(Act.Mode, X & 3, Act.C.S.Step / StepsPerFrame, Act.Object.Y + 0x2e, X >> 2, Fan);
		}

		void ShowDrop(FObjectAct& Act, const FDrop& Drop)
		{
			constexpr uint8 Splash = 2;
			static_assert(FBoss::DropCount <= ShownBy::PartCount);
			FPlayContext& C = Act.C;
			const int32 NextOfBoss = C.NextKey;
			const int32 LastOfBoss = C.LastKey;
			// One that begins anew at the bottom has not moved there.
			C.ShowsNow(Drop.Rise != 0 ? ShownBy::Drops : ShownBy::Nothing, static_cast<int32>(&Drop - C.S.Boss.Drops.data()));
			const int32 Radius = Drop.Radius - (static_cast<uint16>(Drop.Rise) >> 3);
			const uint16 X = static_cast<uint16>(Act.Object.HomeX + 0x13 + Sine(Drop.Angle << 1, Radius));
			C.ShowAnimation(0, X & 3, 0, Act.Object.Y + 0x74 - Drop.Rise, X >> 2, Splash);
			C.NextKey = NextOfBoss;
			C.LastKey = LastOfBoss;
		}

		void ScatterDrops(FPlayContext& C)
		{
			auto& Drops = C.S.Boss.Drops;
			for (int32 Number = 0; Number < FBoss::DropCount; ++Number)
			{
				FDrop& Drop = Drops[static_cast<std::size_t>(Number)];
				Drop.Angle = static_cast<int16>(Number * 0x80 + C.Random(0x50));
				Drop.Radius = static_cast<int16>(C.Random(0x0c) + 0x0e);
				Drop.Rise = static_cast<int16>(Number * 2 - 100);
			}
		}

		void PullPlayers(FObjectAct& Act)
		{
			constexpr int32 Reach = 0x78;
			const int32 Middle = Act.Object.HomeX;
			for (int32 Index = 0; Index < Act.C.S.PlayerCount; ++Index)
			{
				FPlayer& Player = Act.C.S.Of(Index).Player;
				if (Middle - Reach < Player.X && Player.X < Middle + Reach && Act.C.S.WaterY < Player.Y)
				{
					Player.X = static_cast<int16>(Player.X + (Player.X < Middle ? 1 : Middle < Player.X ? -1 : 0));
				}
			}
		}

		void Swim(FObjectAct& Act)
		{
			constexpr int32 SwimLength = 0xff;
			FObject& Object = Act.Object;
			Object.HomeX = static_cast<int16>(Object.TileX * 0x20 + Sine(Act.C.S.Step, 0xa0));
			SwayCompanions(Act);
			KeepOnWater(Act);
			ShowFan(Act, 0x0c);
			++Object.HomeY;
			if (Object.HomeY > SwimLength)
			{
				Object.F = 1;
				Object.E = 0;
				Object.HomeY = 0;
			}
		}

		/** The whirl grows, pulls at the player, and dies away. */
		void Whirl(FObjectAct& Act)
		{
			constexpr int32 GrowthLength = 900;
			constexpr int32 WhirlLength = 0x3ff;
			constexpr int32 Fastest = 0x0e;
			constexpr int32 Pulling = 8;
			constexpr int16 Highest = 0x3f;
			FObject& Object = Act.Object;
			if (Object.E == 0)
			{
				Object.E = 1;
				Object.B = SlowestWhirl;
				ScatterDrops(Act.C);
			}
			const bool bGrows = Object.HomeY < GrowthLength;
			if (bGrows ? Object.B > 0x10 : Object.B < SlowestWhirl)
			{
				Object.B = static_cast<uint8>(Object.B + (bGrows ? -1 : 1));
			}
			SwayCompanions(Act);
			KeepOnWater(Act);
			ShowFan(Act, Object.B >> 4);
			const int32 Speed = Fastest - (Object.B >> 4);
			if (bGrows && Speed > Pulling)
			{
				PullPlayers(Act);
			}
			for (FDrop& Drop : Act.C.S.Boss.Drops)
			{
				// Once it dies away, a drop at the top stays away.
				if (!bGrows && Drop.Rise >= Highest)
				{
					continue;
				}
				Drop.Angle = static_cast<int16>(Drop.Angle - Speed);
				++Drop.Rise;
				if (bGrows)
				{
					Drop.Rise = Drop.Rise > Highest ? int16{0} : Drop.Rise;
				}
				else
				{
					Drop.Rise &= Highest;
				}
				ShowDrop(Act, Drop);
			}
			++Object.HomeY;
			if (Object.HomeY > WhirlLength)
			{
				Object.F = 0;
				Object.E = 0;
				Object.B = 8;
				Object.HomeY = 0;
			}
		}
	}

	/** Its home is its place in pixels, and the time in its phase. */
	void FightInWhirl(FObjectAct& Act)
	{
		FObject& Object = Act.Object;
		if (Object.D == 0)
		{
			const int32 Companions = static_cast<int32>(Act.C.S.Difficulty) + 3;
			for (int32 Number = 0; Number < Companions; ++Number)
			{
				SpawnCompanion(Act, static_cast<uint8>(Number * 0x100 / Companions), Object.Y, Object.X);
			}
			Object.HomeX = static_cast<int16>(Object.X << 2);
			Object.HomeY = 0;
			Object.D = 1;
		}
		if (Object.F == 0)
		{
			Swim(Act);
		}
		else if (Object.F == 1)
		{
			Whirl(Act);
		}
		Object.X = static_cast<int16>(static_cast<uint16>(Object.HomeX) >> 2);
		Act.Show(Act.Mode, Object.HomeX & 3, Act.C.S.Step >> 3, Object.AnimationLeft);
	}

	/** Keeps a circle around the one in the whirl, and sinks to the ground once that one is gone. */
	void CircleBoss(FObjectAct& Act)
	{
		constexpr int32 BubbleEvent = 0x12;
		FPlayContext& C = Act.C;
		FObject& Object = Act.Object;
		if (Object.D == 1)
		{
			Object.C = static_cast<uint8>(Object.C + (C.S.bOddStep ? 1 : 0));
			for (int32 Row = 0; Row < Object.C && C.IsFree(Object.Y + 10, Object.X); ++Row)
			{
				Act.MoveY(1);
			}
			if (C.Random(10) < 3)
			{
				SpawnObject(C, 0, Object.Y - 0x14, Object.X + 2, BubbleEvent);
			}
			Act.Show(0, Object.HomeX & 3, 0, Object.AnimationLeft);
			return;
		}
		const FObject& Boss = C.S.Objects[Object.B % ObjectCount];
		if (Boss.Health < 1 && Object.Health > 0)
		{
			Object.Health = 0;
			Object.Kind = ObjectKind::Hidden;
			Object.C = 0;
			Object.D = 1;
		}
		Object.Direction = Boss.Direction;
		const int32 Angle = Object.Direction * C.S.Step * (static_cast<int32>(C.S.Difficulty) + 2) + Object.A * 4;
		const uint16 X = static_cast<uint16>(Boss.HomeX + 0x0e + Sine(Angle, Boss.C));
		Object.Y = static_cast<int16>(Boss.Y + 0x0e + Cosine(Angle, Boss.C));
		Object.X = static_cast<int16>(X >> 2);
		Object.HomeX = static_cast<int16>(X);
		Act.Show(0, X & 3, 0, Object.AnimationLeft);
	}
}
