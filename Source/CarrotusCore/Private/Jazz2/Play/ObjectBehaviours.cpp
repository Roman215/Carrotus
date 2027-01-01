#include "Jazz2/Play/Objects.h"

#include <array>

namespace Carrotus::Jazz2
{
	namespace
	{
		using FStep = void (*)(FStepContext&, int32);

		constexpr std::array<FStep, static_cast<std::size_t>(EBehaviour::Count)> Steps{
			nullptr,
#define CARROTUS_JAZZ2_STEP(Name) &Step##Name,
			CARROTUS_JAZZ2_BEHAVIOURS(CARROTUS_JAZZ2_STEP)
#undef CARROTUS_JAZZ2_STEP
		};
	}

	void StepBehaviour(FStepContext& C, int32 Index)
	{
		if (const EBehaviour Behaviour = C.Object(Index).Behaviour; Behaviour != EBehaviour::None)
		{
			Steps[static_cast<std::size_t>(Behaviour)](C, Index);
		}
	}
}
