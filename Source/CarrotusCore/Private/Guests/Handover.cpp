#include "Handover.h"

#include "Heights.h"
#include "Jazz2/Play/PlayerActions.h"
#include "Jazz2/Play/PlayerContacts.h"

#include <algorithm>
#include <cstdlib>

namespace Carrotus::Guests
{
	using Jazz2::Pixel;
	using Jazz2::FPlayer;
	namespace Character = Jazz2::Character;

	namespace
	{
		/** What Lori calls out on a pole in her own game. */
		constexpr int32 ShoutOfLori = 0x133;

		/** A step nearer to Wanted, by no more than By. */
		int32 Towards(int32 Now, int32 Wanted, int32 By)
		{
			return Now + std::clamp(Wanted - Now, -By, By);
		}

		bool IsStomping(const FPlayer& P)
		{
			constexpr int32 FastFall = 6 * Pixel;
			return P.Stomp < FPlayer::NoStomp && P.SpeedY > FastFall;
		}

		/** What a whole carrot makes them say in their own game, where only munching is heard of Lori. */
		int32 SoundOfEating(const FPlayer& P)
		{
			constexpr int32 OfJazz = 0x115;
			constexpr int32 OfSpaz = 0x1b0;
			return P.Character == Character::Lori ? ShoutOfLori : P.Character == Character::Spaz ? OfSpaz : OfJazz;
		}

		/** What they call out on a pole in their own game. */
		int32 SoundOfCheer(Jazz2::FStepContext& C, const FPlayer& P)
		{
			constexpr std::array<int32, 3> OfSpaz{0x1b8, 0x1b6, 0x1b2};
			return P.Character == Character::Lori ? ShoutOfLori : OfSpaz[C.Random() % OfSpaz.size()];
		}
	}

	int16 PixelsOf(int32 Speed)
	{
		return static_cast<int16>(Speed < 0 ? -((Pixel - 1 - Speed) / Pixel) : (Speed + Pixel - 1) / Pixel);
	}

	bool IsStriking(const FPlayer& P)
	{
		return Jazz2::IsInSpecialMove(P) || IsStomping(P);
	}

	Jazz1::EGuestTouch TouchOf(FBlows& Blows, const FPlayer& P, int32 Object, bool bInIce, int32 Step)
	{
		constexpr int32 SafeAfterStrike = 0x23;
		if (bInIce && !Blows.bStrikes)
		{
			return std::abs(P.SpeedX) > Jazz2::RamsIceFrom ? Jazz1::EGuestTouch::Strikes : Jazz1::EGuestTouch::Passes;
		}
		const auto Index = static_cast<std::size_t>(Object);
		if (Blows.bStrikes && Blows.StruckBy[Index] != Blows.Number)
		{
			Blows.StruckBy[Index] = Blows.Number;
			Blows.SafeUntil[Index] = Step + SafeAfterStrike;
			return Jazz1::EGuestTouch::Strikes;
		}
		return Blows.bStrikes || Step < Blows.SafeUntil[Index] ? Jazz1::EGuestTouch::Passes : Jazz1::EGuestTouch::Hurts;
	}

	void PushAlong(FPlayer& P, const Jazz1::FPlayer& Now, uint16 Step)
	{
		int32 Wanted = Now.PushX * Pixel;
		if (P.Input.X * Now.PushX < 0)
		{
			// Who walks against it still gets on.
			const int32 Most = std::max(std::abs(P.SpeedX) - Pixel, 0);
			Wanted = std::clamp(Wanted, -Most, Most);
		}
		// Pressed against a wall they would hang there: their own game takes back the whole of a step that a wall is in the way of.
		const bool bWallAhead = Now.PushX < 0 ? !P.bRoomLeft : !P.bRoomRight;
		P.PushX = Now.PushX != 0 && bWallAhead ? 0 : Towards(P.PushX, Wanted, Pixel);
		if (Now.PushY == 0)
		{
			return;
		}
		const int32 Way = Now.PushY > 0 ? 1 : -1;
		const bool bResists = P.Input.Y * Way < 0;
		if (bResists ? (Step & 7) == 0 : P.SpeedY * Way < Now.PushY * Pixel * Way)
		{
			P.SpeedY += Way * Pixel;
		}
		P.Weightless = bResists ? 0 : 2;
		P.CopterTime = 0;
		P.Special = 0;
		P.Stomp = FPlayer::NoStomp;
	}

	void EndPush(FPlayer& P)
	{
		constexpr int32 Lingers = Pixel / 4;
		P.PushX = Towards(P.PushX, 0, Lingers);
	}

	void ThrowUp(FPlayer& P, int32 Steps, int32 Now)
	{
		constexpr int32 FastestLaunch = 12;
		// Every other time the speed falls a step later, which is as high as it can get.
		P.SpeedY = -SpeedToRise(HeightOfRise(Steps, FastestLaunch) + std::min(Steps, FastestLaunch) + 1);
		P.bRoomBelow = true;
		P.Spring = 1;
		P.SpringStep = Now;
		P.Stomp = FPlayer::NoStomp;
		P.Special = 0;
		P.CopterTime = 0;
		P.bDoubleJumped = false;
	}

	void Carry(FPlayer& P, bool bCarried, int32 By)
	{
		if (bCarried || P.StandsOn == By)
		{
			P.StandsOn = bCarried ? By : 0;
			P.StandsHow = bCarried ? 1 : 0;
		}
		if (bCarried && P.Stomp < FPlayer::NoStomp)
		{
			P.Stomp = FPlayer::NoStomp;
			P.SpeedY = 0;
		}
	}

	bool HasWord(int32 Who, Jazz1::EGuestWord Word)
	{
		using Jazz1::EGuestWord;
		return !(Word == EGuestWord::Eat && Who == Character::FirstJazz) && !(Word == EGuestWord::Cheer && Jazz2::IsJazz(Who));
	}

	void SayWord(Jazz2::FStepContext& C, const FPlayer& P, Jazz1::EGuestWord Word)
	{
		switch (Word)
		{
		case Jazz1::EGuestWord::Hurt:
			Jazz2::Cry(C, P, false);
			break;
		case Jazz1::EGuestWord::Leap:
			Jazz2::PlayJumpSound(C, P);
			break;
		case Jazz1::EGuestWord::Eat:
			C.PlaySoundAt(P.X, P.Y, SoundOfEating(P));
			break;
		case Jazz1::EGuestWord::Cheer:
			C.PlaySoundAt(P.X, P.Y, SoundOfCheer(C, P));
			break;
		}
	}
}
