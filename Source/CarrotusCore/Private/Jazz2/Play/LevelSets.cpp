#include "Jazz2/Play/Objects.h"

#include <array>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** Always there, in this order. */
		constexpr int32 AlwaysThere[] = {AnimationSet::Font, AnimationSet::Jazz, AnimationSet::Spaz, AnimationSet::SpazTwo, AnimationSet::Lori, AnimationSet::LoriTwo,
			0x42, 0x5c, 0x39, 0x3f, AnimationSet::Ammo, AnimationSet::Bubbles, AnimationSet::Bird, AnimationSet::Pickups, 0x60, AnimationSet::Explosions, 0x51};

		uint32 Parameter(uint32 Word, int32 Shift, int32 Bits)
		{
			return Word >> (EventWord::ParameterShift + Shift) & ((1u << Bits) - 1);
		}

		int32 SetOfAmbientSound(uint32 Kind)
		{
			constexpr std::array<int32, 3> Sets{0x6f, 0x16, 0x52};
			return Kind < Sets.size() ? Sets[Kind] : static_cast<int32>(Kind);
		}
	}

	std::span<const int32> UsualSets() { return AlwaysThere; }

	bool IsLeftOut(uint32 Word, const FPlayWorld& World)
	{
		if ((Word & EventWord::NumberMask) == 0)
		{
			return false;
		}
		switch (Word >> EventWord::DifficultyShift & EventWord::DifficultyMask)
		{
		case 1:
			return World.Difficulty >= 1;
		case 2:
			return World.Difficulty < 2;
		case 3:
			return World.PlayerCount == 1;
		default:
			return false;
		}
	}

	int32 SetOfWord(uint32 Word)
	{
		constexpr int32 Chuck = 0x15;
		switch (const int32 Number = static_cast<int32>(Word & EventWord::NumberMask); Number)
		{
		case Thing::AmbientSound:
			return SetOfAmbientSound(Parameter(Word, 0, 8));
		case Thing::Warp:
			return SetOfWarp(Parameter(Word, 8, 8));
		case Thing::Generator:
			return SetOfEvent(static_cast<int32>(Parameter(Word, 0, 8)));
		case Event::TurnsToFrog:
			return AnimationSet::Frog;
		case Thing::CagedBird:
			return Parameter(Word, 0, 1) == 1 ? Chuck : NoSet;
		default:
			return Number >= Event::FirstObject ? SetOfEvent(Number) : NoSet;
		}
	}
}
