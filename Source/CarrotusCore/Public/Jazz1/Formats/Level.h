#pragma once

#include "Foundation/Result.h"
#include "Foundation/Types.h"

#include <array>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace Carrotus::Jazz1
{
	struct FBroughtArt;

	inline constexpr int32 LevelColumns = 256;
	inline constexpr int32 LevelRows = 64;
	inline constexpr int32 BlockCount = 256;
	inline constexpr int32 EventCount = 128;
	inline constexpr int32 AnimationCount = 128;
	/** One more that no file holds: a whole block, unseen and solid to shots. */
	inline constexpr int32 WholeBlockAnimation = AnimationCount;
	/** From the whole block on a level has those of the things it was brought from other levels. */
	inline constexpr int32 MostAnimations = 256;
	inline constexpr int32 ShotKindCount = 32;
	inline constexpr int32 PathCount = 16;
	inline constexpr int32 SoundCount = 32;
	/** A sprite's number that stands for none. */
	inline constexpr uint16 NoSprite = 0xff;

	/** What a tile says of the thing that stands there: an enemy, an item, a spring. An object awake starts as a copy of it. */
	struct FEvent
	{
		uint8 Difficulty = 0;
		uint8 Volley = 0;
		uint8 Mode = 0;
		uint8 RisingAnimation = 0;
		uint8 Behaviour = 0;
		uint8 AnimationLeft = 0;
		uint8 AnimationRight = 0;
		uint8 Frame = 0;
		int8 Direction = 0;
		int8 Health = 0;
		uint8 Kind = 0;
		uint8 Points = 0;
		uint8 ShotKind = 0;
		uint8 ShotWait = 0;
		uint8 ShotTimer = 0;
		uint8 MoveWait = 0;
		uint8 MoveTimer = 0;
		uint8 FrameWait = 0;
		uint8 FrameTimer = 0;
		uint8 Spare = 0;
		uint8 Number = 0;
		uint8 Sound = 0;
		/** Six numbers whose meaning is the behaviour's, or the kind's. */
		uint8 A = 0;
		uint8 B = 0;
		uint8 C = 0;
		uint8 D = 0;
		uint8 E = 0;
		uint8 F = 0;
		uint8 DeathLeft = 0;
		uint8 DeathRight = 0;
		uint8 ShootingLeft = 0;
		uint8 ShootingRight = 0;
	};

	/** A run of sprites. Longer figures are chains of them, each drawn at an offset to the one before. */
	struct FAnimation
	{
		static constexpr int32 MaxFrames = 19;

		/** Where a shot leaves the figure, in columns of four pixels and in rows. */
		int8 MuzzleColumn = 0;
		int8 MuzzleRow = 0;
		uint8 Next = 0;
		int8 NextColumn = 0;
		int8 NextRow = 0;
		int8 Height = 0;
		uint8 FrameCount = 0;
		std::array<uint16, MaxFrames> Sprites{};
		std::array<int8, MaxFrames> Columns{};
		std::array<int8, MaxFrames> Rows{};
		/** Six flying pieces of it are asked for where it is to be an effect. The numbers of a level's own say so themselves. */
		bool bShatters = false;
	};

	/** A weapon, the player's or an enemy's: up to four shots leave at once. */
	struct FShotKind
	{
		static constexpr int32 Barrels = 4;
		/** A barrel whose flags say this lets an object go instead of a shot. */
		static constexpr uint8 LetsObjectGo = 4;

		std::array<uint16, Barrels> Sprites{};
		std::array<int8, Barrels> SpeedsX{};
		std::array<int8, Barrels> SpeedsY{};
		std::array<uint8, Barrels> Flags{};
		uint8 HitAnimation = 0;
		uint8 HitSound = 0;
		uint8 Spread = 0;
		uint8 Sound = 0;
	};

	/** A way through the air: offsets from home, one per move. The first word counts them; the first offset is the third word. */
	using FPath = std::array<uint16, 256>;

	/** A tile's word: the block in the low byte, the event above it, and a mark that changes the colour of its sky. */
	namespace Tile
	{
		inline constexpr uint16 BlockMask = 0x00ff;
		inline constexpr uint16 EventMask = 0x7f00;
		inline constexpr uint16 DarkSky = 0x8000;
	}

	/** One of the game's levels as its file gives it. */
	struct FLevel
	{
		/** By column, then row. */
		std::array<uint16, LevelColumns * LevelRows> Grid{};
		std::array<uint8, BlockCount> BlockFlags{};
		/** Which cells of four by four pixels of a block are solid: a byte per row of cells, a bit per column. */
		std::array<std::array<uint8, 8>, BlockCount> Masks{};
		std::vector<FPath> Paths = std::vector<FPath>(PathCount);
		std::array<FEvent, EventCount> Events{};
		std::vector<FAnimation> Animations = std::vector<FAnimation>(MostAnimations);
		std::array<FShotKind, ShotKindCount> ShotKinds{};
		/** Animation numbers of the player's moves in four guises: on foot, flying, and two more. */
		std::array<std::array<uint8, 44>, 4> PlayerAnimations{};

		std::array<uint16, SoundCount> SoundRates{};
		std::array<std::string, SoundCount> SoundNames{};
		std::string Music;
		std::string SceneBefore;
		std::string SceneAfter;
		/** The ending of the file its blocks come from, "999" where that is the world's own. */
		std::string BlocksEnding;

		int16 StartColumn = 0;
		int16 StartY = 0;
		uint8 NextLevel = 0;
		uint8 NextWorld = 0;
		int16 JumpSpeed = 0;
		int16 WaterY = 0;
		uint16 IdleLimit = 0;
		uint8 BirdShotKind = 0;
		uint8 SparkAnimation = 0;
		uint8 BossBarAnimation = 0;
		uint8 Background = 0;
		uint8 View = 0;
		uint8 MoonSprite = 0;
		uint8 DeathFade = 0;
		uint8 JumpSound = 0;
		uint8 HurtSound = 0;
		uint8 IdleSound = 0;
		uint8 PushSound = 0;
		uint8 CountSound = 0;
		uint8 EndSound = 0;
		uint8 BirdHurtSound = 0;
		uint8 BonusSound = 0;
		uint8 FourthWeaponShotKind = 0;
		uint8 FullShieldAnimation = 0;
		uint8 SmallShieldAnimation = 0;
		uint8 BoardLeft = 0;
		uint8 BoardRight = 0;
		uint8 BirdLeft = 0;
		uint8 BirdRight = 0;
		uint8 Physics = 0;
		/** Enemies that make a full count, by difficulty: easy, medium, hard. */
		std::array<int16, 3> Enemies{};
		int16 Items = 0;
		/** The pictures of what it was brought from other levels; none for a level as the game has it. */
		std::shared_ptr<const FBroughtArt> Brought;
		/** The second game's words for what it has of that one's things, tile by tile and row by row; none for a level without. */
		std::shared_ptr<const std::vector<uint32>> Lent;
		/** Where the second game's ends of a level lead that are secret ones. */
		uint8 SecretLevel = 0;
		uint8 SecretWorld = 0;

		/** Whether water can stand in front of the level: its top swings, and all below it has colours of its own. */
		bool HasWater() const { return (Background >= 3 && Background <= 7) || Background == 0x0b; }
	};

	/** Reads LEVELn.www; Number and World are what the file has to say of itself. */
	CARROTUSCORE_API TResult<FLevel> ReadLevel(std::span<const uint8> Bytes, int32 Number, int32 World);
}
