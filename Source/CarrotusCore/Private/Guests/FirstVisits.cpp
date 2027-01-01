#include "FirstRegion.h"
#include "FirstStep.h"
#include "GuestGround.h"
#include "Guests/WeaponPairs.h"
#include "Handover.h"
#include "Heights.h"
#include "Jazz1/Play/Player.h"
#include "Jazz2/Play/Players.h"

#include <algorithm>

// How players of the second game come to the first one's things, and what they take with them when they go.
namespace Carrotus::Guests
{
	using Jazz2::Pixel;

	namespace
	{
		constexpr int32 HealthOfHeart = 8;
		constexpr int32 MostHearts = 5;
		/** Enough for a step in which nothing may happen to somebody. */
		constexpr int16 SafeForNow = 2;
		constexpr Jazz1::FPoint NoCheckpoint{-1, -1};

		/** Where a thing of their own game would touch them too. */
		bool IsThere(const Jazz2::FPlayer& P) { return P.Health > 0 && P.DeathTime == 0 && P.Frame != 0; }

		bool IsSafe(const Jazz2::FPlayer& P) { return P.Invincible != 0 || P.Blinking != 0 || P.SugarRush != 0 || P.Dying > 0; }

		int16 Near(int32 Value) { return static_cast<int16>(std::clamp(Value, -0x7000, 0x7000)); }

		/** The view of the original's size in the middle of what the player sees. */
		void PointCamera(Jazz1::FCamera& Camera, const Jazz2::FPlayWorld& World, const Jazz2::FPlayer& P, const FFirstRegion& Region)
		{
			const int32 ExtraRows = std::max(World.ViewHeight, Jazz1::PlayHeight) - Jazz1::PlayHeight;
			Camera.X = Near((P.CameraX >> 16) + (World.ViewWidth - Jazz1::PictureWidth) / 2 - Region.Left());
			Camera.Y = Near((P.CameraY >> 16) + ExtraRows / 2 - Region.Top());
			Camera.Column = static_cast<int16>(Camera.X >> 2);
		}

		/** The second game's weapon somebody gets shots for. What has no pair there blows up all there is, as TNT nearly does. */
		int32 WeaponFor(std::size_t First)
		{
			constexpr int32 Tnt = 6;
			const int32 Weapon = SecondWeaponOf(static_cast<uint8>(First));
			return Weapon == NoPair ? Tnt : Weapon;
		}
	}

	void FRegionStep::Arrive(int32 Index)
	{
		const auto Place = static_cast<std::size_t>(Index);
		const Jazz2::FPlayer& P = PlayerOf(Index);
		const FFirstVisitor& Visitor = VisitorOf(Index);
		Jazz1::FOwnState& Own = S.Of(Index);
		Jazz1::FPlayer& Now = Own.Player;
		bAreNear[Place] = P.bPlays && (IsInSight(C.World, Region, P) || (IsHomeOf(Index) && HasCompanions(Now)));
		Now.bOut = !bAreNear[Place] || !IsThere(P);
		PointCamera(Own.Camera, C.World, P, Region);

		Now.X = static_cast<int16>((P.X >> 16) - AsideOfCorner - Region.Left());
		Now.Y = static_cast<int16>((P.Y >> 16) - BelowCorner - Region.Top());
		Now.Column = static_cast<int16>(Now.X >> 2);
		Now.SpeedX = PixelsOf(P.SpeedX);
		Now.SpeedY = PixelsOf(P.bRoomBelow ? P.SpeedY : std::min(P.SpeedY, 0));
		Now.bFacesRight = P.Direction > 0;
		Now.JumpLeft = 0;
		Now.bJumping = P.SpeedY < 0 && P.Spring == 0;
		Now.bCrouches = P.CrouchTime > 0;
		const std::size_t LeftMove = Now.bCrouches ? Jazz1::PlayerMove::CrouchLeft : Jazz1::PlayerMove::StandLeft;
		Now.Animations = Things.World.Level.PlayerAnimations[0];
		Now.Animation = Now.Animations[LeftMove + (Now.bFacesRight ? 1 : 0)];
		Now.Frame = 0;

		Now.bHurt = false;
		Now.bThrown = false;
		Now.SafeTime = IsSafe(P) ? SafeForNow : int16{0};
		Now.BlinkTime = IsSafe(P) ? int16{1} : int16{0};
		Now.FullHealth = MostHearts * HealthOfHeart;
		Now.Health = static_cast<int16>(P.Health * HealthOfHeart);
		Now.Lives = 0;
		Now.Score = 0;
		Now.JumpSpeed = 0;
		Now.bRapidFire = false;
		Now.Weapon = 0;
		Now.Ammo.fill(0);
		Now.FastFeet = static_cast<int16>(Visitor.FastFeet);
		Now.Flying = P.Riding == Jazz2::FPlayer::RidesAirboard || P.Riding == Jazz2::FPlayer::Flies ? Jazz1::LastingEffect : int16{0};
		Now.Checkpoint = NoCheckpoint;
		Region.Blows[Place].Follow(Visitor.bStruck || IsStriking(P) || P.SugarRush != 0);
		Given[Place] = {Now.X, Now.Y, Now.SpeedX, Now.Health, false};
	}

