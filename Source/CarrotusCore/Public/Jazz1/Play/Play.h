#pragma once

#include "Foundation/Result.h"
#include "Guests/ArmSet.h"
#include "Guests/AutoFire.h"
#include "Jazz1/Formats/Level.h"
#include "Jazz1/Formats/Program.h"
#include "Jazz1/Formats/Sprites.h"
#include "Jazz1/Play/Guest.h"
#include "Jazz1/Play/PlayState.h"
#include "Library/GameFolder.h"

#include <algorithm>
#include <array>
#include <span>
#include <string>
#include <vector>

namespace Carrotus::Jazz1
{
	class IAnnex;
	class ITakesShots;

	/** The width of the original's picture, which play is written around. */
	inline constexpr int32 PictureWidth = 320;
	inline constexpr int32 PictureHeight = 200;
	/** The rows of the level in it, above the panel. */
	inline constexpr int32 PlayHeight = 167;
	/** The widest view there is room for in play: a window of 32:9 needs this much at the least suited of its sizes. */
	inline constexpr int32 MostViewWidth = 1200;
	/** The largest view from as far as the second game's. */
	inline constexpr int32 MostFarWidth = 2560;
	inline constexpr int32 MostFarHeight = 750;

	/** What a level is played with and play never changes. */
	struct FPlayWorld
	{
		FLevel Level;
		FSpriteSet Sprites;
		FProgramTables Tables;
		int32 World = 0;
		int32 Number = 0;
		/** Pixels of the level the picture shows side by side, and one above the other. */
		int32 ViewWidth = PictureWidth;
		int32 ViewHeight = PlayHeight;
		/** Of them the ones in the middle in which things are awake: all that are in sight, or as many as the original showed. */
		int32 AwakeWidth = PictureWidth;
		int32 AwakeHeight = PlayHeight;
		/** Rows below the view that are seen as well, to the left and right of a panel, and how many of them are awake. */
		int32 ViewBelow = 0;
		int32 AwakeBelow = 0;

		void SetView(int32 Width, int32 Height, bool bAllAwake, int32 Below = 0)
		{
			ViewWidth = Width;
			ViewHeight = Height;
			ViewBelow = Below;
			AwakeWidth = bAllAwake ? std::max(Width, PictureWidth) : PictureWidth;
			AwakeHeight = bAllAwake ? std::max(Height, PlayHeight) : PlayHeight;
			AwakeBelow = bAllAwake ? Below : 0;
		}
		/** A recording that plays in the player's stead, a byte for every fourth step; empty when the player plays. */
		std::vector<uint8> Demo;
		/** What everybody always has. */
		FArmSet Endless;
		EAutoFire AutoFire = EAutoFire::Off;
		/** The clock stops at its end, and nobody dies of it. Until then it counts the time bonus. */
		bool bEndlessTime = false;
		/** Who presses the key to jump while they crouch goes down through what one can jump up through. */
		bool bDropsThrough = false;
		/** The next life goes on with the enemies and items of the last one: those that are gone stay so, and count. */
		bool bKeepsProgress = false;
	};

	/** What an entry in the list of sprites is, where it is not simply a sprite. */
	enum class EPicture : uint8
	{
		Sprite,
		/** The block whose number the entry gives, in its tile again. */
		Block,
		/** A sprite seen only where the picture shows sky. */
		BehindAll,
		/** Eight columns and sixteen rows that mirror what is above them, in sixteen colours from 20h or from 30h on. */
		Mirror,
		OtherMirror,
		/** All that is seen of a guest, who knows it best. */
		Guest,
		/** All that is seen of the second game's things that the level has. */
		Annex,
	};

	/** One picture of a step, in the order the original draws them. */
	struct FPicture
	{
		/** All in one colour, as something just hit. */
		static constexpr uint8 Flash = 0x35;
		/** Drawn after all that is not. */
		static constexpr uint8 InFront = 0x80;

		int16 Column = 0;
		int16 Y = 0;
		int16 Sprite = 0;
		uint8 Shift = 0;
		uint8 Mode = 0;
		EPicture Kind = EPicture::Sprite;
		/** Stays on the screen when the view moves. */
		bool bOnScreen = false;
		/** The same from step to step for the same part of the same thing; 0 for what stands still. */
		uint16 Key = 0;
		/** In ice, and seen through it. */
		bool bFrozen = false;
		/** Whose turn it was: what stays on the screen is in their view alone, and a guest is theirs. */
		uint8 Who = 0;
		/** How far the picture lies from the place that moves, which its animation changes from frame to frame. */
		int16 FromColumn = 0;
		int16 FromRow = 0;
	};

	/** What a step does to the panel's picture of the weapon. */
	enum class EWeaponPicture : uint8
	{
		Stays,
		/** Another row of the new one comes in from above, the lowest first: as many as FPanel::WeaponTurn says are there. */
		TurnsIn,
		Whole,
		/** Nothing but noise, made of the two numbers. */
		Noise,
	};

	/** A sound that starts, at one of the 80 columns of the picture or beyond them. */
	struct FSoundStart
	{
		/** From no place of its own, which is not quite the same as from the middle. */
		static constexpr int16 NoPlace = 0x7fff;
		/** Objects name sounds past it, or 0, where nothing is to be heard. */
		static constexpr uint8 LastSound = 0x20;

		uint8 Sound = 0;
		int16 Place = NoPlace;
		/** Whose turn it was. */
		uint8 Who = 0;
	};

