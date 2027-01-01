#include "Jazz1/Play/Player.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint8 SparkLife = 0x0f;
		constexpr uint8 AngleBetweenSparks = 0x43;
		/** With this many pictures in a step the original's sparks stand still. */
		constexpr int32 MostPictures = 0x7f;
		/** The circle of the shield is wider around a guest, whom it would run through otherwise. */
		constexpr int32 WiderAroundGuest = 7;
		constexpr int32 PartsAroundJazz = 4;

		/** One of what circles the player; two eighths of the circle lie between its sine and its cosine. */
		void ShowOrb(FPlayContext& C, uint8 Animation, int32 AngleX, int32 AngleY)
		{
			const FPlayer& Player = C.S.Player;
			const bool bAroundGuest = C.ShowsGuest();
			const auto OnCircle = [&](int32 Angle)
			{
				const int32 Away = C.World.Tables.Circle[static_cast<std::size_t>((Player.ShieldAngle + Angle) & 0x7f)];
				return bAroundGuest ? Away * WiderAroundGuest / PartsAroundJazz : Away;
			};
			const int32 X = static_cast<uint16>(OnCircle(AngleX) + Player.X);
			const int32 Y = OnCircle(AngleY) + Player.Y - (bAroundGuest ? GuestHeight::MiddleAbove : 0);
			C.ShowAnimation(0, X, C.S.Step >> 2, Y, X >> 2, Animation);
		}

		void StepShield(FPlayContext& C)
		{
			FPlayer& Player = C.S.Player;
			if (Player.SmallShield == 0 && Player.ShieldHits <= 0)
			{
				return;
			}
			uint8 Animation = C.World.Level.SmallShieldAnimation;
			if (Player.ShieldHits > 0)
			{
				Player.SmallShield = 0;
				Animation = C.World.Level.FullShieldAnimation;
			}
			const int32 Turn = Player.SpeedX != 0 ? Player.SpeedX : Player.bFacesRight ? 2 : -2;
			Player.ShieldAngle = static_cast<int16>(Player.ShieldAngle + Turn);
			ShowOrb(C, Animation, 0x20, 0);
			if (Player.ShieldHits >= 4)
			{
				Player.ShieldHits = 4;
				ShowOrb(C, Animation, 0x60, 0x40);
				ShowOrb(C, Animation, 0x40, 0x20);
				ShowOrb(C, Animation, 0x80, 0x60);
			}
			else if (Player.ShieldHits == 3)
			{
				ShowOrb(C, Animation, 0x4a, 0x2a);
				ShowOrb(C, Animation, 0x75, 0x55);
			}
			else if (Player.ShieldHits == 2 || Player.SmallShield != 0)
			{
				ShowOrb(C, Animation, 0x60, 0x40);
			}
		}

		void ShowSpark(FPlayContext& C, const FSpark& Spark)
		{
			const FProgramTables& Tables = C.World.Tables;
			const int32 Sprite = C.Animation(C.World.Level.SparkAnimation).Sprites[0] + (Spark.Left >> 2);
			const std::size_t Index = static_cast<std::size_t>(Sprite);
			C.ShowSprite(0, Tables.SparkShifts[Spark.Angle] + C.S.Player.X, Sprite,
				C.World.Sprites.EdgeRows[Index] + Spark.Y + Tables.SparkRows[Spark.Angle],
				C.World.Sprites.EdgeColumns[Index] + Spark.X + Tables.SparkColumns[Spark.Angle]);
		}
	}

	void StepSparks(FPlayContext& C)
	{
		FPlayState& S = C.S;
		FPlayer& Player = S.Player;
		if (Player.SafeTime == 0)
		{
			S.Sparks.fill({});
			C.ShowsNowOfPlayer(ShownBy::Shield);
			StepShield(C);
			return;
		}
		const int32 Room = C.SeesMore() ? FPlayOutput::MaxPictures : MostPictures;
		++S.SparkPlace;
		--Player.SafeTime;
		if ((Player.SafeTime == 0x78 || Player.SafeTime == 0x3c) && Player.SafeSound != 0 && Player.BlinkTime == 0)
		{
			C.PlaySound(Player.SafeSound);
		}
		if (Player.BlinkTime == 0)
		{
			S.Sparks[S.SparkPlace] = {static_cast<uint8>(S.SparkPlace * AngleBetweenSparks), SparkLife, Player.Column, Player.Y};
		}
		for (FSpark& Spark : S.Sparks)
		{
			if (Spark.Left == 0)
			{
				continue;
			}
			--Spark.Left;
			++Spark.Angle;
			if (C.Out.PictureCount >= Room)
			{
				return;
			}
			C.ShowsNowOfPlayer(ShownBy::FirstSparks, static_cast<int32>(&Spark - S.Sparks.data()));
			ShowSpark(C, Spark);
		}
	}

	void StepBird(FPlayContext& C)
	{
		constexpr int16 GoneAfter = -0x3c;
		FPlayer& Player = C.S.Player;
		const auto Trail = [&](int32 Ahead) -> FPoint& { return Player.BirdTrail[static_cast<std::size_t>((Player.BirdPlace + Ahead) & 0x1f)]; };
		const auto Bob = [&](int32 Ahead) { return C.World.Tables.SparkColumns[static_cast<std::size_t>((C.S.Step + Ahead) & 0xff)]; };
		if (Player.Bird < 0 && --Player.Bird < GoneAfter)
		{
			Player.Bird = 0;
		}
		Player.BirdPlace = static_cast<int16>((Player.BirdPlace + 1) & 0x1f);
		Player.BirdY = static_cast<int16>(static_cast<int16>(Trail(0).Y + Trail(-8).Y + Trail(-4).Y - 0x5a) / 3 - Bob(0));
		const int32 X = static_cast<uint16>(Bob(0x40) + static_cast<int16>(Trail(0).X + Trail(1).X) / 2);
		Player.BirdColumn = static_cast<int16>(X >> 2);
		if (C.S.WaterY < Player.BirdY + 0x14)
		{
			Player.BirdY = static_cast<int16>(C.S.WaterY - 0x14);
		}
		const bool bScared = Player.Bird < 0;
		const bool bShines = Player.FastFeet == EndlessFeet || (bScared && (C.S.Step & 3) < 2);
		const uint8 Mode = bShines ? FPicture::Flash : 0;
		C.ShowsNowOfPlayer(ShownBy::Bird);
		// It is only seen higher over a guest's head, and finds and hits what it would anyway.
		C.ShowAnimation(Mode, X, Player.Frame, Player.BirdY - (C.ShowsGuest() ? GuestHeight::HeadAbove : 0), Player.BirdColumn,
			!bScared && Player.bFacesRight ? C.World.Level.BirdRight : C.World.Level.BirdLeft);
		Trail(0) = {Player.X, static_cast<int16>(Player.Y + (Player.bCrouches ? 10 : 0))};
	}
}
