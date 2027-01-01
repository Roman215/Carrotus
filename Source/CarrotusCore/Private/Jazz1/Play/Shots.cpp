#include "Jazz1/Play/Shots.h"

#include "Jazz1/Play/Annex.h"
#include "Jazz1/Play/Contacts.h"
#include "Jazz1/Play/Effects.h"
#include "Jazz1/Play/Objects.h"
#include "Jazz1/Play/Waking.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint8 DirectionBit = 0x80;

		/** How a weapon spreads its shots. */
		constexpr uint8 AllOneWay = 0;
		constexpr uint8 Fountain = 2;
		constexpr uint8 StraightFountain = 3;
		constexpr uint8 Bouncing = 4;
		constexpr int8 MostBounces = 0x10;

		FShot* FreeShot(FPlayContext& C)
		{
			for (FShot& Shot : C.Room(C.S.Shots, OriginalRoom::Shots))
			{
				if (Shot.Sprite == 0)
				{
					return &Shot;
				}
			}
			return nullptr;
		}

		void FireFountain(FPlayContext& C, const FShotKind& Kind, uint8 Owner, int32 Direction, int32 Y, int32 Column)
		{
			FShot* const Shot = FreeShot(C);
			if (Shot == nullptr)
			{
				return;
			}
			constexpr std::array<std::size_t, FShotKind::Barrels> BarrelOfDraw{1, 2, 3, 0};
			const uint16 Sprite = Kind.Sprites[BarrelOfDraw[C.Random(FShotKind::Barrels)]];
			const int32 Rise = C.Random(static_cast<uint16>(Magnitude(Kind.SpeedsY[0])));
			*Shot = {static_cast<int16>(Column - (C.SpriteWidth(Sprite) >> 1)), static_cast<int16>(Y),
				static_cast<int8>(Kind.Spread == StraightFountain ? 0 : Direction), static_cast<int8>(-1 - Rise), 0, 0, Sprite,
				static_cast<uint8>(Owner + FShot::Falls)};
			Shot->Owner = static_cast<uint8>(C.S.Turn);
		}

		bool GoesOut(const FPlayContext& C, const FShot& Shot)
		{
			return Shot.Y + 0x20 < C.ViewTop() || C.ViewBottom() < Shot.Y || Shot.X < C.ViewColumn()
				|| C.ViewColumn() + 0x50 + C.ExtraColumns() - C.SpriteWidth(Shot.Sprite) < Shot.X;
		}

		void ShowHit(FPlayContext& C, const FShot& Shot, int32 Y, int32 Column)
		{
			AddEffect(C, 0, C.ShotKind(Shot.Flags).HitAnimation, Y, Column);
		}

		void SoundHit(FPlayContext& C, const FShot& Shot, int32 Column)
		{
			C.PlaySoundAt(Column - C.S.Camera.Column, C.ShotKind(Shot.Flags).HitSound);
		}

		int32 MiddleColumn(const FPlayContext& C, const FShot& Shot)
		{
			return (C.SpriteWidth(Shot.Sprite) >> 1) + Shot.X;
		}

		int32 MiddleY(const FPlayContext& C, const FShot& Shot)
		{
			return (C.SpriteHeight(Shot.Sprite) >> 1) + Shot.Y;
		}

		void Move(FShot& Shot)
		{
			Shot.X = static_cast<int16>(Shot.X + Shot.SpeedX);
			Shot.Y = static_cast<int16>(Shot.Y + Shot.SpeedY);
		}

		bool TouchesPlayer(const FPlayContext& C, const FShot& Shot, uint16 Sprite)
		{
			const FPlayer& Player = C.S.Player;
			return SpriteTouchesFigure(C, Shot.Y, Shot.X, Sprite, Player.Frame, Player.Y, Player.Column, Player.Animation);
		}

		/** Something that lies until its time is up, falling to the ground meanwhile. */
		void StepFuse(FPlayContext& C, FShot& Shot)
		{
			if ((C.S.Step & 3) == 0)
			{
				--Shot.Life;
				if (Shot.SpeedY > 0 && Shot.SpeedY < 7 && (Shot.Flags & FShot::Falls) != 0)
				{
					++Shot.SpeedY;
				}
			}
			if (!C.IsFree(MiddleY(C, Shot), MiddleColumn(C, Shot)))
			{
				Shot.SpeedY = 0;
			}
			if (Shot.SpeedY > 3 && !C.IsFree(MiddleY(C, Shot) + 4, MiddleColumn(C, Shot)))
			{
				Shot.SpeedY = 0;
				Shot.Y = static_cast<int16>(Shot.Y + 4);
			}
			Shot.Y = static_cast<int16>(Shot.Y + Shot.SpeedY);
		}

		/** Its fuse is out: it goes off with the sprite of its blast, which hurts the player too. */
		uint16 GoOff(FPlayContext& C, const FShot& Shot)
		{
			const uint16 Blast = C.Animation(C.ShotKind(Shot.Flags).HitAnimation).Sprites[0];
			C.ForEachPlayer(
				[&]
				{
					if (Blast != 0 && TouchesPlayer(C, Shot, Blast))
					{
						HurtPlayer(C);
					}
				});
			ShowHit(C, Shot, MiddleY(C, Shot), MiddleColumn(C, Shot));
			SoundHit(C, Shot, Shot.X);
			return Blast;
		}

		void HitObject(FPlayContext& C, FShot& Shot, int32 Index, uint16 Blast)
		{
			const FObject& Object = C.S.Objects[static_cast<std::size_t>(Index)];
			// A shot is spent, but its picture still says where the effect goes.
			const int32 Column = C.SpriteWidth(Blast == 0 ? 0 : Shot.Sprite) + Shot.X;
			if (Blast == 0)
			{
				Shot.Sprite = 0;
			}
			FHit Hit;
			Hit.EffectAnimation = C.ShotKind(Object.Behaviour).HitAnimation;
			Hit.EffectY = Shot.Y;
			Hit.EffectColumn = Column;
			Hit.SoundColumn = Shot.X;
			Hit.PieceSpeedX = Shot.SpeedX < 1 ? -1 : 1;
			HurtObject(C, Index, 1, Hit);
		}

		/** The player's shots reach a column further to the left than other sprites. */
		FBox BoxOf(const FPlayContext& C, const FShot& Shot, uint16 Sprite)
		{
			return {Shot.X, Shot.Y, static_cast<int16>(Shot.X + C.SpriteWidth(Sprite) + 1),
				static_cast<int16>(Shot.Y + C.SpriteHeight(Sprite) + Shot.RowsBelow)};
		}

		bool CanHitAny(const FPlayContext& C, const FBox& Box)
		{
			for (std::size_t Index = 0; Index < ObjectCount; ++Index)
			{
				if (CanHit(C, Box, Index))
				{
					return true;
				}
			}
			return false;
		}

		/** What the level has beside the things of this game comes after them. */
		void HitOthers(FPlayContext& C, FShot& Shot, uint16 Blast)
		{
			FAnnexShot Meets{MiddleColumn(C, Shot) * PixelsPerColumn, MiddleY(C, Shot), Shot.SpeedX * PixelsPerColumn, Shot.SpeedY};
			Meets.Reach = Blast == 0 ? 0 : C.SpriteWidth(Blast) * PixelsPerColumn / 2;
			if (C.Others->MeetShot(C, Meets) && Blast == 0)
			{
				ShowHit(C, Shot, MiddleY(C, Shot), MiddleColumn(C, Shot));
				Shot.Sprite = 0;
			}
		}

		void HitObjects(FPlayContext& C, FShot& Shot, uint16 Blast)
		{
			for (std::size_t Index = 0; Index < ObjectCount; ++Index)
			{
				if (CanHit(C, BoxOf(C, Shot, Blast == 0 ? Shot.Sprite : Blast), Index))
				{
					HitObject(C, Shot, static_cast<int32>(Index), Blast);
				}
				if (Shot.Sprite == 0)
				{
					return;
				}
			}
			if (C.Others != nullptr && Shot.Sprite != 0)
			{
				HitOthers(C, Shot, Blast);
			}
		}

		/** The corner of a shot that goes first. */
		FPoint Tip(const FPlayContext& C, const FShot& Shot, int32 Inset)
		{
			return {static_cast<int16>(Shot.SpeedX < 1 ? Shot.X + Inset : Shot.X - Inset + C.SpriteWidth(Shot.Sprite)),
				static_cast<int16>(Shot.SpeedY < 1 ? Shot.Y + Inset : Shot.Y - Inset + C.SpriteHeight(Shot.Sprite))};
		}

		/** A guest's shot goes down to what it would otherwise fly over and Jazz's would not. */
		void DipToTarget(const FPlayContext& C, FShot& Shot)
		{
			constexpr int32 RowsAStep = 2;
			if (Shot.RowsBelow == 0)
			{
				return;
			}
			const int32 Way = (Shot.RowsBelow / RowsAStep + 1) * Shot.SpeedX;
			FBox Ahead = BoxOf(C, Shot, Shot.Sprite);
			(Way < 0 ? Ahead.Left : Ahead.Right) += static_cast<int16>(Way);
			FBox Level = Ahead;
			Level.Bottom = static_cast<int16>(Level.Bottom - Shot.RowsBelow);
			if (CanHitAny(C, Ahead) && !CanHitAny(C, Level))
			{
				const int32 Down = std::min<int32>(RowsAStep, Shot.RowsBelow);
				Shot.Y = static_cast<int16>(Shot.Y + Down);
				Shot.RowsBelow = static_cast<uint8>(Shot.RowsBelow - Down);
			}
		}

		void StepStraight(FPlayContext& C, FShot& Shot, uint16 Blast)
		{
			if (Shot.Sprite != 0)
			{
				const FPoint Front = Tip(C, Shot, 1);
				if (!C.IsFree(Front.Y, Front.X))
				{
					if (Blast == 0)
					{
						ShowHit(C, Shot, Front.Y, Front.X);
						SoundHit(C, Shot, Front.X);
						Shot.Sprite = 0;
					}
					else
					{
						Shot.SpeedY = 0;
					}
				}
			}
			if (Blast == 0)
			{
				DipToTarget(C, Shot);
				// The player's shots go along with the camera.
				Shot.X = static_cast<int16>(Shot.X + Shot.SpeedX + C.S.Camera.MovedX / 4);
			}
			else if (Shot.Life == 0)
			{
				Shot.Sprite = 0;
			}
			Shot.Y = static_cast<int16>(Shot.Y + Shot.SpeedY);
		}

		void StepBouncing(FPlayContext& C, FShot& Shot)
		{
			const int32 Middle = MiddleColumn(C, Shot);
			const bool bRightFree = C.IsFree(Shot.Y, C.SpriteWidth(Shot.Sprite) + Shot.X);
			const bool bLeftFree = C.IsFree(Shot.Y, Shot.X);
			const bool bTopFree = C.IsFree(Shot.Y, Middle);
			const bool bBottomFree = C.IsFree(C.SpriteHeight(Shot.Sprite) + Shot.Y, Middle);
			const int8 BouncesBefore = Shot.Bounces;
			if ((Shot.SpeedY < 0 && !bTopFree) || (Shot.SpeedY > 0 && !bBottomFree))
			{
				++Shot.Bounces;
				Shot.SpeedY = static_cast<int8>(-Shot.SpeedY);
			}
			if ((Shot.SpeedX < 0 && !bLeftFree) || (Shot.SpeedX > 0 && !bRightFree))
			{
				++Shot.Bounces;
				Shot.SpeedX = static_cast<int8>(-Shot.SpeedX);
			}
			if (Shot.Bounces != BouncesBefore)
			{
				SoundHit(C, Shot, Shot.X);
			}
			if (Shot.Bounces > MostBounces)
			{
				const FPoint Front = Tip(C, Shot, 0);
				ShowHit(C, Shot, Front.Y, Front.X);
				Shot.Sprite = 0;
			}
			Move(Shot);
		}

		/** Hurts the first player it meets, whose turn it is from then on. */
		bool HitsPlayer(FPlayContext& C, const FShot& Shot)
		{
			const int32 Before = C.S.Turn;
			for (int32 Index = 0; Index < C.S.PlayerCount; ++Index)
			{
				C.GiveTurn(Index);
				if (!C.IsAway() && TouchesPlayer(C, Shot, Shot.Sprite))
				{
					HurtPlayer(C);
					return true;
				}
			}
			C.GiveTurn(Before);
			return false;
		}

		void StepEnemyShot(FPlayContext& C, FShot& Shot)
		{
			constexpr int32 RowsBeyond = 0x3c;
			const auto IsNearView = [&](int32 Column, int32 Top, int32 Bottom)
			{ return Shot.Y + RowsBeyond >= Top && Bottom + RowsBeyond >= Shot.Y && Shot.X + 0x14 >= Column && Column + 99 + C.ExtraColumns() >= Shot.X; };
			if (Shot.Y < 0 || !C.IsInAnyView(IsNearView))
			{
				Shot.Sprite = 0;
			}
			else if (HitsPlayer(C, Shot))
			{
				ShowHit(C, Shot, MiddleY(C, Shot), MiddleColumn(C, Shot));
				C.PlaySound(C.ShotKind(Shot.Flags).HitSound);
				Shot.Sprite = 0;
			}
			else if (const FPoint Front = Tip(C, Shot, 0); !C.IsFree(Front.Y, Front.X))
			{
				ShowHit(C, Shot, Front.Y, Front.X);
				SoundHit(C, Shot, Front.X);
				Shot.Sprite = 0;
			}
			Move(Shot);
		}

		void StepShot(FPlayContext& C, FShot& Shot)
		{
			if ((Shot.Flags & FShot::FromPlayer) != 0)
			{
				C.GiveTurn(Shot.Owner);
			}
			else
			{
				C.GiveTurnNear(Shot.X, Shot.Y);
			}
			constexpr int32 LessRaised = 2;
			C.ShowSprite(0, 0, Shot.Sprite, Shot.Y - Shot.RowsRaised, Shot.X);
			Shot.RowsRaised = static_cast<uint8>(std::max(Shot.RowsRaised - LessRaised, 0));
			uint16 Blast = 0;
			if ((Shot.Flags & FShot::NatureMask) > FShot::Falls)
			{
				if (Shot.Life != 0)
				{
					StepFuse(C, Shot);
					return;
				}
				Blast = GoOff(C, Shot);
			}
			if ((Shot.Flags & FShot::FromPlayer) != 0)
			{
				if (GoesOut(C, Shot))
				{
					Shot.Sprite = 0;
				}
				HitObjects(C, Shot, Blast);
				if (Shot.Bounces == 0)
				{
					StepStraight(C, Shot, Blast);
				}
				else
				{
					StepBouncing(C, Shot);
				}
			}
			else if (C.S.End.Phase != EEndPhase::Counting)
			{
				StepEnemyShot(C, Shot);
			}
			if (C.S.bOddStep && (Shot.Flags & FShot::Falls) != 0)
			{
				++Shot.SpeedY;
			}
		}

		/** Puts a shot to the end of a weapon that is longer than Jazz's and held higher, as near to it as walls and what it can hit on the way let it. */
		void PutToEnd(const FPlayContext& C, FShot& Shot, int32 Ahead, int32 Above)
		{
			const auto IsFree = [&]
			{
				const FPoint Front = Tip(C, Shot, 1);
				return C.IsFree(Front.Y, Front.X);
			};
			const int16 YOfJazz = Shot.Y;
			Shot.Y = static_cast<int16>(Shot.Y - Above);
			while (Shot.Y < YOfJazz && !IsFree())
			{
				++Shot.Y;
			}
			if ((Shot.Flags & FShot::Falls) == 0)
			{
				Shot.RowsBelow = static_cast<uint8>(YOfJazz - Shot.Y);
			}
			for (; Ahead > 0 && IsFree() && !CanHitAny(C, BoxOf(C, Shot, Shot.Sprite)); --Ahead)
			{
				Shot.X = static_cast<int16>(Shot.X + (Shot.SpeedX < 0 ? -1 : 1));
			}
		}
	}

	bool CanHit(const FPlayContext& C, const FBox& Box, std::size_t Index)
	{
		const FObject& Object = C.S.Objects[Index];
		return C.S.ObjectUsed[Index] != 0 && Object.Health >= 1
			&& BoxTouchesObject(C, Box, Object.Frame, Object.Y, Object.X, ShownAnimation(Object));
	}

	void Fire(FPlayContext& C, bool bPlayer, uint8 KindNumber, int32 Direction, int32 Y, int32 Column, const FGuestGun& Gun)
	{
		const FShotKind& Kind = C.ShotKind(KindNumber);
		const uint8 Owner = static_cast<uint8>((bPlayer ? FShot::FromPlayer : 0) + KindNumber);
		if (Kind.Spread == Fountain || Kind.Spread == StraightFountain)
		{
			FireFountain(C, Kind, Owner, Direction, Y, Column);
			return;
		}
		const bool bBounces = Kind.Spread == Bouncing;
		const uint8 Side = (Kind.Spread == AllOneWay && Direction != 0) || bBounces ? DirectionBit : 0;
		const uint8 Wanted = static_cast<uint8>(Side & Direction);
		for (std::size_t Barrel = 0; Barrel < FShotKind::Barrels; ++Barrel)
		{
			const int8 SpeedX = Kind.SpeedsX[Barrel];
			if (Kind.Sprites[Barrel] == 0 || (SpeedX != 0 && (static_cast<uint8>(SpeedX) & Side) != Wanted))
			{
				continue;
			}
			if (Kind.Flags[Barrel] == FShotKind::LetsObjectGo)
			{
				SpawnObject(C, static_cast<int8>(Wanted), Y, Column, Kind.Sprites[Barrel]);
				continue;
			}
			FShot* const Shot = FreeShot(C);
			if (Shot == nullptr)
			{
				continue;
			}
			const uint16 Sprite = Kind.Sprites[Barrel];
			*Shot = {static_cast<int16>(SpeedX < 0 ? Column - C.SpriteWidth(Sprite) : Column),
				static_cast<int16>(Y - (C.SpriteHeight(Sprite) >> 1)),
				static_cast<int8>(bBounces ? SpeedX + C.S.Player.SpeedX / 4 : SpeedX), Kind.SpeedsY[Barrel], 0,
				static_cast<int8>(bBounces ? 1 : 0), Sprite, static_cast<uint8>(Kind.Flags[Barrel] + Owner)};
			Shot->Owner = static_cast<uint8>(C.S.Turn);
			Shot->RowsRaised = static_cast<uint8>(Gun.SeenAbove);
			if (Gun.Ahead != 0 || Gun.Above != 0)
			{
				PutToEnd(C, *Shot, Gun.Ahead, Gun.Above);
			}
		}
		C.PlaySoundAt(0x14, Kind.Sound);
	}

	int8 AimAtPlayer(FPlayContext& C, bool bMayFire, uint8 KindNumber, int32 Direction, int32 Y, int32 Column)
	{
		const FPlayer& Player = C.S.Player;
		const FShotKind& Kind = C.ShotKind(KindNumber);
		if (Player.Y < Y)
		{
			const int32 Ahead = Column - Player.Column;
			return static_cast<int8>(Ahead < -0x28 ? 1 : Ahead > 0x28 ? -1 : Direction);
		}
		const uint8 Side = Kind.Spread == AllOneWay && Direction != 0 ? DirectionBit : 0;
		const int32 Drop = Player.Y - Y;
		std::array<int32, 2> Lands{};
		for (std::size_t Barrel = 0; Barrel < Lands.size(); ++Barrel)
		{
			const int8 SpeedX = Kind.SpeedsX[Barrel];
			const int8 SpeedY = Kind.SpeedsY[Barrel];
			if (SpeedY != 0)
			{
				Lands[Barrel] = static_cast<int16>(static_cast<int16>(Drop * SpeedX) / SpeedY);
			}
			const int32 Place = Column + Lands[Barrel];
			if (!bMayFire || Kind.Sprites[Barrel] == 0 || (static_cast<uint8>(SpeedX) & Side) != static_cast<uint8>(Side & Direction))
			{
				continue;
			}
			FShot* const Shot = FreeShot(C);
			if (Shot != nullptr && Player.Column < Place && Place < Player.Column + 10)
			{
				// Neither the bounces nor the life of the shot that had the place before are cleared.
				Shot->X = static_cast<int16>(Column);
				Shot->Y = static_cast<int16>(Y);
				Shot->SpeedX = SpeedX;
				Shot->SpeedY = SpeedY;
				Shot->Sprite = Kind.Sprites[Barrel];
				Shot->Flags = static_cast<uint8>(Kind.Flags[Barrel] + KindNumber);
			}
		}
		const auto Off = [&](std::size_t Barrel) { return static_cast<int16>((Column + Lands[Barrel] - (Player.Column + 4)) / 2); };
		const int16 Nearest = Magnitude(Off(1)) < Magnitude(Off(0)) ? Off(1) : Off(0);
		return static_cast<int8>(Nearest > 1 ? -1 : Nearest < -1 ? 1 : -Nearest);
	}

	void StepShots(FPlayContext& C)
	{
		for (uint8& Flash : C.S.ObjectFlash)
		{
			if (Flash != 0)
			{
				--Flash;
			}
		}
		for (std::size_t Index = 0; Index < C.S.Shots.size(); ++Index)
		{
			FShot& Shot = C.S.Shots[Index];
			if (Shot.Sprite != 0)
			{
				C.ShowsNow(ShownBy::FirstShot + static_cast<int32>(Index));
				StepShot(C, Shot);
			}
		}
		C.GiveTurn(0);
	}
}
