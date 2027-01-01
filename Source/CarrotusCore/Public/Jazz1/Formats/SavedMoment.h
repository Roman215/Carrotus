#pragma once

#include "Jazz1/Play/PlayState.h"
#include "Presentation/ColouredPicture.h"

#include <memory>
#include <optional>
#include <span>
#include <vector>

namespace Carrotus::Jazz1
{
	/** What a player brings along into a level. */
	struct FBelongings
	{
		uint32 Score = 0;
		int16 Lives = 0;
		int16 ShieldHits = 0;
		int16 Bird = 0;
		std::array<uint16, WeaponCount> Ammo{};
		uint8 Weapon = 0;
		uint8 bRapidFire = 0;
		int16 RapidFireWait = 0;

		static FBelongings Of(const FPlayer& Player);
		void GiveTo(FPlayer& Player) const;
	};

	/** What a saved game of the port keeps beyond the original's: the very moment it was saved in. */
	struct FSavedMoment
	{
		/** The size of the second game's pictures of its saved games. */
		static constexpr int32 PictureWidth = 80;
		static constexpr int32 PictureHeight = 50;

		/** What the player saw then. */
		std::shared_ptr<const FColouredPicture> Picture;
		std::vector<FBelongings> Belongings;
		/** How much of the level was awake around the view. */
		int32 AwakeWidth = 0;
		int32 AwakeRows = 0;
		/** Nothing where a version of the port has written it that keeps a level otherwise: then the level begins anew, with what the players had. */
		std::shared_ptr<const FPlayState> Play;
		/** What the second game's things in the level keep of themselves (IAnnex::Keep); empty where it has none. */
		std::vector<uint8> Annex;
	};

	/** Another number whenever a level's state is laid out otherwise. */
	uint32 LayoutOfPlay();

	std::vector<uint8> WriteMoment(const FSavedMoment& Moment);
	std::optional<FSavedMoment> ReadMoment(std::span<const uint8> Bytes);
}
