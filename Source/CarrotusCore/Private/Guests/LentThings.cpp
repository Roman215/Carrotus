#include "Guests/LentThings.h"

#include "Jazz2/Play/StepContext.h"

#include <algorithm>
#include <iterator>

namespace Carrotus::Guests
{
	namespace
	{
		namespace Thing = Jazz2::Thing;
		namespace Event = Jazz2::Event;

		/** Each from the first to the last. */
		struct FStretch
		{
			int32 First;
			int32 Last;
		};

		constexpr FStretch Fitting[] = {
			{Event::Hurt, Event::Hurt},
			{Event::HPole, Event::FlyOff},
			{Event::BeltRight, Event::LevelEndsByWarp},
			{Event::FloatUp, Event::RockRolls},
			{Thing::IceAmmo, Thing::Bomb},
			{Thing::AmmoCrate, Thing::FlameBox},
			{Thing::Airboard, Thing::GemCrate},
			{Thing::Carrot, Thing::LightningShield},
			{Thing::ExtraLife, Thing::EndSign},
			{Thing::SaveSign, Thing::SaveSign},
			{Thing::RedSpring, Thing::Invincibility},
			{Thing::RedSideSpring, Thing::BlueSideSpring},
			{Thing::FlyCarrot, Thing::TufTurtle},
			{Thing::LabRat, Thing::Sucker},
			{Thing::Cheshire1, Thing::Hatter},
			{Thing::Skeleton, Thing::Helmut},
			{Thing::Demon, Thing::Demon},
			{Thing::DragonFly, Thing::Strawberry},
			{Thing::FloatingSucker, Thing::StandingMonkey},
			{Thing::Raven, Thing::SmallTree},
			{Thing::Crab, Thing::Crab},
			{Thing::CarrotusPole, Event::Tube},
			{Thing::FruitPlatform, Thing::SpikeBall},
			{Thing::TntPower, Thing::ElectroPower},
			{Thing::SpikeBall3D, Thing::SpikeBall3D},
			{Thing::Bees, Thing::Copter},
			{Thing::JunglePole, Thing::BigBox},
			{Thing::Butterfly, Thing::BeeBoy},
			{Event::WarpTarget, Event::WarpTarget},
			{Thing::XmasTurtle, Thing::XmasSparks},
		};
	}

	bool CanBeLent(uint32 Word)
	{
		constexpr uint32 PriceMask = 0xff << (Jazz2::EventWord::ParameterShift + 8);
		const auto Number = static_cast<int32>(Word & Jazz2::EventWord::NumberMask);
		// Nobody has coins there to pay with.
		const bool bIsFree = Number != Event::Warp || (Word & PriceMask) == 0;
		return bIsFree && std::ranges::any_of(Fitting, [Number](const FStretch& Each) { return Number >= Each.First && Number <= Each.Last; });
	}
}
