#include "RabbitGuest.h"

#include "Jazz1/Play/Player.h"
#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/PlayerActions.h"
#include "Jazz2/Play/PlayerSpeeds.h"
#include "RabbitState.h"

#include <algorithm>

// A guest who goes the first game's way.
namespace Carrotus::Guests
{
	using Jazz2::Pixel;
	namespace Pose = Jazz2::Pose;
	namespace PlayKey = Jazz1::PlayKey;

	namespace
	{
		/** The body lies there, or fades. */
		bool HasEnded(const Jazz1::FPlayer& Now)
		{
			return (Now.Dying != 0 && !Now.bThrown) || Now.RespawnWait > 0;
		}
	}

	void FRabbitGuest::ShowDeath(Jazz2::FStepContext& C, const Jazz1::FPlayWorld& Level, const Jazz1::FPlayer& Now)
	{
		constexpr int32 StepsOfFrame = 8;
		constexpr int32 UsualPace = 6;
		Jazz2::FPlayer& P = Me();
		if (!Jazz2::Shows(C, P, Pose::Dies))
		{
			// It is over when Jazz's would be.
			const int32 Steps = Level.Level.Animations[Now.Animations[Jazz1::PlayerMove::Death]].FrameCount * StepsOfFrame;
			const int32 Frames = std::max(C.FrameCount(C.AnimationOf(Character, Pose::Dies)), 1);
			P.AnimationHolds = 0;
			Jazz2::ShowOnce(C, P, Pose::Dies, std::clamp(Steps / Frames - 1, 0, UsualPace));
		}
		P.AnimationHolds = 1;
		Jazz2::PlayDeathSounds(C, P);
		Jazz2::StepAnimation(C, P);
	}

	/** A board turns round with who rides it, which takes its time; the first game's just faces the other way. */
	void FRabbitGuest::TurnBoard(const Jazz1::FPlayer& Now)
	{
		constexpr int32 Turned = 0x0e;
		Jazz2::FPlayer& P = Me();
		const bool bRides = Now.Flying == Jazz1::LastingEffect && bIsSeenNow;
		const int8 Wanted = Now.bFacesRight ? int8{1} : int8{-1};
		if (!bRides || P.Riding != Jazz2::FPlayer::RidesAirboard)
		{
			P.BoardTurn = Turned;
		}
		else if (P.BoardTurn < Turned)
		{
			P.BoardTurn = P.BoardTurn > 1 ? P.BoardTurn - 1 : Turned;
		}
		else if (P.Direction != Wanted)
		{
			P.BoardTurn = Turned - 1;
		}
		P.Riding = bRides ? Jazz2::FPlayer::RidesAirboard : Jazz2::FPlayer::RidesNothing;
		P.Direction = P.BoardTurn < Turned ? P.Direction : Wanted;
	}