	void FRegionStep::TakeSafety()
	{
		Jazz1::FPlayer& Now = S.Player;
		if (Now.SafeTime > SafeForNow)
		{
			PlayerOf(S.Turn).Invincible = Now.SafeTime;
			Now.SafeTime = SafeForNow;
			Now.BlinkTime = 1;
		}
	}

	void FRegionStep::TakeGifts(int32 Index)
	{
		const Jazz1::FPlayer& Now = S.Of(Index).Player;
		Jazz2::FPlayer& P = PlayerOf(Index);
		if (Now.Score != 0 && !C.World.IsVersus())
		{
			P.Score += static_cast<int32>(Now.Score);
			Jazz2::AddPoints(C, P.X, P.Y, static_cast<int32>(Now.Score));
		}
		P.Lives += Now.Lives;
		// They may have lost some besides, which their own game takes.
		if (const int32 More = (Now.Health - Given[static_cast<std::size_t>(Index)].Health) / HealthOfHeart; More > 0)
		{
			P.Health = std::max(P.Health, std::min(P.Health + More, C.World.Mode == Jazz2::EGameMode::CaptureTheFlag ? 3 : MostHearts));
		}
		for (std::size_t First = 1; First < Jazz1::FirstLentWeapon; ++First)
		{
			if (Now.Ammo[First] != 0)
			{
				Jazz2::TakeShots(C, P, WeaponFor(First), Now.Ammo[First]);
			}
		}
		constexpr int32 WaitOfFirst = 0x0f;
		for (int32 Wait = Now.RapidFireWait; Now.bRapidFire && Wait <= WaitOfFirst; ++Wait)
		{
			Jazz2::FireFaster(P);
		}
		if (Now.JumpSpeed < 0)
		{
			P.JumpSpeed = RaisedJump(P.JumpSpeed, -Now.JumpSpeed);
		}
		VisitorOf(Index).FastFeet = Now.FastFeet;
		const bool bFlew = P.Riding == Jazz2::FPlayer::RidesAirboard || P.Riding == Jazz2::FPlayer::Flies;
		if (Now.Flying == 0 && bFlew)
		{
			P.Riding = Jazz2::FPlayer::RidesNothing;
		}
		else if (Now.Flying != 0 && P.Riding == Jazz2::FPlayer::RidesNothing)
		{
			P.Riding = Jazz2::FPlayer::RidesAirboard;
		}
	}

	void FRegionStep::HeedSigns(int32 Index)
	{
		const Jazz2::FPlayer& P = PlayerOf(Index);
		if (S.End.Phase != Jazz1::EEndPhase::None && S.End.Finisher == Index)
		{
			Jazz2::EndLevelAt(C, P, Jazz2::EDestination::Next);
		}
		else if (S.LeaveTime != 0 && !S.Of(Index).Player.bOut)
		{
			Jazz2::EndLevelAt(C, P, C.World.Level.SecretLevel.empty() ? Jazz2::EDestination::Next : Jazz2::EDestination::SecretLevel);
		}
		// It is there for one of them alone, and so it counts for all.
		if (const Jazz1::FPoint Place = S.Of(Index).Player.Checkpoint; Index == 0 && Place.X != NoCheckpoint.X)
		{
			KeepPlaceForAll(C, (Place.X + Region.Left() + AsideOfCorner) * Pixel, (Place.Y + Region.Top() + BelowCorner) * Pixel);
		}
	}

	void FRegionStep::Depart(int32 Index, FDone& Done)
	{
		TakeGifts(Index);
		HeedSigns(Index);
		const FGiven& Was = Given[static_cast<std::size_t>(Index)];
		const Jazz1::FPlayer& Now = S.Of(Index).Player;
		Jazz2::FPlayer& P = PlayerOf(Index);
		// At the end of a level the first game brings the others to who has reached it.
		if (Now.bOut || S.End.Phase != Jazz1::EEndPhase::None)
		{
			return;
		}
		P.X += (Now.X - Was.X) * Pixel;
		P.Y += (Now.Y - Was.Y) * Pixel;
		P.SpeedX += (Now.SpeedX - Was.SpeedX) * Pixel;
		// A fan that was left behind goes on lifting for a while.
		const bool bLifted = Was.bWasPushed && !Now.bPushed && Now.PushY < 0;
		if (Now.JumpLeft < 0 || bLifted)
		{
			ThrowUp(P, Now.JumpLeft < 0 ? -Now.JumpLeft : -Now.PushY * 4, C.S.Steps);
		}
		if (Now.bPushed)
		{
			PushAlong(P, Now, S.Step);
		}
		Done.bPushed = Done.bPushed || Now.bPushed;
		Done.bCarried = Done.bCarried || Now.bOnPlatform || Now.bOnBridge;
	}
}
