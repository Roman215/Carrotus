#include "Handover.h"
#include "Heights.h"
#include "Jazz1/Play/Player.h"
#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/PlayerActions.h"
#include "RabbitGuest.h"
#include "RabbitState.h"

#include <algorithm>
#include <utility>

namespace Carrotus::Guests
{
	using Jazz2::Pixel;
	namespace Pose = Jazz2::Pose;
	namespace PlayKey = Jazz1::PlayKey;

	namespace
	{
		/** A weapon that raises the arm once for each press. */
		constexpr int32 WeaponInHand = 3;
	}

	/** The first game's jumps go up by a speed that falls by one every other step; here one is found that rises as high. */
	int32 FRabbitGuest::SpeedOfJump(int32 JumpSpeed)
	{
		constexpr int32 RunningStart = 3;
		constexpr int32 FastestJump = 5;
		if (JumpSpeed != JumpOfLevel)
		{
			JumpOfLevel = JumpSpeed;
			JumpHere = std::max(SpeedToJump(HeightOfRise(RunningStart - JumpSpeed, FastestJump)), -Fresh.JumpSpeed);
		}
		return JumpHere;
	}

	void FRabbitGuest::BeThrown()
	{
		Jazz2::FPlayer& P = Me();
		P.Dying = HurtTime;
		LetGo(P);
	}

	void FRabbitGuest::TakeKeys(const Jazz1::FPlayState& Play)
	{
		const auto IsDown = [&Play](uint16 Key) { return (Play.KeysDown & Key) != 0; };
		Jazz2::FPlayerInput& Input = Me().Input;
		Input = {};
		Input.X = static_cast<int8>(SideOf(Play, PlayKey::Left, PlayKey::Right));
		Input.Y = static_cast<int8>(SideOf(Play, PlayKey::Up, PlayKey::Down));
		Input.bJump = IsDown(PlayKey::Jump);
		Input.bRun = IsDown(PlayKey::Run);
		Input.bFire = IsDown(PlayKey::Fire);
	}

	bool FRabbitGuest::Say(Jazz1::EGuestWord Word)
	{
		const bool bHasOne = HasWord(Character, Word);
		Words[static_cast<std::size_t>(Word)] = Words[static_cast<std::size_t>(Word)] || bHasOne;
		return bHasOne;
	}

	bool FRabbitGuest::LeapInStage()
	{
		if (Character == Jazz2::Character::FirstJazz)
		{
			return false;
		}
		++Ground.State.Steps;
		Ground.State.Random.Deal(Ground.World.Tables.Luck, static_cast<uint32>(Ground.State.Steps));
		Jazz2::FStepContext C = Context();
		const Jazz2::FSoundOrder Order{.Sample = Jazz2::JumpSoundOf(C, Me()), .Volume = Jazz2::JumpSoundVolume};
		Voice.Take({&Order, 1});
		return true;
	}

	void FRabbitGuest::MakeHeard(Jazz2::FStepContext& C)
	{
		for (const Jazz1::EGuestWord Word : {Jazz1::EGuestWord::Hurt, Jazz1::EGuestWord::Leap, Jazz1::EGuestWord::Eat, Jazz1::EGuestWord::Cheer})
		{
			if (std::exchange(Words[static_cast<std::size_t>(Word)], false))
			{
				SayWord(C, Me(), Word);
			}
		}
	}

	/** What stands under the player, what they ride and how fast their feet are. */
	void FRabbitGuest::Hold(const Jazz1::FPlayState& Play)
	{
		constexpr int32 FullRun = 0x20;
		const Jazz1::FPlayer& Now = Play.Player;
		Jazz2::FPlayer& P = Me();
		Carry(P, Now.bOnPlatform || Now.bOnBridge, OnLevelsOwn);
		if (Now.Flying == Jazz1::LastingEffect)
		{
			P.Riding = Jazz2::FPlayer::RidesAirboard;
		}
		else if (P.Riding == Jazz2::FPlayer::RidesAirboard)
		{
			P.Riding = Jazz2::FPlayer::RidesNothing;
		}
		if (Now.FastFeet != 0)
		{
			P.RunCharge = FullRun;
		}
		P.JumpSpeed = -SpeedOfJump(Now.JumpSpeed);
	}

