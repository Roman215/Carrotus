#include "Input/ControllerSlots.h"

#include <algorithm>

namespace Carrotus
{
	std::optional<int32> FControllerSlots::Connect(int32 Device)
	{
		auto Slot = std::ranges::find(Slots, Device, &FSlot::Device);
		if (Slot == Slots.end())
		{
			Slot = std::ranges::find(Slots, false, &FSlot::bIsThere);
		}
		if (Slot == Slots.end())
		{
			return std::nullopt;
		}
		*Slot = {Device, true};
		return static_cast<int32>(Slot - Slots.begin());
	}

	std::optional<int32> FControllerSlots::Disconnect(int32 Device)
	{
		const std::optional<int32> Number = NumberOf(Device);
		if (Number)
		{
			Slots[static_cast<std::size_t>(*Number)].bIsThere = false;
		}
		return Number;
	}

	std::optional<int32> FControllerSlots::NumberOf(int32 Device) const
	{
		const auto Slot = std::ranges::find_if(Slots, [Device](const FSlot& Each) { return Each.bIsThere && Each.Device == Device; });
		return Slot != Slots.end() ? std::optional(static_cast<int32>(Slot - Slots.begin())) : std::nullopt;
	}

	std::optional<int32> FControllerSlots::DeviceOf(int32 Number) const
	{
		if (Number < 0 || Number >= ControllerCount || !Slots[static_cast<std::size_t>(Number)].bIsThere)
		{
			return std::nullopt;
		}
		return Slots[static_cast<std::size_t>(Number)].Device;
	}
}
