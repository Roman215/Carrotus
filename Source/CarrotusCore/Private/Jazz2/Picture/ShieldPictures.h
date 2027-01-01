#pragma once

#include "Jazz2/Picture/ViewContext.h"

#include <vector>

namespace Carrotus::Jazz2
{
	/** What the shields are made of, and how they look around their players. */
	class FShieldPictures
	{
	public:
		static constexpr int32 TextureSide = 128;

		explicit FShieldPictures(std::vector<uint8> InFire);

		/** Waves through one another, TextureSide to both sides: the plasma's, and those of the menu over a level. */
		static std::vector<uint8> MakeWaves();

		void Add(const FViewContext& C, const FPicture& Picture) const;

	private:
		void AddBubble(const FViewContext& C, const FPicture& Picture) const;
		void AddPlasma(const FViewContext& C, const FPicture& Picture) const;
		void AddFire(const FViewContext& C, const FPicture& Picture) const;
		void AddShine(const FViewContext& C, const FPicture& Picture) const;

		std::vector<uint8> Waves;
		/** The fire's, from the player's files. */
		std::vector<uint8> Fire;
	};
}