	/** Makes the guest one who does by their own rules what the first game lets them do, so that they can show it. */
	void FRabbitGuest::BeLed(const Jazz1::FPlayState& Play)
	{
		constexpr int32 FullRun = 0x20;
		constexpr int32 CrouchesNow = 5;
		constexpr int32 StompedLongAgo = 0x56;
		const Jazz1::FPlayer& Now = Play.Player;
		Jazz2::FPlayer& P = Me();
		const bool bInAir = Now.bCanFall && (Now.SpeedY < 0 || Now.bHighAbove);
		P.X = Fresh.X + Now.X * Pixel;
		P.Y = Fresh.Y + Now.Y * Pixel;
		// They land as hard as they came down.
		P.WantedSpeedY = bInAir ? 0 : P.SpeedY;
		P.SpeedX = Now.SpeedX * Pixel;
		P.SpeedY = bInAir || P.bUnderWater ? Now.SpeedY * Pixel : 0;
		LetGo(P);
		// The key that leads down through a floor is not yet one for a stomp.
		P.Stomp = Now.DropTime != 0 ? Jazz2::FPlayer::NoStomp : StompedLongAgo;
		P.StandsHow = 0;
		P.PushX = 0;
		P.PushY = 0;
		P.Weightless = 0;
		P.bDoubleJumped = false;
		P.Spring = bInAir && Now.SpeedY < 0 && !Now.bJumping ? 1 : 0;
		P.TubeTime = Now.bPushed && Now.PushTakesOver != 0 ? 1 : 0;
		P.RunCharge = Now.FastFeet != 0 ? FullRun : 0;
		P.Blinking = Jazz1::IsBlinking(Now) ? 2 : 0;
		P.Dying = !Now.bThrown ? 0 : Given.bThrown ? P.Dying : HurtTime;

		TakeKeys(Play);
		const Jazz2::FPlayerInput& Input = P.Input;
		P.StickX = Input.X;
		// Led by the first game they fire ahead only, as its player does.
		P.StickY = Input.bFire ? std::max(Input.Y, int8{0}) : Input.Y;
		P.IdleTime = Input.X == 0 && Input.Y == 0 && !Input.bFire && !Input.bJump && !Input.bRun ? P.IdleTime + 1 : 0;
		P.AnimationHolds = P.IdleTime == 0 && P.Dying == 0 ? 0 : P.AnimationHolds;
		// Whoever slides the other way still does not run.
		P.AccelerationX = Input.X * Now.SpeedX < 0 ? 0 : Input.X;
		P.bRoomLeft = Input.X >= 0 || Now.SpeedX != 0;
		P.bRoomRight = Input.X <= 0 || Now.SpeedX != 0;
		P.bRoomAbove = true;
		P.bRoomBelow = bInAir;
		P.CrouchTime = Now.bCrouches ? std::max(P.CrouchTime, CrouchesNow) : 0;
		P.AtEdge = !bInAir && Now.SpeedX == 0 && Jazz1::IsOnEdge(Now) ? std::max(P.AtEdge, 1) : 0;
		P.Aim = 0;
		PullTrigger(Now);
	}

	void FRabbitGuest::PullTrigger(const Jazz1::FPlayer& Now)
	{
		/** A key let go keeps the next shot no longer than this. */
		constexpr int32 SoonAgain = 5;
		Jazz2::FPlayer& P = Me();
		P.FireDelay = Fresh.FireDelay;
		if (Arms.Fires(Now.Weapon))
		{
			Arms.Load(P, Now);
			P.SinceFire = P.Input.bFire ? P.SinceFire : std::max(P.SinceFire, P.FireDelay - SoonAgain);
		}
		P.SinceFire = Now.bFiredNow ? 0 : P.SinceFire + 1;
	}

	/** Moves the weapon with who carries it, of whom nothing else is seen or heard. */
	void FRabbitGuest::GoUnseen(Jazz2::FStepContext& C)
	{
		const auto Sounds = C.S.Sounds;
		Me().bUnderWater = Me().Y > C.S.WaterLevel;
		Jazz2::AnimatePlayer(C, 0);
		C.S.Sounds = Sounds;
	}

	void FRabbitGuest::Follow(const Jazz1::FPlayWorld& Level, Jazz1::FPlayState& Play)
	{
		Jazz2::FStepContext C = BeginStep(Level, Play);
		Jazz1::FPlayer& Now = Play.Player;
		Jazz2::FPlayer& P = Me();
		LeaveThings();
		BeLed(Play);
		TurnBoard(Now);
		MakeHeard(C);
		bStands = false;
		Blows.bStrikes = false;
		if (const int32 Side = SideOf(Play, PlayKey::Left, PlayKey::Right); Side == 0 || FitsAt(Now.X + Side, Now.Y))
		{
			StepsStopped = 0;
		}
		if (IsSeen())
		{
			SayLastWords(C, Play);
		}
		if (!bIsSeenNow)
		{
			GoUnseen(C);
		}
		else if (HasEnded(Now))
		{
			P.Blinking = 0;
			ShowDeath(C, Level, Now);
		}
		else
		{
			P.AnimationHolds = Jazz2::Shows(C, P, Pose::Dies) ? 0 : P.AnimationHolds;
			Jazz2::EnterWater(C, P);
			Jazz2::AnimatePlayer(C, 0);
		}
		if (Things != nullptr && !HasEnded(Now))
		{
			Jazz2::FeelSpikes(C, 0);
		}
		if (Arms.Fires(Now.Weapon) && !HasEnded(Now) && !Now.bThrown)
		{
			Jazz2::StepWeapon(C, 0);
			Arms.Unload(P, Now);
		}
		EndStep(C, Level, Now);
		Given = {Now.X, Now.Y, Now.SpeedX, Now.bPushed, Now.bThrown};
	}
}
