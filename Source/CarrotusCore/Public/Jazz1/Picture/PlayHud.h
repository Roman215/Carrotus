#pragma once

#include "Foundation/Colour.h"
#include "Jazz1/Play/Guest.h"
#include "Jazz1/Play/Hero.h"
#include "Presentation/Frame.h"

#include <vector>

namespace Carrotus
{
	class FImageSheet;
}

namespace Carrotus::Jazz1
{
	/** What the player has, as far as the panel has come with showing it. */
	struct FHudContent
	{
		int32 Score = 0;
		int32 Seconds = 0;
		int32 Tenths = 0;
		bool bEndlessTime = false;
		/** Of as many as the difficulty gives. */
		int32 Hearts = 0;
		int32 Lives = 0;
		uint8 Weapon = 0;
		int32 Ammo = 0;
		/** There is no end to it. */
		bool bEndless = false;
		/** What is left of the enemy whose strength is shown; 0 where there is none. */
		int32 BossHealth = 0;
		int32 BossStrongest = 0;
	};

	/** Shows over the level what the panel tells below it, which then has all of the screen. */
	class IPlayHud
	{
	public:
		virtual ~IPlayHud() = default;

		/** Whose face stands beside the number of lives. */
		virtual void SetHero(EHero Hero) = 0;
		virtual void PutOn(FImageSheet& Sheet) = 0;
		/** Which set of colours a picture of the HUD's has: its own, or that of whoever plays in Jazz's stead. */
		static constexpr uint8 HeroColours = IGuest::HeroColours;
		static constexpr uint8 OwnColours = 2;
		/** Its own, in the shades of the first game, from 0 to 63. */
		virtual const FColourSet& Colours() const = 0;

		/** Another level is shown from here on. */
		virtual void Begin() = 0;
		/** The player has just come into a level, or back into it for the next life. */
		virtual void Greet() = 0;
		virtual void Step(const FHudContent& Now) = 0;
		/** What there is to see on a screen so large in its pixels. Layers are left to who asks. */
		virtual void Show(int32 Width, int32 Height, std::vector<FFrameItem>& Items) = 0;
	};
}
