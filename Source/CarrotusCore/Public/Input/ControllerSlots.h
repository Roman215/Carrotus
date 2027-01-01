#pragma once

#include "Foundation/Types.h"
#include "Input/Actions.h"

#include <array>
#include <optional>

namespace Carrotus
{
	/**
	 * Which number each controller has. It keeps it while it is there and gets it back when it returns, as long as no other has come
	 * in the meantime: one that comes takes the first number nobody has, so that whoever lost theirs can go on with another.
	 */
	class FControllerSlots
	{
	public:
		/** The number a device has from now on; none for one that is too many. Devices are told apart by what is not negative. */
		CARROTUSCORE_API std::optional<int32> Connect(int32 Device);
		/** The number it had; none for one that had none. */
		CARROTUSCORE_API std::optional<int32> Disconnect(int32 Device);

		CARROTUSCORE_API std::optional<int32> NumberOf(int32 Device) const;
		/** The device there is with a number. */
		CARROTUSCORE_API std::optional<int32> DeviceOf(int32 Number) const;

	private:
		struct FSlot
		{
			static constexpr int32 Nobody = -1;

			/** The last one that had the number. */
			int32 Device = Nobody;
			bool bIsThere = false;
		};
		std::array<FSlot, ControllerCount> Slots{};
	};
}
