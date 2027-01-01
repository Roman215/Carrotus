#pragma once

#include "Jazz1/Menus/Menus.h"
#include "Presentation/ColouredPicture.h"

#include <array>
#include <vector>

namespace Carrotus::Jazz1
{
	/** The pictures beside the episodes, one for each, and how one turns into the next. */
	class FEpisodePictures
	{
	public:
		/** They can stand so many rows higher than in the original, where more lines have to go below them. */
		explicit FEpisodePictures(const FMenus& Menus, int32 InRaised = 0) : Raised(InRaised), Menu(Menus) {}

		FMenuBox Frame() const { return {163, 49 - Raised, 163 + 0x87, 49 + 0x6f - Raised}; }
		const int32 Raised;

		/** One of those the game has itself. */
		void AddOwn(std::size_t Episode);
		/** Another one, made to fit: as much of it as goes into the frame, from its top on. */
		void Add(const FColouredPicture& Picture);

		void Draw(FMenuPage& Page, int32 Episode) const;
		/**
		 * Lets one fade into the other, all in grey, while the old one slides away to the left, or to the right. Any key ends
		 * it at once.
		 */
		TScript<> Turn(FMenus& Menus, int32 From, int32 Into, bool bToLeft) const;

		/** The colours of the whole screen while one is seen. */
		const FColourSet& ColoursOf(int32 Episode) const { return Pictures[static_cast<std::size_t>(Episode)].Colours; }

	private:
		struct FPicture
		{
			std::vector<uint8> Pixels;
			FColourSet Colours{};
			std::array<uint8, 256> Brightness{};

			uint8 At(int32 X, int32 Y) const;
		};

		/** Colours are the game's own of these pictures, but for those of Pixels. */
		void Add(std::vector<uint8> Pixels, const FColourSet& Colours);

		const FMenus& Menu;
		std::vector<FPicture> Pictures;
	};
}
