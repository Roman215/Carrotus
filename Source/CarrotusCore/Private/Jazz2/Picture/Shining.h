#pragma once

#include "Jazz2/Play/StepContext.h"

namespace Carrotus::Jazz2
{
	/** What lights a dark level shines, and so does what a shot bursts into. */
	inline bool Shines(const FPlayState& State, const FPicture& Picture)
	{
		if ((Picture.Key & FPicture::OfFirstThings) != 0)
		{
			return Picture.bShines;
		}
		const auto Index = static_cast<std::size_t>(Picture.Key & 0xffff);
		if (Index == 0 || Index >= State.Objects.size() || State.Objects[Index].Behaviour == EBehaviour::None)
		{
			return false;
		}
		const FObject& Object = State.Objects[Index];
		// Enemies and pickups vanish too, by a behaviour of its own.
		const bool bVanishes = Object.Class == ObjectClass::Vanishing && Object.Behaviour != EBehaviour::Vanishing;
		return Object.LightType != 0 || bVanishes || (Object.Class == ObjectClass::Shot && Object.State == ObjectState::Bursts);
	}
}
