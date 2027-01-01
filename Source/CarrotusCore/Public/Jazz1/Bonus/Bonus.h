#pragma once

#include "Foundation/Result.h"
#include "Jazz1/Formats/BonusStage.h"
#include "Jazz1/Play/PlayInput.h"
#include "Jazz1/Play/PlayState.h"
#include "Library/GameFolder.h"

#include <array>
#include <vector>

namespace Carrotus::Jazz1
{
	/** What a bonus stage is played with and play never changes. */
	struct FBonusWorld
	{
		FBonusMap Map;
		FBonusGround Ground;
		FBonusSprites Sprites;
		/** Sixteen colours that go round in every stage although nothing is painted with them. */
		static constexpr std::size_t GuestColours = 0xd0;
		/** Another than Jazz is shown, who has these colours; they stand still then. */
		bool bHasGuest = false;
		/** A recording that plays in the player's stead, a byte for every fourth step; empty when the player plays. */
		std::vector<uint8> Demo;
	};

	/** What the player does in a step of a bonus stage: PlayKey's keys that are held, and what is said to it but once. */
	struct FBonusInput
	{
		uint16 Keys = 0;
		bool bPauses = false;
		/** Asks to leave, which the stage asks about in turn: any key answers, one of them with yes. */
		bool bGivesUp = false;
		bool bAnyKey = false;
		bool bYes = false;
	};

	enum class EBonusEnd : uint8
	{
		Won,
		/** The recording is over. */
		DemoOver,
		TookExit,
		TimeUp,
		GivenUp,
	};

	enum class EBonusFade : uint8
	{
		ToStage,
		ToBlack,
		ToWhite,
	};

	/** What keeps a bonus stage from going on. */
	enum class EBonusHalt : uint8
	{
		None,
		/** The word comes up from below. */
		PauseComes,
		Paused,
		AsksToLeave,
	};

	/** Everything that changes in a bonus stage: a value, so that a copy of it is a saved moment. */
	struct FBonusState
	{
		static constexpr int32 AngleCount = 512;
		static constexpr int16 GroundHeight = 600;
		/** Once Leaving is past this, the stage only waits for its colours to fade. */
		static constexpr uint8 LastStep = 0x3c;

		EDifficulty Difficulty = EDifficulty::Medium;
		uint16 Step = 0;
		bool bOddStep = false;
		int16 TimerCount = 0;
		int16 SecondsLeft = 0;
		/** The time the picture shows. */
		int16 SecondsShown = 0;

		uint16 HeldKeys = 0;
		uint16 KeysDown = 0;
		FStick Stick;
		/** The place in the recording that plays; none does below 0. */
		int32 DemoPlace = -1;

		/** The player's place on the map: tiles above 16 bits of their parts. */
		uint32 X = 0;
		uint32 Y = 0;
		int16 Angle = 0;
		int16 Turn = 0;
		int16 Speed = 0;
		bool bBrakes = false;
		/** The player's height, from the ground up to 400, and what it changes by; it is what the view leans on. */
		int16 Height = GroundHeight;
		int16 HeightSpeed = 0;
		/** How far a jump lifts the player on the picture. */
		int16 Rise = 0;
		int16 RiseSpeed = 0;
		int16 JumpPhase = 0;
		int16 Dash = 0;
		/** Steps since the way ahead was let go: pressed again soon, it makes the player dash. */
		int16 SinceAhead = 0;
		/** Steps left of the turn a stage begins with. */
		int16 Arriving = 0;

		/** Counts from 1 once the player ran into a wall. */
		int16 Fall = 0;
		int16 FallPhase = 0;
		int16 Idle = 0;
		int16 IdlePhase = 0;
		int16 IdlePicture = 0;
		int16 RunPicture = 0;
		uint8 PlayerSprite = 0;

		int16 Gems = 0;
		int16 GemsShown = 0;
		/** What lies on each tile, and the frame each kind of object shows. */
		std::array<uint8, std::size_t{BonusMapSize} * BonusMapSize> Objects{};
		std::array<uint8, FBonusMap::KindCount> Frames{};

		/** Counts from 1 once the stage is being left. */
		uint8 Leaving = 0;
		EBonusEnd End = EBonusEnd::Won;
		/** Steps until the line of words goes, below 0, and then how far it has gone. */
		int16 WordsStep = 0;
		EBonusHalt Halt = EBonusHalt::None;
		int16 PauseY = 0;
		int16 PauseSpeed = 0;
		bool bPauseOdd = false;

		bool bFades = false;
		EBonusFade FadeTo = EBonusFade::ToStage;
		uint16 FadeStep = 0;
		uint16 FadeLength = 0;
	};

	/** An object in sight: the tile it stands on, and where the original's picture has the middle of its foot. */
	struct FBonusObject
	{
		uint8 Column = 0;
		uint8 Row = 0;
		uint8 Sprite = 0;
		uint8 Stack = 0;
		int16 X = 0;
		int16 Y = 0;
		/** The greater, the farther. */
		int16 Depth = 0;
	};

	/** What a step of a bonus stage shows and lets be heard. */
	struct FBonusOutput
	{
		static constexpr int32 MaxObjects = 64;
		static constexpr int32 MaxSounds = 16;

		std::array<FBonusObject, MaxObjects> Objects{};
		int32 ObjectCount = 0;
		std::array<uint8, MaxSounds> Sounds{};
		int32 SoundCount = 0;
		/** The stage was drawn; in a halt it may stand still. */
		bool bDrawn = false;
		bool bTimeWritten = false;
		bool bGemsWritten = false;
		bool bTimeUpWritten = false;
		bool bQuestionWritten = false;
		/** The words of the start, or of a halt, are wiped away in this step, by so many columns; 0 where they are not. */
		int16 Wipe = 0;
		/** Where the word of a pause stood in this step. */
		bool bPauseWritten = false;
		int16 PauseY = 0;
		/** The words of a halt may go. */
		bool bHaltOver = false;
		/** Whether the step was odd, and whether the page of odd steps was drawn: a pause draws both in turn. */
		bool bOddStep = false;
		bool bOddPage = false;
	};

	/** The numbers of the stages have gaps. */
	CARROTUSCORE_API bool HasBonusStage(const FGameFolder& Folder, int32 Number);
	/** Reads a bonus stage of the player's copy. */
	CARROTUSCORE_API TResult<FBonusWorld> LoadBonusWorld(const FGameFolder& Folder, int32 Number);

	/** Begins a stage; what Output holds is its first picture. */
	CARROTUSCORE_API void StartBonus(const FBonusWorld& World, EDifficulty Difficulty, FBonusState& State, FBonusOutput& Output);

	/** One step, a seventieth of a second. */
	CARROTUSCORE_API void StepBonus(const FBonusWorld& World, FBonusState& State, const FBonusInput& Input, FBonusOutput& Output);

	/** The stage was won, lost or left, and its colours are gone. */
	inline bool IsBonusOver(const FBonusState& State)
	{
		return State.Leaving > FBonusState::LastStep && !State.bFades;
	}
}
