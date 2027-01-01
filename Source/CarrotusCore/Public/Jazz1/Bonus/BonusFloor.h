#pragma once

#include "Jazz1/Bonus/Bonus.h"
#include "Jazz1/Bonus/BonusPage.h"

#include <vector>

namespace Carrotus::Jazz1
{
	/** How finely the ground is drawn: a colour for so many pixels side by side. The game lets the player choose. */
	enum class EFloorDetail : uint8
	{
		Fours,
		Twos,
		Ones,
	};

	/** The place a bonus stage is seen from, and what of it moves the picture. */
	struct FBonusMoment
	{
		uint32 X = 0;
		uint32 Y = 0;
		int16 Angle = 0;
		int16 Height = 0;
		/** How far a jump lifts the player on the picture. */
		int16 Rise = 0;
	};

	/**
	 * The ground of a bonus stage. Only 128 pixels around the player are known of it, and what is farther away shows them
	 * again.
	 */
	class FBonusFloor
	{
	public:
		void Begin(const FBonusWorld& World, const FBonusMoment& Now);
		/** Brings the ground around the player along with them. */
		void Follow(const FBonusWorld& World, const FBonusMoment& Now);
		/** Whole is the stage where its true ground is to be seen, however far away; without it only what is known is. */
		void Draw(FBonusPage& Page, const FBonusMoment& Now, EFloorDetail Detail, const FBonusWorld* Whole = nullptr) const;

	private:
		void TakeColumn(const FBonusWorld& World, uint32 Column, uint32 FirstRow);
		void TakeRow(const FBonusWorld& World, uint32 Row, uint32 FirstColumn);
		uint8& At(uint32 Column, uint32 Row) { return Around[(Row & 0xff) << 8 | (Column & 0xff)]; }

		/** Pixels, each at the place its coordinates have for good. */
		std::vector<uint8> Around;
		uint32 FirstX = 0;
		uint32 FirstY = 0;
	};
}
