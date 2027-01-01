#pragma once

#include "Foundation/Colour.h"
#include "Jazz2/Formats/AnimationLibrary.h"
#include "Mods/OwnColours.h"

#include <array>
#include <memory>
#include <vector>

namespace Carrotus::Jazz2
{
	/** One of the first game's weapons. */
	struct FFirstWeapon
	{
		/** In pixels a step. */
		struct FShot
		{
			int32 Ahead = 0;
			int32 Down = 0;
		};

		/** All leave together. */
		std::vector<FShot> Shots;
		/** They fall, and end only when they have met many walls. */
		bool bBounces = false;
		int32 Sound = 0;
		int32 WallSound = 0;
	};

	/** The Jazz of the first game as one of this game's characters (Character::FirstJazz), and the weapons he has at home, which anybody can carry. */
	struct FFirstJazz
	{
		/** His pictures stand in the order of the others' poses. One more is him beside the number of his lives, and one how he looks in the menus at each difficulty. */
		static constexpr int32 Face = 0x4e;
		static constexpr int32 Portraits = 0x4f;
		static constexpr int32 PoseCount = Portraits + 1;
		/** Then what each of his weapons fires, ahead and upwards, how that bursts, and a blast. */
		static constexpr int32 Shots = PoseCount;
		static constexpr std::size_t WeaponCount = 4;
		static constexpr int32 Burst = Shots + 2 * static_cast<int32>(WeaponCount);
		static constexpr int32 Blast = Burst + 1;
		/** The numbers his pictures are painted in, which are the tileset's for everything else. */
		static constexpr std::size_t FirstColour = 0x60;
		static constexpr std::size_t ColourCount = 0x60;
		static constexpr int32 Speeds = 17;

		/** His pictures and his voice, whose samples are numbered on from those of this game. */
		FAnimationSet Set;
		std::array<FColour, ColourCount> Colours{};
		/** Poses that go by as they do at home: a picture for so many steps, by the pixels he goes in one. */
		std::array<bool, PoseCount> bOwnPace{};
		std::array<int32, Speeds> StepsOfPicture{};
		/** The steps he stands still for before he shows that he waits, and for which he then does. */
		int32 StandsFor = 0;
		int32 WaitsFor = 0;

		int32 JumpSound = 0;
		int32 HurtSound = 0;
		int32 WaitSound = 0;
		int32 EndSound = 0;
		/** Of the way to another planet: as it comes in sight, and at the landing. */
		int32 PlanetSound = 0;
		int32 LandingSound = 0;

		/** The first game's blaster, toaster, missile and launcher. */
		std::array<FFirstWeapon, WeaponCount> Weapons{};

		/** The portraits have colours of their own. */
		FColourSet PortraitColours{};

		/** What a character of the player's own who plays like him brings besides: colours at numbers above his, and the face beside the lives on the first game's panel. */
		Mods::FOwnColours Own;
		std::vector<uint8> OnPanel;
	};

	/** The set lives as long as somebody has it. */
	inline std::shared_ptr<const FAnimationSet> PicturesOf(const std::shared_ptr<const FFirstJazz>& Jazz) { return {Jazz, &Jazz->Set}; }
}
