#include "Jazz1/Picture/HeroImages.h"

#include "Jazz1/Picture/GuestSigns.h"

#include <algorithm>
#include <set>
#include <span>

namespace Carrotus::Jazz1
{
	namespace
	{
		/** The sprites of his moves and of his board, and none that only look the same number up for something else. */
		std::set<std::size_t> SpritesOfHim(const FLevel& Level)
		{
			std::set<std::size_t> Sprites;
			const auto Add = [&](uint8 Number)
			{
				const FAnimation& Looks = Level.Animations[std::min<std::size_t>(Number, Level.Animations.size() - 1)];
				Sprites.insert(Looks.Sprites.begin(), Looks.Sprites.begin() + std::min<int32>(Looks.FrameCount, FAnimation::MaxFrames));
			};
			std::ranges::for_each(Level.PlayerAnimations[0], Add);
			Add(Level.BoardLeft);
			Add(Level.BoardRight);
			return Sprites;
		}
	}

	FHeroImages AddHero(const FPlayWorld& World, const FHeroLook& Look, const FColourSet& Colours, FPlayImages& Images)
	{
		FHeroImages Hero;
		Hero.Look = &Look;
		for (const std::size_t Number : SpritesOfHim(World.Level))
		{
			if (const auto Own = Look.Sprites.find(Number); Own != Look.Sprites.end())
			{
				Hero.Sprites[Number] = AddSprite(Images.Sheet, Own->second);
			}
		}
		if (!Look.OnPanel.empty())
		{
			Hero.OnPanel = Images.Sheet.Add(FHeroLook::FaceWidth, FHeroLook::FaceHeight, Look.OnPanel);
		}
		Hero.InLevel = ShowHeroOnSigns(World, Look, Colours, Images);
		return Hero;
	}
}
