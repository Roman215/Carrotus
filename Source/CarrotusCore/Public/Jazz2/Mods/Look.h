#pragma once

#include "Foundation/Result.h"
#include "Jazz2/Formats/AnimationLibrary.h"
#include "Mods/OwnColours.h"

#include <memory>
#include <optional>
#include <span>
#include <vector>

namespace Carrotus::Mods
{
	struct FCharacter;
}

namespace Carrotus::Jazz2
{
	class FSetsColours;
	struct FFirstJazz;

	/**
	 * What one of the player's characters looks and sounds like in play. Play goes by the rabbit it plays like: to that it is the same
	 * whether anybody wears a look or not.
	 */
	struct FLook
	{
		/** One of the rabbit's sets as it is with this character. */
		struct FSet
		{
			int32 Number = 0;
			std::shared_ptr<const FAnimationSet> Shown;
		};

		/** The rabbit, by its number in FPlayer. */
		int32 Character = 0;
		/** Its figure and voice, and the set with the faces beside the lives; only those that are otherwise than the rabbit's. */
		std::vector<FSet> Sets;
		/** Of the figure and the face. */
		Mods::FOwnColours Colours;
		/** The number of the first of its samples, where those of Sets stand one after the other behind the game's. */
		int32 FirstSample = 0;
		/** Of who plays like the first game's Jazz: the colours that are his, and the face on that game's panel. */
		std::shared_ptr<const FFirstJazz> FirstJazz;

		/** The set that stands for one of the rabbit's; nothing where that is as it was. */
		CARROTUSCORE_API std::shared_ptr<const FAnimationSet> Find(int32 Number) const;
		/** What is heard for a sample of the rabbit's; nothing for one that is not of its voice. */
		CARROTUSCORE_API std::optional<int32> SampleFor(int32 Sample) const;
		CARROTUSCORE_API std::vector<FSample> Samples() const;
	};

	/** The sets that are a rabbit's: itself in one part or two, its voice, and what it says at the end of a level. */
	std::span<const int32> SetsOf(int32 Character);

	/** The pictures of a rabbit in the menus: how it turns to the player, its name, and how it looks at each difficulty. */
	struct FMenuPictures
	{
		int32 Turning = 0;
		int32 Name = 0;
		int32 Difficulties = 0;
		/** Some were painted from the last picture to the first. */
		bool bTurnsBack = false;
		bool bNameRunsBack = false;
	};
	/** Nothing for who is not of this game. */
	CARROTUSCORE_API std::optional<FMenuPictures> MenuPicturesOf(int32 Character);
	/** The animation of a rabbit's face beside its lives, among those of AnimationSet::Explosions. */
	CARROTUSCORE_API int32 FaceOf(int32 Character);

	/** The rabbit that a character of the player's is to play, by its number in FPlayer. */
	CARROTUSCORE_API int32 RabbitOf(const Mods::FCharacter& Who);
	/** Colours and library are the second game's. */
	CARROTUSCORE_API TResult<FLook> ReadLook(const FSetsColours& Colours, const FAnimationLibrary& Library, const Mods::FCharacter& Who);
	/** The same for one who plays like the first game's Jazz, as they are read from that game. */
	CARROTUSCORE_API FLook LookOf(std::shared_ptr<const FFirstJazz> Jazz);
}
