#pragma once

#include "Foundation/FixedSine.h"
#include "Jazz2/Play/PlayOutput.h"
#include "Jazz2/Play/PlayState.h"
#include "Jazz2/Play/PlayWorld.h"
#include "Jazz2/Play/Things.h"

namespace Carrotus::Jazz2
{
	inline constexpr int32 Pixel = 0x10000;
	inline constexpr int32 TileUnits = TileSize * Pixel;

	/** The number of the tile a place lies in, rounded towards zero as nearly everything here is. */
	constexpr int32 TileOf(int32 Place)
	{
		return Place / TileUnits;
	}

	/** The angle of a way, of 1024 to the circle, 0 to the right and a quarter downwards. */
	int32 AngleOf(int32 X, int32 Y);

	/** Sums and products run over and round as the original's did, which signed numbers may not do by themselves. */
	constexpr int32 Wrapped(int64 Value)
	{
		return static_cast<int32>(static_cast<uint32>(Value));
	}

	/** Events that are looked at by their numbers here and there. */
	namespace Event
	{
		inline constexpr int32 OneWay = 1;
		inline constexpr int32 Hurt = 2;
		inline constexpr int32 Vine = 3;
		inline constexpr int32 Hook = 4;
		inline constexpr int32 Slide = 5;
		inline constexpr int32 HPole = 6;
		inline constexpr int32 VPole = 7;
		inline constexpr int32 FlyOff = 8;
		inline constexpr int32 Ricochet = 9;
		inline constexpr int32 BeltRight = 0x0a;
		inline constexpr int32 BeltLeft = 0x0b;
		inline constexpr int32 FastBeltRight = 0x0c;
		inline constexpr int32 FastBeltLeft = 0x0d;
		inline constexpr int32 StopsEnemies = 0x0e;
		inline constexpr int32 WindLeft = 0x0f;
		inline constexpr int32 WindRight = 0x10;
		inline constexpr int32 LevelEnds = 0x11;
		inline constexpr int32 LevelEndsByWarp = 0x12;
		inline constexpr int32 EndsSpell = 0x13;
		inline constexpr int32 FloatUp = 0x14;
		inline constexpr int32 RockRolls = 0x15;
		inline constexpr int32 Light = 0x17;
		inline constexpr int32 LeftEnd = 0x18;
		inline constexpr int32 UsualLight = 0x19;
		inline constexpr int32 WarpToSideLevel = 0x1a;
		inline constexpr int32 Echo = 0x1b;
		inline constexpr int32 BossSong = 0x1c;
		inline constexpr int32 JazzStart = 0x1d;
		inline constexpr int32 SpazStart = 0x1e;
		inline constexpr int32 VersusStart = 0x1f;
		/** From here on up events are things; those below say what a tile does. */
		inline constexpr int32 FirstObject = 0x20;
		inline constexpr int32 Tube = 0xce;
		inline constexpr int32 Text = 0xcf;
		inline constexpr int32 WaterLevel = 0xd0;
		inline constexpr int32 TurnsToFrog = 0xde;
		inline constexpr int32 Warp = 0xe6;
		inline constexpr int32 Waterfall = 0xe9;
		inline constexpr int32 WarpTarget = 0xf0;
		inline constexpr int32 NoFire = 0xf5;
		inline constexpr int32 TriggerZone = 0xf6;
	}

	/** Tells the pictures apart that one object shows beside its own. */
	constexpr uint32 PartKey(int32 Index, int32 Part)
	{
		return static_cast<uint32>(Index) | static_cast<uint32>(Part + 1) << 16;
	}

	enum class EPieces : uint8
	{
		FlyApart,
		FallDown,
	};

	/** A step at work: the level it is played in, the state it changes, what it shows. */
	struct FStepContext
	{
		static constexpr int32 OutsideLevel = -2;

		const FPlayWorld& World;
		FPlayState& S;
		FPlayOutput& Out;

		FObject& Object(int32 Index) { return S.Objects[static_cast<std::size_t>(Index)]; }
		FPlayer& Player(int32 Index) { return S.Players[static_cast<std::size_t>(Index)]; }
		int32 ObjectLimit() const { return static_cast<int32>(S.Objects.size()); }
		uint32 Random() { return S.Random.Next(); }

		// Pictures and animations ---------------------------------------------------------------------------------------
		const FLoadedFrame& Frame(int32 Number) const { return World.Bank.Frame(Number); }
		const FLoadedFrame& FrameOf(const FObject& Object) const { return World.Bank.Frame(Object.Frame); }
		int32 FrameCount(int32 Animation) const { return World.Bank.Animation(Animation).Count; }
		/** The picture an animation shows at a step. Steps past its end show the set's next pictures; past those the original read
			stray memory, which here is no picture. */
		int32 FrameAt(int32 Animation, int32 Step) const
		{
			const FLoadedAnimation& Shown = World.Bank.Animation(Animation);
			return Shown.FirstFrame + Step < Shown.EndOfSet ? Shown.FirstFrame + Step : 0;
		}
		/** The number of an animation of a set. */
		uint16 AnimationOf(int32 Set, int32 Number) const { return static_cast<uint16>(World.Bank.First(Set) + Number); }
		/** Goes on to an object's next picture; true when the last was shown and the first comes again. */
		bool Animate(FObject& Object) const
		{
			++Object.AnimationStep;
			if (Object.AnimationStep < FrameCount(Object.Animation))
			{
				return false;
			}
			Object.AnimationStep = 0;
			return true;
		}
		void ShowStep(FObject& Object) const { Object.Frame = FrameAt(Object.Animation, Object.AnimationStep); }

