#pragma once

#include "Guests/FirstPlay.h"
#include "Jazz2/Formats/LevelFile.h"
#include "Jazz2/Play/ObjectState.h"
#include "Jazz2/Play/PlayerState.h"
#include "Jazz2/Play/RandomNumbers.h"

#include <array>
#include <limits>
#include <vector>

namespace Carrotus::Jazz2
{
	namespace ParticleKind
	{
		inline constexpr uint8 Splinter = 1;
		inline constexpr uint8 Ember = 2;
		inline constexpr uint8 Smoke = 3;
		inline constexpr uint8 Drip = 4;
		inline constexpr uint8 Spark = 5;
		inline constexpr uint8 Points = 6;
		inline constexpr uint8 Snowflake = 7;
		/** From here on up pieces of tiles. */
		inline constexpr uint8 FirstTilePiece = 0x40;
	}

	/** A spark, a drop, a flake or a splinter: seen, but nothing meets it. */
	struct FParticle
	{
		int32 X = 0;
		int32 Y = 0;
		int32 SpeedX = 0;
		int32 SpeedY = 0;
		/** What a piece of a tile is a piece of. */
		uint16 Tile = 0;
		/** One of ParticleKind; 0 for none. */
		uint8 Kind = 0;
		uint8 Shape = 0;
		bool bWasSeen = false;
		/** Its colours, a number to show, or its age, by its kind. */
		std::array<uint8, 9> Data{};
	};

	/** What one of the places for sounds is doing. */
	enum class ESoundPlace : uint8
	{
		Free = 0,
		Starts = 1,
		Plays = 2,
		Stops = 3,
		StartsWithEcho = 4,
		StartsAsEcho = 5,
		LastingStarts = 6,
		LastingHeld = 7,
		/** A lasting sound that nobody asks for again ends with the next step. */
		LastingUnheld = 8,
		StartsEverywhere = 9,
		PlaysEverywhere = 10,
		WaitsForFirstEcho = 11,
		WaitsForSecondEcho = 12,
		WaitsForThirdEcho = 13,
	};

	struct FSoundPlace
	{
		int32 X = 0;
		int32 Y = 0;
		/** The sound that began here last, 0 for none; and the step it is over with. */
		int32 Voice = 0;
		int32 VoiceEnds = 0;
		int32 Sample = 0;
		/** 0 for the sample's own. */
		int32 Rate = 0;
		int32 Volume = 0;
		int32 Since = 0;
		ESoundPlace State = ESoundPlace::Free;
	};

	/** The sound of taking things climbs and falls while one is taken soon after another. */
	struct FTakingSound
	{
		int32 LastStep = 0;
		int32 Rate = 0x3e99;
		bool bClimbs = true;
	};

	enum class ELevelEnd : uint8
	{
		NotYet,
		Finished,
		/** Left through a warp, without the signs of a finished level. */
		Warped,
	};

	/** Why a level is left. */
	enum class ELevelExit : uint8
	{
		None,
		Died = 5,
		Done = 6,
		GameEnds = 7,
	};

	/** Which level comes after this one. */
	enum class EDestination : uint8
	{
		/** Who did not live to see its end plays it again. */
		SameLevel,
		Next,
		/** The secret level, where the course of the game goes on. */
		SecretLevel,
		/** The secret level too, but its end leads back here. */
		SideLevel,
		Back,
	};

	/** What changes in a level while it is played, but for its lists: plain values that can be kept as they lie in memory. */
	struct FPlayValues
	{
		static constexpr int32 SoundPlaces = 32;
		static constexpr int32 MostParticles = 1024;
		static constexpr int32 ObjectsAlone = 512;
		static constexpr int32 ObjectsTogether = 2560;
		static constexpr int32 NoWater = std::numeric_limits<int32>::max();
		/** Water below this is none to a player. */
		static constexpr int32 LowestWater = 0xfffffff;
		static constexpr int32 TriggerCount = 32;

		/** Steps since the level began. */
		int32 Steps = 0;
		FRandomNumbers Random;
		/** The other dice, which only scatter splinters; they are never dealt anew. */
		uint32 SplinterDice = 1;

		std::array<FPlayer, MostPlayers> Players{};

		int32 FirstFreeObject = 1;
		/** One past the last that is there. */
		int32 ObjectEnd = 1;

		/** The picture each animated tile shows now. */
		std::array<uint16, MostAnimatedTiles> TilesNow{};

		std::array<FParticle, MostParticles> Particles{};
		int32 FirstFreeParticle = 0;
		/** Some view has shown the level since they last moved. */
		bool bParticlesShown = false;

		std::array<FSoundPlace, SoundPlaces> Sounds{};
		int32 LastVoice = 0;
		int32 Echo = 0;
		FTakingSound TakingSound;

		int32 Gravity = 0x2000;
		/** The water's surface, and where it is moving to. */
		int32 WaterLevel = NoWater;
		int32 WaterTarget = NoWater;
		/** The event under the last place that was looked at for something solid. */
		int32 LastEvent = 0;

		std::array<bool, TriggerCount> Triggers{};
		/** Flags each team has brought home. */
		std::array<int32, 2> TeamScores{};
		/** Each team's base among the objects, and who has taken its flag, 0 for nobody. */
		std::array<int32, 2> FlagBases{};
		std::array<int32, 2> FlagHolders{};
		/** Since when the arrows that point to the flags are shown, or when they will be. */
		int32 ArrowsFrom = 0;
		/** Steps in which the cameras still hurry: at a level's start, after a menu and whenever there is news. */
		int32 CamerasHurry = 4;
		/** How far below the player who moved last the one was that they looked at last. */
		int32 LastDown = 0;
		/** Which croak a frog's last jump had. */
		int32 LastCroak = 0;
		int32 WarpsPaid = 0;
		/** Two things that make snow in one step are one too many. */
		int32 LastSnow = 0;
		/** A cheat: who rides something passes through everything. */
		bool bPassesWalls = false;
		/** All objects are being put to sleep at once, which is no reason to come apart. */
		bool bAllFallAsleep = false;
		/** How much the music has been turned down at a death. */
		int32 MusicLoss = 0;

		/** The level is left when Exit says so and nobody has to press a key first. */
		ELevelExit Exit = ELevelExit::None;
		bool bWaitsForKey = false;
		ELevelEnd LevelEnd = ELevelEnd::NotYet;
		EDestination Destination = EDestination::SameLevel;
		/** From here on up the panel has told the score, and the players take their bow. */
		static constexpr int32 ScoreIsTold = 0x8000;
		/** Counts from the moment the level is finished, 0 before; and who finished it. */
		int32 LevelEndSteps = 0;
		int32 LevelEndPlayer = 0;
		/** Every fourth gem that is counted makes a sound. */
		int32 GemTicks = 0;
	};

	/** Everything about a level that changes while it is played. */
	struct FPlayState : FPlayValues
	{
		/** By their numbers; the first is never used, so that 0 can stand for none. */
		std::vector<FObject> Objects;
		/** The level's events and tiles as play has changed them. */
		std::vector<uint32> Events;
		std::vector<FTileGroup> Groups;
		/** All pictures of each animated tile with its waits spelled out. */
		std::vector<std::vector<uint16>> TileCycles;
		/** The first game's things where the level has any. */
		Guests::FFirstPlay First;
	};
}
