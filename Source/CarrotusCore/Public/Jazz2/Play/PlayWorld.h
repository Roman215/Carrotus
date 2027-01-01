#pragma once

#include "Foundation/Result.h"
#include "Jazz2/Formats/AnimationLibrary.h"
#include "Jazz2/Formats/LevelFile.h"
#include "Jazz2/Formats/ProgramTables.h"
#include "Jazz2/Formats/Tileset.h"
#include "Guests/ArmSet.h"
#include "Guests/AutoFire.h"
#include "Guests/PlayStyle.h"
#include "Jazz2/Play/FirstJazz.h"
#include "Jazz2/Play/ObjectState.h"
#include "Jazz2/Play/PlayerState.h"
#include "Presentation/ViewGrid.h"

#include <array>
#include <memory>
#include <span>
#include <vector>

namespace Carrotus::Jazz2
{
	/** The sets of pictures and sounds that play itself names. */
	namespace AnimationSet
	{
		inline constexpr int32 Ammo = 0x00;
		inline constexpr int32 Bat = 0x01;
		inline constexpr int32 Bird = 0x08;
		inline constexpr int32 BonusSign = 0x0b;
		inline constexpr int32 BirdCompanion = 0x0c;
		inline constexpr int32 Bridge = 0x0d;
		inline constexpr int32 Bubba = 0x0e;
		inline constexpr int32 Cheshire1 = 0x12;
		inline constexpr int32 Cheshire2 = 0x13;
		inline constexpr int32 Caterpillar = 0x14;
		inline constexpr int32 Chuck = 0x15;
		inline constexpr int32 Bubbles = 0x16;
		inline constexpr int32 Continue = 0x17;
		inline constexpr int32 Demon = 0x18;
		inline constexpr int32 Scenery = 0x19;
		inline constexpr int32 Devan = 0x1a;
		inline constexpr int32 DevilDevan = 0x1b;
		inline constexpr int32 DragonFly = 0x1f;
		inline constexpr int32 Dragon = 0x20;
		inline constexpr int32 Eva = 0x26;
		inline constexpr int32 Explosions = 0x27;
		inline constexpr int32 FatChick = 0x29;
		inline constexpr int32 Fencer = 0x2a;
		inline constexpr int32 Fish = 0x2b;
		inline constexpr int32 Flag = 0x2c;
		inline constexpr int32 Font = 0x2e;
		inline constexpr int32 Frog = 0x2f;
		inline constexpr int32 Hatter = 0x34;
		inline constexpr int32 Helmut = 0x35;
		inline constexpr int32 Jazz = 0x37;
		inline constexpr int32 LabRat = 0x3b;
		inline constexpr int32 Lori = 0x3d;
		inline constexpr int32 LoriTwo = 0x3e;
		inline constexpr int32 MenuPictures = 0x40;
		inline constexpr int32 MenuFont = 0x41;
		inline constexpr int32 MenuSounds = 0x42;
		inline constexpr int32 Monkey = 0x43;
		inline constexpr int32 Moth = 0x44;
		inline constexpr int32 Pickups = 0x47;
		inline constexpr int32 Queen = 0x4b;
		inline constexpr int32 Rapier = 0x4c;
		inline constexpr int32 Raven = 0x4d;
		inline constexpr int32 Robot = 0x4e;
		inline constexpr int32 RollingRock = 0x4f;
		inline constexpr int32 RocketTurtle = 0x50;
		inline constexpr int32 Skeleton = 0x53;
		inline constexpr int32 Sparks = 0x58;
		inline constexpr int32 Bolly = 0x56;
		inline constexpr int32 Spaz = 0x59;
		inline constexpr int32 SpazTwo = 0x5a;
		inline constexpr int32 Spring = 0x60;
		inline constexpr int32 Sucker = 0x63;
		inline constexpr int32 TufBoss = 0x65;
		inline constexpr int32 Uterus = 0x69;
		inline constexpr int32 WarpForTen = 0x6b;
		inline constexpr int32 WarpForHundred = 0x6c;
		inline constexpr int32 WarpForTwenty = 0x6d;
		inline constexpr int32 WarpForFifty = 0x6e;
		inline constexpr int32 Witch = 0x70;
		inline constexpr int32 XmasLizard = 0x72;
	}

	struct FLook;

	/** An animation among all that are loaded for a level. */
	struct FLoadedAnimation
	{
		uint16 FirstFrame = 0;
		uint16 Count = 0;
		uint16 Rate = 0;
		/** One past the last picture of its set. */
		uint16 EndOfSet = 0;
	};

