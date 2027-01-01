#include "Jazz1/Play/Contacts.h"

#include "Jazz1/Play/AnimationBytes.h"
#include "Jazz1/Play/Annex.h"
#include "Jazz1/Play/DropThrough.h"
#include "Jazz1/Play/Effects.h"
#include "Jazz1/Play/Objects.h"
#include "Jazz1/Play/Player.h"
#include "Jazz1/Play/Touch.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int16 SafeAfterHit = 0x78;

		bool IsInWallBlock(const FPlayContext& C)
		{
			const FPlayer& Player = C.S.Player;
			const uint32 Left = static_cast<uint16>(Player.Column) >> 3;
			const uint32 Right = static_cast<uint16>(Player.Column + 7) >> 3;
			const uint32 Top = static_cast<uint16>(Player.Y) >> 5;
			const uint32 Bottom = static_cast<uint16>(Player.Y + 0x1e) >> 5;
			return C.EventAt(Left, Top) == InWallEvent || C.EventAt(Right, Top) == InWallEvent || C.EventAt(Left, Bottom) == InWallEvent
				|| C.EventAt(Right, Bottom) == InWallEvent;
		}

		bool IsTube(const FEvent& Event)
		{
			return Event.Behaviour == ObjectBehaviour::TubeBehind || Event.Behaviour == ObjectBehaviour::TubeInFront;
		}

		void BePushed(FPlayContext& C, const FEvent& Event)
		{
			FPlayer& Player = C.S.Player;
			constexpr uint16 SoundLength = 0x1f;
			Player.IdleTime = 0;
			if (!Player.bPushed)
			{
				Player.PushStep = C.S.Step;
			}
			if (!Player.bPushed || (C.S.Step & SoundLength) == (Player.PushStep & SoundLength))
			{
				C.PlaySoundAt(PlaceOfSide(Player.bFacesRight), Event.Sound);
			}
			Player.bPushed = true;
			Player.PushX = Event.Direction;
			Player.PushY = static_cast<int16>(Event.B == 1 ? -Event.A : Event.A);
			if (IsTube(Event) && Player.PushX == 0)
			{
				Player.X = static_cast<int16>((Player.X + 0x10) & 0xffe0);
				Player.Column = static_cast<int16>(static_cast<uint16>(Player.X) >> 2);
			}
			Player.PushTakesOver = Event.C;
		}

		void StandOnPlatform(FPlayContext& C, int32 Index)
		{
			FPlayer& Player = C.S.Player;
			const FObject& Object = C.S.Objects[static_cast<std::size_t>(Index)];
			const FLoosePicture Picture = LoosePicture(C, Object.AnimationLeft, Object.Frame);
			// Who drops through one that moves is rid of it only below it or well away, or it would soon carry them again.
			const bool bIsLeft = Player.DropTime != 0 && Player.PlatformObject == Index;
			if (Player.DropTime == 0)
			{
				Player.PlatformObject = static_cast<int16>(Index);
			}
			const int32 Left = Picture.Column + Object.X;
			const int32 Top = Picture.Row + Object.Y;
			const int32 Width = C.SpriteWidth(Picture.Sprite) - 2;
			const int32 Aside = bIsLeft ? 8 : 0;
			const int32 Reach = bIsLeft ? 0x40 : 0x1e;
			if (Left >= Player.Column + 6 + Aside || Player.Column >= Left + Width + Aside || Player.Y >= Top + 5 || Top >= Player.Y + Reach)
			{
				return;
			}
			if (IsDroppedThrough(Player))
			{
				return;
			}
			Player.bOnPlatform = true;
			Player.Y = static_cast<int16>(Top - 0x1d);
			Player.PlatformEdge = static_cast<int16>(Player.Column < Left ? -1 : Left + Width < Player.Column + 5 ? 1 : 0);
		}

		/** Runs an enemy down behind a shield. */
		void Ram(FPlayContext& C, int32 Index)
		{
			FPlayer& Player = C.S.Player;
			FObject& Object = C.S.Objects[static_cast<std::size_t>(Index)];
			if (--Object.Health != 0)
			{
				return;
			}
			C.S.ObjectFlash[static_cast<std::size_t>(Index)] = 4;
			Player.Score += Object.Points;
			C.S.ObjectUsed[static_cast<std::size_t>(Index)] = 0;
			++Player.Kills;
			Object.Health = NoHealth;
			ClearTile(C, Object);
			const uint16 Sprite = LoosePicture(C, ShownAnimation(Object), Object.Frame).Sprite;
			const int32 SpeedX =
				Player.SpeedX == 0 ? -Object.Direction : Player.SpeedX < 1 ? Player.SpeedX / 4 - 1 : Player.SpeedX / 4 + 1;
			AddPiece(C, EPiece::Sprite, Sprite, SpeedX, -1, Object.Y, Object.X);
			if (Player.ShieldHits > 0)
			{
				--Player.ShieldHits;
			}
			else if (Player.SmallShield == LastingEffect)
			{
				Player.SmallShield = 0;
			}
			Object.FrameTimer = 0;
			Object.Frame = 0;
			C.PlaySoundAt(Object.X - C.S.Camera.Column, Object.Sound);
		}

		void Bounce(FPlayContext& C, const FObject& Object)
		{
			FPlayer& Player = C.S.Player;
			Player.LookTime = 0;
			Player.LookOffset = 0;
			// An object let go by another has the number of its own place here, and springs as that event says.
			Player.JumpLeft = C.Event(Object.Number).Direction;
			Player.Y = static_cast<int16>(Player.Y - 4);
			Player.bJumping = false;
			Player.bThrown = false;
			Player.IdleTime = 0;
			C.PlaySound(Object.Sound);
		}

		void Consume(FPlayContext& C, int32 Index)
		{
			FObject& Object = C.S.Objects[static_cast<std::size_t>(Index)];
			ClearTile(C, Object);
			Object.Health = NoHealth;
			C.S.ObjectUsed[static_cast<std::size_t>(Index)] = 0;
		}

		/** Near enough to the view of who blows everything up. */
		bool IsSeen(const FPlayContext& C, const FObject& Object)
		{
			constexpr int32 ColumnsAround = 0x10;
			constexpr int32 RowsAround = 0x40;
			const int32 Column = Object.X - C.ViewColumn();
			return Column >= -ColumnsAround && Column <= PictureWidth / PixelsPerColumn + C.ExtraColumns() + ColumnsAround && Object.Y >= C.ViewTop() - RowsAround
				&& Object.Y <= C.ViewBottom() + RowsAround;
		}

		void ShowDeath(FPlayContext& C, const FObject& Object)
		{
			const uint8 Death = Object.Direction < 0 ? Object.DeathLeft : Object.DeathRight;
			if (Death != 0)
			{
				AddEffect(C, 0, Death, Object.Y, Object.X);
			}
		}

		void ShowRising(FPlayContext& C, const FObject& Object)
		{
			if (Object.RisingAnimation != 0)
			{
				AddPiece(C, EPiece::Rising, Object.RisingAnimation, 0, 0, Object.Y, Object.X);
			}
		}

		bool IsGuise(const FObject& Object)
		{
			return Object.Kind >= ObjectKind::FirstGuise && Object.Kind <= ObjectKind::LastGuise;
		}

		/** What changes how the player moves, as a part of the level demands it: with several players it is there for each of them. */
		bool ChangesMoves(const FObject& Object)
		{
			return Object.Kind == ObjectKind::Board || Object.Kind == ObjectKind::LoseBoard || IsGuise(Object);
		}

		bool MovesThatWay(const FPlayContext& C, const FObject& Object)
		{
			const FPlayer& Player = C.S.Player;
			if (IsGuise(Object))
			{
				return Player.Animations == C.World.Level.PlayerAnimations[Object.Kind - std::size_t{ObjectKind::FirstGuise}];
			}
			const bool bHasBoard = Player.Flying != 0 && Player.Flying != FlyingGuise;
			return Object.Kind == ObjectKind::Board ? Player.Flying != 0 : !bHasBoard;
		}

		/** Touches what helps or hinders: things without health of their own. */
		void Use(FPlayContext& C, int32 Index)
		{
			FObject& Object = C.S.Objects[static_cast<std::size_t>(Index)];
			const bool bIsForAll = C.S.PlayerCount > 1;
			if (bIsForAll && ChangesMoves(Object))
			{
				if (!MovesThatWay(C, Object))
				{
					PickUp(C, Object);
				}
				return;
			}
			switch (Object.Kind)
			{
			case ObjectKind::Warp:
				C.S.Player.Score += Object.Points;
				C.Flash({0, 0x3f, 0x3f}, 0x0f, 0x0f);
				C.S.bWarps = true;
				C.S.WarpTo = {static_cast<int16>(Object.A << 5), static_cast<int16>(Object.B << 5)};
				break;
			case ObjectKind::Spring:
				Object.B = 1;
				Bounce(C, Object);
				if (Object.F == 1 && !bIsForAll)
				{
					Consume(C, Index);
				}
				break;
			case ObjectKind::QuietSpring:
				Bounce(C, Object);
				break;
			case ObjectKind::Hidden:
				if (Object.Health < 0)
				{
					ClearTile(C, Object);
					C.S.ObjectUsed[static_cast<std::size_t>(Index)] = 0;
				}
				break;
			case ObjectKind::WaterLevel:
				if (C.S.WaterRest < 0x7ff)
				{
					Consume(C, Index);
					ShowDeath(C, Object);
					C.PlaySoundAt(Object.X - C.S.Camera.Column, Object.Sound);
					ShowRising(C, Object);
					C.S.WaterGoal = Object.Y;
				}
				break;
			case ObjectKind::Boss:
				break;
			default:
				Consume(C, Index);
				ShowDeath(C, Object);
				ShowRising(C, Object);
				PickUp(C, Object);
				break;
			}
		}

		void TouchObject(FPlayContext& C, int32 Index)
		{
			if (MeetGuest(C, Index))
			{
				return;
			}
			const FPlayer& Player = C.S.Player;
			const FObject& Object = C.S.Objects[static_cast<std::size_t>(Index)];
			const bool bShielded = Player.ShieldHits > 0 || Player.SmallShield == LastingEffect;
			if (Player.SafeTime == 0 && bShielded && Object.Behaviour != ObjectBehaviour::BreakingBlock && Object.Kind == ObjectKind::Enemy)
			{
				Ram(C, Index);
			}
			else if (Object.Health < 1)
			{
				Use(C, Index);
			}
			else if (Object.Kind == ObjectKind::Enemy || Object.Kind == ObjectKind::Boss)
			{
				HurtPlayer(C);
			}
		}

		/** A level has a sound of its own for who has a bird, but that is Jazz's voice too. */
		void CryOut(FPlayContext& C, uint8 Sound)
		{
			if (!C.GuestSays(EGuestWord::Hurt))
			{
				C.PlaySoundAt(PlaceOfSide(C.S.Player.bFacesRight), Sound);
			}
		}
	}

	void ScareBird(FPlayer& Player)
	{
		Player.Bird = -1;
		FPoint Way = Player.BirdTrail[static_cast<std::size_t>(Player.BirdPlace)];
		for (std::size_t Count = 0; Count < Player.BirdTrail.size(); ++Count)
		{
			Player.BirdPlace = static_cast<int16>((Player.BirdPlace + 1) & 0x1f);
			Player.BirdTrail[static_cast<std::size_t>(Player.BirdPlace)] = Way;
			Way.X = static_cast<int16>(Way.X - 4);
			Way.Y = static_cast<int16>(Way.Y - 2);
		}
	}

	bool LoseShield(FPlayer& Player)
	{
		if (Player.SmallShield != 0)
		{
			Player.SmallShield = 0;
			return true;
		}
		if (Player.ShieldHits > 0)
		{
			--Player.ShieldHits;
			return true;
		}
		return false;
	}

	void HurtPlayer(FPlayContext& C)
	{
		FPlayer& Player = C.S.Player;
		if (Player.Dying != 0 || Player.RespawnWait >= 1 || Player.SafeTime != 0 || Player.bHurt || C.S.LeaveTime != 0
			|| (C.Guest != nullptr && C.Guest->TakeHurt()))
		{
			return;
		}
		C.Out.bHurt = true;
		if (Player.ShieldHits < 1)
		{
			Player.bHurt = true;
			Player.JumpLook = 10;
			Player.IdleTime = 0;
			Player.bThrown = true;
			Player.bThrownRight = Player.bFacesRight;
			Player.SpeedX = Player.bFacesRight ? -4 : 4;
			Player.JumpLeft = -5;
			Player.bJumping = false;
		}
		Player.SafeTime = SafeAfterHit;
		Player.BlinkTime = SafeAfterHit + 1;
		if (Player.Bird != 0)
		{
			CryOut(C, C.World.Level.BirdHurtSound);
			ScareBird(Player);
		}
		else if (C.Annex != nullptr && C.Annex->LosesBird(C.S.Turn))
		{
			CryOut(C, C.World.Level.BirdHurtSound);
		}
		else if (!LoseShield(Player))
		{
			Player.Health = static_cast<int16>(Player.Health - 8);
			CryOut(C, C.World.Level.HurtSound);
		}
	}

	void FeelGround(FPlayContext& C)
	{
		FPlayer& Player = C.S.Player;
		const auto IsFreeAt = [&](int32 Rows, int32 Columns) { return C.IsFreeToPlayer(Player.Y + Rows, Player.Column + Columns); };
		const auto IsFreeBelow = [&](int32 Rows) { return IsFreeAt(Rows, 3) && IsFreeAt(Rows, 5); };
		Player.bLeftEdgeFree = IsFreeAt(0x1f, 3) && IsFreeAt(0x28, 3);
		Player.bRightEdgeFree = IsFreeAt(0x1f, 5) && IsFreeAt(0x28, 5);
		const bool bGuestStands = C.ShowsGuest() && C.Guest->Stands() && Player.DropTime == 0;
		Player.bCanFall = !Player.bOnPlatform && !Player.bOnBridge && !bGuestStands && IsFreeBelow(0x1f);
		Player.bClearBelow = Player.bCanFall && IsFreeBelow(0x22);
		Player.bHighAbove = Player.bCanFall && IsFreeBelow(0x28);
	}

	void TouchBlocks(FPlayContext& C)
	{
		FPlayer& Player = C.S.Player;
		StepDrop(C);
		FeelGround(C);
		Player.bCanRise = C.IsFree(Player.Y, Player.Column + 3) && C.IsFree(Player.Y, Player.Column + 5);
		Player.bInWall = Player.Y > 0 && IsInWallBlock(C);
		Player.bCanRise = Player.bCanRise || Player.bInWall;

		Player.TouchedEvent = C.EventAt(static_cast<uint16>(Player.Column + 3) >> 3, static_cast<uint16>(Player.Y + 0x13) >> 5);
		const FEvent& Event = C.Event(Player.TouchedEvent);
		if ((!Player.bCanFall && Event.Kind == ObjectKind::Belt) || Event.Kind == ObjectKind::Fan || IsTube(Event))
		{
			BePushed(C, Event);
			return;
		}
		if (Player.bPushed && Player.PushY < 0)
		{
			Player.bCanRise = true;
			Player.bJumping = false;
			Player.SpeedY = static_cast<int16>(Player.PushY << 2);
		}
		Player.bPushed = false;
	}

	void TouchSpikes(FPlayContext& C)
	{
		const FPlayer& Player = C.S.Player;
		if (Player.SafeTime != 0 || Player.Y <= 0)
		{
			return;
		}
		for (const int32 X : {Player.X + 10, Player.X + 0x14})
		{
			for (const int32 Y : {int32{Player.Y}, Player.Y + 0x1b})
			{
				if (C.EventAt(static_cast<uint16>(X) >> 5, static_cast<uint16>(Y) >> 5) == SpikesEvent)
				{
					HurtPlayer(C);
					return;
				}
			}
		}
	}

	void TouchObjects(FPlayContext& C)
	{
		FPlayer& Player = C.S.Player;
		Player.bOnPlatform = false;
		const FBox Box = PlayerBox(C);
		for (int32 Index = 0; Index < ObjectCount; ++Index)
		{
			const FObject& Object = C.S.Objects[static_cast<std::size_t>(Index)];
			if (C.S.ObjectUsed[static_cast<std::size_t>(Index)] == 0)
			{
				continue;
			}
			if (Object.Kind == ObjectKind::Platform)
			{
				if (!Player.bOnPlatform)
				{
					StandOnPlatform(C, Index);
				}
			}
			else if (Object.Health < 0 || BoxTouchesObject(C, Box, Object.Frame, Object.Y, Object.X, ShownAnimation(Object)))
			{
				TouchObject(C, Index);
			}
		}
	}

	void BlowUpAll(FPlayContext& C)
	{
		FPlayState& S = C.S;
		constexpr std::array<FPoint, 6> Blasts{{{0, -0x1e}, {-6, -10}, {6, -10}, {-6, 10}, {6, 10}, {0, 0x1e}}};
		const uint8 Blast = static_cast<uint8>(S.Player.BlastAnimation);
		for (const FPoint& Place : Blasts)
		{
			AddEffect(C, FPicture::InFront, Blast, S.Player.Y + Place.Y, S.Player.Column + Place.X);
		}
		S.Camera.ShakeTime = 10;
		C.Out.Blast = 1.0f;
		for (int32 Index = 0; Index < ObjectCount; ++Index)
		{
			FObject& Object = S.Objects[static_cast<std::size_t>(Index)];
			const bool bIsSeen = S.PlayerCount == 1 || IsSeen(C, Object);
			if (S.ObjectUsed[static_cast<std::size_t>(Index)] == 0 || Object.Health <= 0 || !bIsSeen)
			{
				continue;
			}
			S.ObjectFlash[static_cast<std::size_t>(Index)] = 4;
			S.ObjectFrozen[static_cast<std::size_t>(Index)] = 0;
			Object.Health = static_cast<int8>(Object.Health > 1 ? Object.Health - 2 : 0);
			if (Object.Health == 0)
			{
				DefeatObject(C, Index, {Blast, Object.Y, Object.X, Object.X, 1});
			}
			else if (!DamageBlock(C, Object))
			{
				AddEffect(C, 0, Blast, Object.Y, Object.X);
			}
		}
		if (C.Annex != nullptr)
		{
			C.Annex->BlowUpAll(C);
		}
		C.FadeTo(EFadeTo::Blast, 0x0f);
		S.WarpWait = 0x0e;
	}
}
