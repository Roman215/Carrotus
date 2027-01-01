#include "Jazz1/Picture/BroughtColours.h"

namespace Carrotus::Jazz1
{
	FBroughtColours::FBroughtColours(const FLevel& Level) : bHasWater(Level.HasWater())
	{
		if (Level.Brought == nullptr)
		{
			return;
		}
		for (const FColourSet& Colours : Level.Brought->Colours)
		{
			FWorld& World = Worlds.emplace_back();
			World.Dry.SetOthers(Colours);
			World.Wet.SetInWater(Level, Colours);
		}
	}

	void FBroughtColours::ShowIn(FFrame& Frame, const IGuest* Freezes) const
	{
		if (Worlds.empty())
		{
			return;
		}
		Frame.Colours.resize(First, Frame.Colours.front());
		for (std::size_t World = 0; World < Worlds.size(); ++World)
		{
			const uint8 Dry = SetOf(World);
			const uint8 Frozen = InIce(Dry);
			const FColourSet Shown = Worlds[World].Dry.Shown();
			Frame.Colours.push_back(Shown);
			Frame.Colours.push_back(Worlds[World].Wet.Shown());
			Frame.Colours.push_back(Freezes != nullptr ? Freezes->InIce(Shown) : Shown);
			// Every world has its shades at the numbers of the level's.
			Frame.WholeSets.push_back({Dry, bHasWater ? static_cast<uint8>(Dry + 1) : Dry, 0});
			Frame.WholeSets.push_back({Frozen, Frozen, 0});
		}
	}
}