	/** A picture among all that are loaded, as far as play needs to know it. */
	struct FLoadedFrame
	{
		uint16 Width = 0;
		uint16 Height = 0;
		FSpot Cold;
		FSpot Hot;
		FSpot Gun;
		/** Its set among the loaded ones, and its number there. */
		uint16 LoadedSet = 0;
		uint16 Sprite = 0;
		bool bTranslucent = false;
		/** Its solid pixels, row by row, once as it is and once looking to the left; without them nothing touches it. */
		bool bTouchable = false;
		uint32 FirstBits = 0;

		int32 BitsAcross() const { return (Width + 63) / 64; }
	};

	/** How long a sample plays, which is all play itself has to know of it. */
	struct FSampleLength
	{
		uint32 Rate = 0;
		uint32 Count = 0;
		bool bLoops = false;
	};

	/** The pictures of a level, numbered in the order they were loaded in: the first of each is 1, as 0 stands for none. */
	class FAnimationBank
	{
	public:
		static constexpr int32 MostSets = 128;

		FAnimationBank();

		/** Loads a set unless it is there already. */
		CARROTUSCORE_API TResult<bool> Load(const FAnimationLibrary& Library, int32 Set);
		/** The same for a set that is not the library's. */
		void Add(int32 Number, std::shared_ptr<const FAnimationSet> Set);
		/** What a loaded set looks like on whoever wears a look, by its number from 1 on. It has the same pictures in the same order. */
		CARROTUSCORE_API void AddLook(int32 Look, int32 Set, std::shared_ptr<const FAnimationSet> Shown);

		bool IsLoaded(int32 Set) const { return FirstOfSet[static_cast<std::size_t>(Set)] != 0; }
		/** The number of a set's first animation; 0 when it is not loaded. */
		int32 First(int32 Set) const { return FirstOfSet[static_cast<std::size_t>(Set)]; }
		/** How many a set has: those that are sounds alone have none, and First is not theirs then. */
		int32 CountIn(int32 Set) const { return CountOfSet[static_cast<std::size_t>(Set)]; }
		/** Whether a picture is of a set. */
		bool IsOf(int32 Frame, int32 Set) const
		{
			const FLoadedAnimation& FirstOne = Animation(First(Set));
			return IsLoaded(Set) && Frame >= FirstOne.FirstFrame && Frame < FirstOne.EndOfSet;
		}

		const FLoadedAnimation& Animation(int32 Number) const { return Animations[static_cast<std::size_t>(Number) < Animations.size() ? static_cast<std::size_t>(Number) : 0]; }
		const FLoadedFrame& Frame(int32 Number) const { return Frames[static_cast<std::size_t>(Number) < Frames.size() ? static_cast<std::size_t>(Number) : 0]; }
		/** What is drawn for a picture. Its size and place can differ from those play goes by. */
		const FLoadedFrame& Drawn(int32 Number) const
		{
			const std::vector<FLoadedFrame>& All = DrawnFrames.empty() ? Frames : DrawnFrames;
			return All[static_cast<std::size_t>(Number) < All.size() ? static_cast<std::size_t>(Number) : 0];
		}
		/** The picture that is shown for one on somebody who wears a look; the same without. */
		int32 Seen(int32 Look, int32 Frame) const;
		/** The look whose picture it is; 0 for all others. */
		int32 LookOf(int32 Frame) const;
		int32 FrameCount() const { return static_cast<int32>(Frames.size()); }
		int32 AnimationCount() const { return static_cast<int32>(Animations.size()); }

		/** The solid pixels of a row, 64 to a word, the lowest bit at the left. */
		std::span<const uint64> SolidRow(const FLoadedFrame& Frame, bool bLooksLeft, int32 Row) const;

		/** By the numbers the game has for its samples; those of sets that are not loaded are silent. */
		std::vector<FSampleLength> SampleLengths() const;
		const FAnimationSet& SetOf(const FLoadedFrame& Frame) const { return *Sets[Frame.LoadedSet]; }

	private:
		/** Where the pictures of a set begin that are shown for another's. */
		struct FWorn
		{
			int32 Look = 0;
			int32 First = 0;
			int32 End = 0;
			int32 Shown = 0;
		};

		/** Its sprites to the end of To. */
		void AddFrames(std::shared_ptr<const FAnimationSet> Set, std::vector<FLoadedFrame>& To, bool bIsTouched);
		void AddBits(const FAnimationSet& Set, const FSprite& Sprite);

		std::array<int32, MostSets> FirstOfSet{};
		std::array<int32, MostSets> CountOfSet{};
		std::vector<std::shared_ptr<const FAnimationSet>> Sets;
		std::vector<FLoadedAnimation> Animations;
		std::vector<FLoadedFrame> Frames;
		/** As many, where a set is shown otherwise than play knows it. */
		std::vector<FLoadedFrame> DrawnFrames;
		std::vector<FWorn> Worn;
		std::vector<uint64> Bits;
	};

