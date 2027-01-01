#pragma once

#include "Jazz1/Formats/Planet.h"
#include "Jazz1/Menus/FlyingPictures.h"
#include "Jazz1/Menus/FlyingStars.h"
#include "Jazz1/Menus/Menus.h"

#include <array>
#include <string>
#include <vector>

namespace Carrotus::Jazz1
{
	/** A world somebody has been to, and what of it they have seen. */
	struct FStageWorld
	{
		FPlanet Planet;
		std::string Episode;
		/** The titles of its levels, one at least. */
		std::vector<std::string> Levels;
	};

	struct FStagePlace
	{
		std::size_t World = 0;
		std::size_t Level = 0;
	};

	/** The worlds as planets side by side among the stars: the player goes along them, and lands on one. */
	class FStageMap
	{
	public:
		/** There has to be a world; First is where the player is at first. */
		FStageMap(FMenus& InMenus, std::vector<FStageWorld> InWorlds, FStagePlace First);
		FStageMap(const FStageMap&) = delete;
		FStageMap& operator=(const FStageMap&) = delete;

		/** Until the player has chosen a level, and is on the way there; false where they go back, and the screen is black. */
		TScript<bool> Choose();
		FStagePlace Place() const { return Chosen; }

		/** Goes on for a step. */
		TScript<> Fly();
		/** Onto the planet, which Escape cuts short. Leaves the screen white. */
		TScript<> Land();

	private:
		/** So many worlds can be seen at once, each in colours of its own. */
		static constexpr std::size_t SeenWorlds = 8;
		static constexpr std::size_t ColoursOfWorld = 25;
		static constexpr int32 FullLight = 32;

		struct FGlobe
		{
			FFlyingPicture Picture;
			std::vector<FColour> Colours;
		};

		static FGlobe GlobeOf(const FPlanet& Planet);
		FFlyingPicture Written(std::string_view Text, bool bIsLarge, uint8 FirstShade) const;
		void Write();
		void Move();
		void Draw();
		void DrawGlobes(FMenuPage& Page, FColourSet& Colours) const;
		void DrawWords(FMenuPage& Page) const;

		FMenus& Menus;
		std::vector<FStageWorld> Worlds;
		std::vector<FGlobe> Globes;
		FStagePlace Chosen;

		FFlyingStars Stars;
		/** The stars alone: they take off what they have put there. */
		FMenuPage Sky;
		/** Where on the way from the first world to the last the viewer is, in 256ths of a pixel. */
		int32 At = 0;
		/** The chosen planet's width, and how far the others have gone aside, in 64ths of the usual. */
		int32 Size = FPlanet::Width;
		int32 Spread = FPlanet::Width;
		int32 Light = 0;
		/** Of the planet's name, which grows as it comes. */
		int32 NameSize = 0;
		bool bIsChosen = false;

		FFlyingPicture Title;
		FFlyingPicture Name;
		FFlyingPicture Episode;
		std::vector<FFlyingPicture> Levels;
	};
}
