#pragma once

#include "Jazz1/Bonus/Bonus.h"

namespace Carrotus::Jazz1
{
	namespace BonusSound
	{
		inline constexpr uint8 Jump = 1;
		inline constexpr uint8 Brakes = 2;
		inline constexpr uint8 TimeUp = 4;
	}

	/** A step of a bonus stage at work: what it is played with, the state it changes, what it shows. */
	struct FBonusContext
	{
		/** From here on a player in the air is above what is low. */
		static constexpr int16 LowHeight = 0x212;

		const FBonusWorld& World;
		FBonusState& S;
		FBonusOutput& Out;

		bool IsDown(uint16 Key) const { return (S.KeysDown & Key) != 0; }
		/** The key counts as let go until it is pressed again. */
		void UseUp(uint16 Key) { S.KeysDown = static_cast<uint16>(S.KeysDown & ~Key); }
		bool IsAboveLowThings() const { return S.Height <= LowHeight; }

		void PlaySound(uint8 Sound)
		{
			if (Out.SoundCount < FBonusOutput::MaxSounds)
			{
				Out.Sounds[static_cast<std::size_t>(Out.SoundCount++)] = Sound;
			}
		}

		void FadeTo(EBonusFade To, uint16 Length)
		{
			S.bFades = true;
			S.FadeTo = To;
			S.FadeStep = 0;
			S.FadeLength = Length;
		}

		void Leave(EBonusEnd How, EBonusFade To)
		{
			constexpr uint16 LongFade = 0x3f;
			S.Leaving = 1;
			S.End = How;
			FadeTo(To, LongFade);
		}

		void Jump();
	};

	/** What the player's keys, and a recording, do to the player. */
	void Steer(FBonusContext& C);
	/** What the player does without them: dashes, jumps, and the turn of a stage that is over. */
	void GoOn(FBonusContext& C);
	/** Moves the player over the ground, which may stop, slow, throw or turn them. */
	void Move(FBonusContext& C);

	/** Looks at the objects around a tile, lets the player take what they touch, and finds the player's picture. */
	void StepObjects(FBonusContext& C, int32 Column, int32 Row);
}
