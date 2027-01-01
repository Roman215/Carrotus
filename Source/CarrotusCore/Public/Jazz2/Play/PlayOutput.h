#pragma once

#include "Jazz2/Play/PlayerState.h"

#include <array>
#include <memory>
#include <vector>

namespace Carrotus::Jazz2
{
	struct FPlayState;

	/** How a picture is drawn. */
	enum class EDrawMode : uint8
	{
		Plain = 0,
		Translucent = 1,
		/** Turned and scaled; Direction and Param say how far. */
		Turned = 3,
		TurnedTranslucent = 4,
		/** In the eight colours from the ramp Param names, by how bright it is and what lies behind it. */
		Gem = 5,
		FirstShield = 6,
		Bubble = FirstShield,
		Shine,
		Fire,
		Plasma,
		/** All of it the colour Param names. */
		Flat = 0x0b,
		Scaled = 0x0c,
		/** The rope of the swinging vine whose object Frame names. */
		Vine = 0x0d,
		Frozen = 0x10,
		/** In a player's own colours; Param says whose. */
		PlayerColours = 0x11,
	};

	/** One picture of a step, in the order the original puts them on its list. */
	struct FPicture
	{
		/** In the level, in 65536ths of a pixel. */
		int32 X = 0;
		int32 Y = 0;
		int32 Frame = 0;
		EDrawMode Mode = EDrawMode::Plain;
		uint8 Param = 0;
		int8 Direction = 1;
		/** Drawn right after the layer of this number, 0 being the foremost and 3 the one play goes on in. */
		uint8 Layer = 3;
		/** Turned pictures flash and freeze by a switch of their own. */
		bool bFlashes = false;
		bool bFrozen = false;
		/** How a turned picture is laid out. */
		uint8 Variant = 0;
		/** The same from step to step for the same part of the same thing; 0 for what stands still. */
		uint32 Key = 0;
		/** In the keys of the first game's things. */
		static constexpr uint32 OfFirstThings = 0x40000000;
		/** Of the first game's things those that light a dark level. */
		bool bShines = false;
		/** How many pixels it lies from the place that moves, which the first game's things change from picture to picture. */
		int16 FromX = 0;
		int16 FromY = 0;
	};

	/** What the sounds do in a step, in its order. Voices are numbered on and on. */
	struct FSoundOrder
	{
		enum class EKind : uint8
		{
			Starts,
			Changes,
			Stops,
		};

		EKind Kind = EKind::Starts;
		int32 Voice = 0;
		int32 Sample = 0;
		/** Values a second, 0 for the sample's own. */
		int32 Rate = 0;
		/** 0 to 63, and more for what is heard everywhere. */
		int32 Volume = 0;
		/** 0 left, 32 middle, 64 right. */
		int32 Pan = 32;
	};

	/** What the music does after a step. */
	enum class EMusicOrder : uint8
	{
		GoesOn,
		/** Plays again after it was stopped, from where it was. */
		Resumes,
		/** The level goes on after a death: a boss's song gives way to the level's own, which goes back to near its beginning. */
		LevelSong,
		FirstBoss,
		SecondBoss,
		Stops,
	};

	/** Something that has gone off and struck all around it. */
	struct FBlast
	{
		int32 X = 0;
		int32 Y = 0;
		/** As the square of a number of pixels. */
		int32 Reach = 0;
		/** Whose it was. */
		int32 Maker = 0;
		/** One without a reach strikes so hard all that its player sees. */
		int32 InSight = 0;
	};

	/** Where somebody is whom seekers fly to, in 65536ths of a pixel. */
	struct FQuarry
	{
		int32 X = 0;
		int32 Y = 0;
	};

	/** What a step shows and lets be heard. */
	struct FPlayOutput
	{
		std::vector<FPicture> Pictures;
		/** Those that come after the players' own, until these are there too. */
		std::vector<FPicture> OverPlayers;
		std::vector<FSoundOrder> Sounds;
		EMusicOrder Music = EMusicOrder::GoesOn;
		/** Numbers of the language's texts that are told to all. */
		std::vector<int32> News;
		/** For whom this game knows nothing of, but who is in the level too. */
		std::vector<FBlast> Blasts;
		/** Whom seekers find in the next step beside the game's own objects: the enemies of the first game. */
		std::vector<FQuarry> Quarry;
		/** The level when its players went off into a side level: ReturnToLevel brings them back to it. */
		std::shared_ptr<const FPlayState> Left;
		/** Who would have been hurt, where that is another game's affair. */
		std::array<bool, MostPlayers> Struck{};
		/** Who was hit, if only their shield or their bird. */
		std::array<bool, MostPlayers> Hurt{};
		/** How near to each of them something went off: 1 where they are, 0 where nobody feels it any more. */
		std::array<float, MostPlayers> Blast{};
		/** Room for a picture that is taken apart. */
		std::vector<uint8> Scratch;

		void Clear()
		{
			Pictures.clear();
			OverPlayers.clear();
			Sounds.clear();
			News.clear();
			Blasts.clear();
			Left.reset();
			Struck.fill(false);
			Hurt.fill(false);
			Blast.fill(0.0f);
			Music = EMusicOrder::GoesOn;
		}
	};
}
