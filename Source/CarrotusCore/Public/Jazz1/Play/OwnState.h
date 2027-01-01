#pragma once

#include "Jazz1/Play/ObjectState.h"
#include "Jazz1/Play/PlayInput.h"
#include "Jazz1/Play/PlayerState.h"

namespace Carrotus::Jazz1
{
	enum class EMessage : uint8
	{
		None,
		GetReady,
		TimeUp,
		SecondsLeft,
		BigGun,
		Haha,
		Awesome,
		Abracadabra,
		/** For who has no life left while others play on. */
		GameOver,
	};

	/** The words over the picture: they stand, then leave upwards. */
	struct FMessage
	{
		static constexpr int16 Gone = -0x14;
		static constexpr int16 Stays = 0xff;

		EMessage Text = EMessage::None;
		int16 Y = 0;
		int16 Speed = 0;

		/** Words that have just appeared. */
		static constexpr FMessage New(EMessage Text) { return {Text, 0x53, 0x1e}; }
	};

	/** What the panel shows of the player, which runs after the truth, and its picture of the weapon. */
	struct FPanel
	{
		int32 Score = 0;
		uint16 Ammo = 0;
		/** What the player holds never runs out, though it is not the blaster. */
		bool bEndless = false;
		/** Nor does the time. */
		bool bEndlessTime = false;
		uint8 Weapon = 0;
		int16 WeaponTurn = 0;
		/** The turn that ends with all of the picture there. */
		static constexpr int16 WeaponTurned = 0x1a;
	};

	enum class EFadeTo : uint8
	{
		Level,
		Black,
		Colour,
		/** The colours as they are, glowing red. */
		Blast,
		/** To the level again, whatever the colours went to before. */
		LevelFromBlack,
	};

	/** The colours are on their way from one set to another. */
	struct FFade
	{
		bool bRuns = false;
		EFadeTo To = EFadeTo::Level;
		std::array<uint8, 3> Colour{};
		uint16 Step = 0;
		uint16 Length = 0;
	};

	/** What each of those who play a level has for themselves. */
	struct FOwnState
	{
		uint32 HeldKeys = 0;
		uint32 KeysDown = 0;
		FStick Stick;

		FPlayer Player;
		FCamera Camera;
		std::array<FSpark, SparkCount> Sparks{};
		uint8 SparkPlace = 0;

		bool bWarps = false;
		int16 WarpWait = 0;
		FPoint WarpTo;

		FMessage Message;
		FPanel Panel;
		FFade Fade;

		/** Alive, and where the others can see them. */
		bool IsStanding() const { return !Player.bOut && Player.Dying == 0 && Player.RespawnWait == 0; }
	};
}