	void FRabbitGuest::TakeOver(Jazz2::FStepContext& C, const Jazz1::FPlayState& Play)
	{
		const Jazz1::FPlayer& Now = Play.Player;
		Jazz2::FPlayer& P = Me();
		P.X += (Now.X - Given.X) * Pixel;
		P.Y += (Now.Y - Given.Y) * Pixel;
		TakeKeys(Play);

		// A fan that was left behind goes on lifting for a while.
		const bool bLifted = Given.bPushed && !Now.bPushed && Now.PushY < 0;
		if (Now.bThrown && !Given.bThrown)
		{
			BeThrown();
		}
		else if (!Now.bThrown)
		{
			P.Dying = 0;
			P.SpeedX += (Now.SpeedX - Given.SpeedX) * Pixel;
			if (Now.JumpLeft < 0 || bLifted)
			{
				ThrowUp(P, Now.JumpLeft < 0 ? -Now.JumpLeft : -Now.PushY * 4, C.S.Steps);
			}
		}
		MakeHeard(C);
		Now.bPushed ? PushAlong(P, Now, Play.Step) : EndPush(P);
		Hold(Play);

		if (Jazz2::Shows(C, P, Pose::Dies))
		{
			P.AnimationHolds = 0;
		}
		P.Health = Fresh.Health;
		P.Invincible = 0;
		P.Blinking = Jazz1::IsBlinking(Now) ? 2 : 0;
		if (Arms.Fires(Now.Weapon))
		{
			Arms.Load(P, Now);
			return;
		}
		P.Ammo.fill(0);
		P.Weapon = WeaponInHand;
		P.FireDelay = Fresh.FireDelay;
		P.bFiredOnce = !Now.bFiredNow;
		if (P.Input.bFire)
		{
			// The first game's weapons fire ahead only.
			P.Input.Y = std::max(P.Input.Y, int8{0});
			P.StickY = std::max(P.StickY, 0);
		}
	}

	void FRabbitGuest::GiveBack(Jazz1::FPlayState& Play)
	{
		const Jazz2::FPlayer& P = Me();
		Jazz1::FPlayer& Now = Play.Player;
		Now.X = static_cast<int16>((P.X >> 16) - AsideOfCorner);
		Now.Y = static_cast<int16>((P.Y >> 16) - BelowCorner);
		Now.Column = static_cast<int16>(static_cast<uint16>(Now.X) >> 2);
		Now.SpeedX = PixelsOf(P.SpeedX);
		Now.SpeedY = PixelsOf(P.bRoomBelow ? P.SpeedY : std::min(P.SpeedY, 0));
		Now.bFacesRight = P.Direction > 0;
		Now.JumpLeft = 0;
		Now.bJumping = P.SpeedY < 0 && P.Spring == 0;
		Now.bSwimJump = false;
		// Down again, or up on their feet: the first game goes by the ground, the second by its picture of the fall.
		Now.bThrown = Now.bThrown && P.Dying != 0;
		Given = {Now.X, Now.Y, Now.SpeedX, Now.bPushed, Now.bThrown};
	}

	void FRabbitGuest::SayLastWords(Jazz2::FStepContext& C, const Jazz1::FPlayState& Play)
	{
		constexpr int32 JazzWords = 0xc9;
		constexpr int32 LoriWords = 0xca;
		constexpr int32 SpazWords = 0xcb;
		constexpr int32 Loud = 0x80;
		if (Play.End.Phase != Jazz1::EEndPhase::None && !bSaidLastWords)
		{
			bSaidLastWords = true;
			C.PlaySoundAt(0, 0, Character == Jazz2::Character::Jazz ? JazzWords : Character == Jazz2::Character::Spaz ? SpazWords
				: Character == Jazz2::Character::Lori ? LoriWords : Ground.World.FirstJazz->EndSound, Loud);
		}
	}
}