	/** How a level is played: alone or together, or against one another. */
	enum class EGameMode : uint8
	{
		Single,
		Cooperative,
		Battle,
		Race,
		TreasureHunt,
		CaptureTheFlag,
	};
	constexpr bool IsVersus(EGameMode Mode) { return Mode >= EGameMode::Battle; }

	/** The original's mistakes that are put right; with none it plays as the original does. */
	struct FPlayFixes
	{
		/** A hundred gems bring the life that is announced for them. */
		bool bLifeForGems = false;
		/** Spraying pepper turns nobody else round. */
		bool bPepperAlone = false;
		/** It still snows after a death. */
		bool bSnowGoesOn = false;
		/** Whoever dies lets go of the flag. */
		bool bFlagDrops = false;

		bool operator==(const FPlayFixes&) const = default;
	};

	/** What a level is played with and play never changes. */
	struct FPlayWorld
	{
		FLevelFile Level;
		FTileset Tileset;
		FAnimationBank Bank;
		/** What every event's object is to begin with. */
		std::array<FObject, 256> Templates{};
		FProgramTables Tables;
		/** Whose way all rabbits move. */
		EPlayStyle Style = EPlayStyle::SecondGame;
		/** Whose weapons they fire. */
		EPlayStyle Arms = EPlayStyle::SecondGame;
		/** What everybody always has. */
		FArmSet Endless;
		/** Whether a weapon never runs out, as the blaster does not. */
		bool IsEndless(int32 Weapon) const { return Weapon >= 1 && Weapon <= ArmCount && Endless.Has(static_cast<EArm>(Weapon - 1)); }
		/** For the first game's weapons; its own go on firing by themselves. */
		EAutoFire AutoFire = EAutoFire::Off;
		/** Nothing where the player does not have the first game. */
		std::shared_ptr<const FFirstJazz> FirstJazz;
		/** What players look like who are characters of their own, by numbers from 1 on, and which of them each player wears; 0 for none. */
		std::vector<std::shared_ptr<const FLook>> Looks;
		std::array<int32, MostPlayers> Wears{};
		/** All samples by the numbers the game has for them. */
		std::vector<FSampleLength> Samples;
		/** The solid pixels of every tile, 32 rows to one; after them all once more with left and right swapped. */
		std::vector<uint32> SolidRows;
		FPlayFixes Fixes;
		EGameMode Mode = EGameMode::Single;
		/** Whether the level was reached from another, to which its end leads back. */
		bool bSideLevel = false;
		/** What a treasure hunt is won with. */
		int32 GemsToWin = 100;
		int32 Difficulty = 1;
		int32 PlayerCount = 1;
		/** The view of each player in pixels. */
		int32 ViewWidth = 640;
		int32 ViewHeight = 480;
		/** So many rows more are seen below a view, on both sides of what covers the middle of them. */
		int32 ViewBelow = 0;
		/** All views together: some things go by these even when several players share the screen. */
		int32 ScreenWidth = 640;
		int32 ScreenHeight = 480;
		/** How wide a view is in the pixels of what is written over it, which may be smaller than the level's. */
		int32 SignWidth = 640;
		/**
		 * Two players stand side by side or one above the other as the level has it, but always side by side on a screen twice as wide as it is high. Three
		 * do where it is three times as wide, and have a quarter each elsewhere, as four do.
		 */
		FViewGrid ViewsOn(int32 Width, int32 Height) const
		{
			const bool bAreTwoUpright = PlayerCount == 2 && Level.bSplitsUpright;
			return bAreTwoUpright ? FViewGrid{2, 1} : FViewGrid::For(PlayerCount, Width, Height);
		}
		FViewGrid Views() const { return ViewsOn(ScreenWidth, ScreenHeight); }
		/** The original wakes and forgets things as far from a player as a view of this width can reach. */
		static constexpr int32 UsualWidth = 640;
		static constexpr int32 UsualHeight = 480;
		/** In views wider than usual so much of them is awake. */
		int32 AwakeWidth = UsualWidth;
		/** So far above the middle of their row bridges hang. Who steps off there is a little lower than the ground, which only edges that are cut square stand in the way of. */
		static constexpr int32 UsualRiseOfBridges = 6;
		int32 RiseOfBridges = UsualRiseOfBridges;
		/** The players live by the rules of another game: who would be hurt is only named. */
		bool bHurtsElsewhere = false;

		int32 TileColumns() const { return Level.Layers[PlayLayer].Width; }
		int32 TileRows() const { return Level.Layers[PlayLayer].Height; }
		/** The last pixel of the level, in 65536ths. */
		int32 RightEnd() const { return TileColumns() * (TileSize << 16) - 0x10000; }
		int32 BottomEnd() const { return TileRows() * (TileSize << 16) - 0x10000; }
		bool IsVersus() const { return Jazz2::IsVersus(Mode); }
	};
}