		// The level (LevelMasks.cpp) ------------------------------------------------------------------------------------
		int32 EventAt(int32 TileX, int32 TileY) const;
		/** Bits of an event's own numbers from Shift on; a negative count of them has a sign. */
		int32 EventParameter(int32 TileX, int32 TileY, int32 Shift, int32 Bits) const;
		void SetEvent(int32 TileX, int32 TileY, uint32 Word);
		/** The event may be woken again. */
		void FreeEvent(int32 TileX, int32 TileY, uint8 Number);

		uint16 TileAt(int32 TileX, int32 TileY) const;
		/** The place itself, which every place that shares its group of four changes with. */
		uint16& TileCell(int32 TileX, int32 TileY);
		/** The number of an animated tile's last step; 0 for tiles that stand still. */
		int32 LastTileStep(uint16 Tile) const;
		/** The tile an animated one shows at a step, its last one from there on. */
		uint16 TileStep(uint16 Tile, int32 Step) const;
		/** A row of a tile's solid pixels, as the tile stands now. */
		uint32 SolidRow(uint16 Tile, int32 Row) const;

		/** Whether a place is solid: 1 or 0, or OutsideLevel. Like the next three it leaves the tile's event in LastEvent. */
		int32 TestPoint(int32 X, int32 Y);
		/** The same for places nothing hangs from: vines, hooks and one-way ground count as air. */
		int32 TestPointForShots(int32 X, int32 Y);
		/** Whether any of Width pixels in a row is solid; these three are in whole pixels. */
		bool TestRow(int32 X, int32 Width, int32 Y);
		bool TestRowPastHangs(int32 X, int32 Width, int32 Y);
		/** How many pixels one can go down before the next is solid, up to one more than Height. */
		int32 TestColumn(int32 X, int32 Y, int32 Height);

		/** A tile falls apart into its quarters (Particles.cpp). */
		void AddTilePieces(int32 TileX, int32 TileY, uint16 Tile, EPieces How);

		// Showing (Showing.cpp) -----------------------------------------------------------------------------------------
		void Show(int32 Index);
		void ShowFrame(int32 X, int32 Y, int32 Layer, int32 Direction, EDrawMode Mode, int32 Param, int32 Frame, uint32 Key = 0);
		/** Turned by Angle of 256 to the circle and scaled, 0x40 being its own size. */
		FPicture& ShowTurned(int32 Index, int32 X, int32 Y, int32 Layer, int32 Angle, int32 Scale, int32 Frame, int32 Variant);
		void ShowScaled(int32 X, int32 Y, int32 Layer, int32 Scale, int32 Frame, uint32 Key = 0);
		void ShowShield(int32 X, int32 Y, int32 Layer, int32 Mode, int32 Frame, int32 Param, uint32 Key = 0);

		// Sounds (SoundPlaces.cpp) --------------------------------------------------------------------------------------
		/** A sound at a place in the level; 0 stands for the usual volume, and for the sample's own rate. */
		void PlaySoundAt(int32 X, int32 Y, int32 Sample, int32 Volume = 0, int32 Rate = 0);
		void PlaySoundAt(const FObject& Object, int32 Sample, int32 Volume = 0, int32 Rate = 0) { PlaySoundAt(Object.X, Object.Y, Sample, Volume, Rate); }
		void PlaySoundEverywhere(int32 Sample);
		/** A sound that lasts as long as it is asked for again in every step; Place is what the last call gave. */
		int32 PlayLastingSoundAt(int32 X, int32 Y, int32 Sample, int32 Volume, int32 Rate, int32 Place);
		void HoldSound(FObject& Object, int32 Sample, int32 Volume = 0, int32 Rate = 0)
		{
			Object.SoundPlace = static_cast<int8>(PlayLastingSoundAt(Object.X, Object.Y, Sample, Volume, Rate, Object.SoundPlace));
		}
		void StepSounds();
		/** Before a step: the places of samples that have played to their end are free again. */
		void FreeFinishedSounds();
	};

	// SpriteContact.cpp
	/** How many solid pixels two things share, counted up to 8. */
	int32 CountSharedPixels(const FAnimationBank& Bank, const FObject& First, const FObject& Second);
	int32 CountSharedPixels(const FAnimationBank& Bank, const FObject& Object, const FPlayer& Player);
	/** The same for a player who is taken to look like that frame. */
	int32 CountSharedPixels(const FAnimationBank& Bank, const FObject& Object, const FPlayer& Player, int32 Frame);

	// Particles.cpp
	void AddParticle(FStepContext& C, int32 X, int32 Y, uint8 Kind);
	void AddSpark(FStepContext& C, int32 X, int32 Y, int32 Direction);
	void AddSparkWithSpeed(FStepContext& C, int32 X, int32 Y, int32 SpeedX, int32 SpeedY);
	void AddPoints(FStepContext& C, int32 X, int32 Y, int32 Points);
	void AddSnowflake(FStepContext& C, int32 X, int32 Y);
	enum class ESplinters : uint8
	{
		Fall,
		Burn,
		FlyFar,
	};
	void BreakToSplinters(FStepContext& C, int32 Index, ESplinters How);
	/** What nobody has seen since its last step ends with this one, unless no view showed any. */
	void StepParticles(FStepContext& C);
	/** Marks the particles in a player's view. */
	void SeeParticles(FStepContext& C, const FPlayer& P);
}