	enum class EMusicPace : uint8
	{
		Normal,
		Fast,
	};

	/** What a step says to the view of one player. */
	struct FOwnOutput
	{
		/** The view was put elsewhere in the middle of the step, and all of it drawn anew. */
		bool bViewPut = false;
		/** The line of words was up in this step: it is not while the sums of a level's end count, and goes on after them. */
		bool bMessageStepped = false;
		EWeaponPicture WeaponPicture = EWeaponPicture::Stays;
		/** A life was lost and with it the weapons: the Blaster's picture is whole before the one above is done. */
		bool bBlasterShown = false;
		std::array<uint16, 2> Noise{};
		/** They were hit, if only their shield or their bird. */
		bool bHurt = false;
		/** How near to them something went off: 1 where they are, 0 where nobody feels it any more. */
		float Blast = 0.0f;
	};

	/** What a step shows and lets be heard. As in the state, what is for one player is that of whose turn it is. */
	struct FPlayOutput : FOwnOutput
	{
		static constexpr int32 MaxPictures = 1024;
		static constexpr int32 MaxSounds = 32;

		std::array<FPicture, MaxPictures> Pictures{};
		int32 PictureCount = 0;
		std::array<FSoundStart, MaxSounds> Sounds{};
		int32 SoundCount = 0;
		EMusicPace MusicPace = EMusicPace::Normal;
		/** A life was lost, and the level's blocks are again as its file has them. */
		bool bGridReloaded = false;
		/** The word of a pause stands where no other word does. */
		bool bPauses = false;
		int32 Turn = 0;
		std::array<FOwnOutput, FPlayState::MostPlayers> Others{};

		CARROTUSCORE_API void GiveTurn(int32 Index);
		FOwnOutput& Of(int32 Index) { return Index == Turn ? *this : Others[static_cast<std::size_t>(Index)]; }
	};

	/** Puts a level together with its sprites, which its animations lean on. */
	CARROTUSCORE_API FPlayWorld MakePlayWorld(FLevel Level, FSpriteSet Sprites, const FProgramTables& Tables, int32 World, int32 Number);

	/** The file of a world's level. */
	std::string LevelFile(int32 World, int32 Number);
	/** Reads a level of the player's copy with all it takes to play it. */
	CARROTUSCORE_API TResult<FPlayWorld> LoadPlayWorld(const FGameFolder& Folder, const FProgramTables& Tables, int32 World, int32 Number);
	/** The same for a level that is not one of its files, but has the look of a world. */
	CARROTUSCORE_API TResult<FPlayWorld> LoadPlayWorld(const FGameFolder& Folder, const FProgramTables& Tables, FLevel Level, int32 World, int32 Number);

	/** What a new game starts with, before its first level. */
	CARROTUSCORE_API void StartGame(FPlayState& State, EDifficulty Difficulty, int16 BlastAnimation, int32 PlayerCount = 1);

	/** Takes everything from the player but their episode: three lives, no points, no weapons. */
	CARROTUSCORE_API void ResetPlayer(FPlayer& Player);

	CARROTUSCORE_API void ResetPlayers(FPlayState& State);

	/** Begins a level with what the players bring along in State. Whoever was out plays again. */
	CARROTUSCORE_API void StartLevel(const FPlayWorld& World, FPlayState& State);

	/**
	 * Goes on from a moment of a level that was kept, once StartLevel has begun the same one: its colours come up as they would have.
	 * What is in sight now and was beyond the AwakeWidth and AwakeRows of then wakes up.
	 */
	CARROTUSCORE_API void GoOnFrom(const FPlayWorld& World, FPlayState& State, const FPlayState& Kept, int32 AwakeWidth, int32 AwakeRows);

	/** Shows more or less of a level from the next step on, with all in sight awake or only what the original showed. */
	CARROTUSCORE_API void ChangeView(FPlayWorld& World, FPlayState& State, int32 Width, int32 Height, bool bAllAwake, int32 Below = 0);

	/** One step, a seventieth of a second. A guest plays in Jazz's stead and has to have entered the level. */
	CARROTUSCORE_API void StepPlay(const FPlayWorld& World, FPlayState& State, const FPlayInput& Input, FPlayOutput& Output, IGuest* Guest = nullptr);
	/** The same for several, each of whom can have a guest in their stead. */
	CARROTUSCORE_API void StepPlay(const FPlayWorld& World, FPlayState& State, const FPlayInput& Input, FPlayOutput& Output, std::span<IGuest* const> Guests, IAnnex* Annex = nullptr);

	/** Whether a held key goes on firing what the first player has in hand. No for what strikes all in sight, even where it would. */
	CARROTUSCORE_API bool FiresWhileHeld(const FPlayWorld& World, const FPlayState& State, const IGuest* Guest);

	/** Has the level left after some more steps, LeavesAt less LeaveTime, while its colours go. */
	CARROTUSCORE_API void LeavePlay(FPlayState& State, ELevelExit Exit, uint8 LeaveTime, uint16 FadeLength);

	/** A step after play is over, in which only the colours go on fading; false once all of them are gone. */
	CARROTUSCORE_API bool StepLastFade(FPlayState& State);

	/** Play is over: the level was finished, lost or left. */
	inline bool IsPlayOver(const FPlayState& State)
	{
		return State.LeaveTime >= LeavesAt;
	}
}
