#pragma once

#include "Jazz1/Formats/BroughtArt.h"
#include "Jazz1/Picture/PlayColours.h"
#include "Presentation/Frame.h"

#include <vector>

namespace Carrotus::Jazz1
{
	class IGuest;

	/** The colours of the worlds that a level was brought things from. A frame has them in the same places at every step. */
	class FBroughtColours
	{
	public:
		/** The first of a frame's sets for them, after all others but the players' own. */
		static constexpr uint8 First = 11;

		explicit FBroughtColours(const FLevel& Level);

		/** Which of a frame's sets has those of a world, and which the same in ice. */
		static constexpr uint8 SetOf(std::size_t World) { return static_cast<uint8>(First + World * SetsOfWorld); }
		static constexpr uint8 InIce(uint8 Set) { return static_cast<uint8>(Set + 2); }
		static constexpr bool Has(uint8 Set) { return Set >= First && Set < First + FBroughtArt::MostWorlds * SetsOfWorld; }

		/** Puts them into a frame that has the level's already. Freezes is a guest whose weapon has put something into ice; none where nothing is. */
		void ShowIn(FFrame& Frame, const IGuest* Freezes) const;

		template <typename TDo>
		void ForEach(TDo Do)
		{
			for (FWorld& World : Worlds)
			{
				Do(World.Dry);
				Do(World.Wet);
			}
		}

	private:
		/** Dry, under water, in ice. */
		static constexpr std::size_t SetsOfWorld = 3;

		struct FWorld
		{
			FPlayColours Dry;
			FPlayColours Wet;
		};
		std::vector<FWorld> Worlds;
		bool bHasWater;
	};
}
