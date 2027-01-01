#pragma once

#include "Foundation/Types.h"

namespace Carrotus
{
	/** The weapons beside the blaster, in the second game's order. The first game's toaster, missile, launcher and TNT go by those they come nearest to. */
	enum class EArm : uint8
	{
		Bouncer,
		Ice,
		Seeker,
		Missile,
		Toaster,
		Tnt,
		Pepper,
		Electro,
	};
	inline constexpr int32 ArmCount = 8;

	/** Some of the weapons. */
	class FArmSet
	{
	public:
		bool Has(EArm Arm) const { return (Bits >> static_cast<int32>(Arm) & 1) != 0; }
		void Turn(EArm Arm) { Bits = static_cast<uint8>(Bits ^ 1 << static_cast<int32>(Arm)); }

		bool operator==(const FArmSet&) const = default;

	private:
		uint8 Bits = 0;
	};
}
