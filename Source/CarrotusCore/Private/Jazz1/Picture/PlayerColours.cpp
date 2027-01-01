#include "Jazz1/Picture/PlayerColours.h"

#include <algorithm>
#include <functional>
#include <numeric>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr std::size_t WetHalf = 0x80;

		/** The colours a character brings as Theirs has them, and all others as Rest does, looked up at these numbers. */
		FColourSet Together(const FHeroLook& Look, const FColourSet& Theirs, const FColourSet& Rest, std::size_t RestAt)
		{
			FColourSet All{};
			for (std::size_t Number = 0; Number < All.size(); ++Number)
			{
				All[Number] = Look.Colours.AtNumbers()[Number] ? Theirs[Number] : Rest[Number | RestAt];
			}
			return All;
		}
	}

	FPlayerColours::FPlayerColours(const FColourSet& OfLevel)
	{
		std::array<uint8, 16> ByLight{};
		std::iota(ByLight.begin(), ByLight.end(), uint8{0});
		std::ranges::stable_sort(ByLight, std::ranges::greater{},
			[&OfLevel](uint8 Number)
			{
				const FColour& Colour = OfLevel[Number];
				return Colour[0] + Colour[1] + Colour[2];
			});
		for (std::size_t Shade = 0; Shade < OwnShades.size(); ++Shade)
		{
			OwnShades[Shade] = ByLight[Shade % 8 * 2];
		}
	}

	void FPlayerColours::Set(const FLevel& Level, const FPlayState& State, const FGuests& Guests, const FHeroes& Heroes)
	{
		Groups.clear();
		const auto InTurn = [&State](std::size_t Place) { return (static_cast<std::size_t>(State.Turn) + Place) % FPlayState::MostPlayers; };
		for (std::size_t Place = 0; Place < Guests.size(); ++Place)
		{
			if (const IGuest* const Guest = Guests[InTurn(Place)]; Guest != nullptr)
			{
				Add(Level, Guest->Colours(), nullptr, InTurn(Place));
			}
		}
		for (std::size_t Place = 0; Place < Heroes.size(); ++Place)
		{
			if (const FHeroImages* const Hero = Heroes[InTurn(Place)]; Hero != nullptr)
			{
				Add(Level, Hero->Look->Colours.In({}), Hero->Look, InTurn(Place));
			}
		}
		ForEach(
			[&](FPlayColours& Colours)
			{
				Colours.Begin(Level, State, {}, {});
				Colours.EndFade();
			});
	}

	void FPlayerColours::Add(const FLevel& Level, const FColourSet& Own, const FHeroLook* Hero, std::size_t Player)
	{
		auto Known = std::ranges::find_if(Groups, [&](const FGroup& Group) { return Group.Hero == Hero && Group.Own == Own; });
		if (Known == Groups.end())
		{
			Known = Groups.emplace(Groups.end());
			Known->Own = Own;
			Known->Hero = Hero;
			Known->Dry.SetOthers(Own);
			Known->Wet.SetInWater(Level, Own);
		}
		Known->Members[Player] = true;
	}

	FColourSet FPlayerColours::ShownDry(const FGroup& Group, const FColourSet& Level)
	{
		return Group.Hero != nullptr ? Together(*Group.Hero, Group.Dry.Shown(), Level, 0) : Group.Dry.Shown();
	}

	FColourSet FPlayerColours::ShownWet(const FGroup& Group, const FColourSet& Level)
	{
		return Group.Hero != nullptr ? Together(*Group.Hero, Group.Wet.Shown(), Level, WetHalf) : Group.Wet.Shown();
	}

	FColourSet FPlayerColours::InGlass(const FColourSet& Level) const
	{
		FColourSet Shades{};
		for (std::size_t Number = 0; Number < Shades.size(); ++Number)
		{
			Shades[Number] = Level[(Number & ~(OwnShades.size() - 1)) + OwnShades[Number % OwnShades.size()]];
		}
		return Shades;
	}

	void FPlayerColours::ShowIn(const FLevel& Level, FFrame& Frame)
	{
		GuestSets = {};
		HeroSets = {};
		const FColourSet OfLevel = Frame.Colours.front();
		for (std::size_t Index = 0; Index < Groups.size(); ++Index)
		{
			const FGroup& Group = Groups[Index];
			const bool bIsGuest = Group.Hero == nullptr;
			const uint8 Set = Index == 0 && bIsGuest ? IGuest::OwnColours : static_cast<uint8>(Frame.Colours.size());
			Frame.Colours.resize(std::max<std::size_t>(Frame.Colours.size(), Set + 1u));
			Frame.Colours[Set] = ShownDry(Group, OfLevel);
			FWholeSet& Whole = Frame.WholeSets.emplace_back(FWholeSet{Set, Set});
			if (Level.HasWater())
			{
				Whole.Wet = static_cast<uint8>(Frame.Colours.size());
				Frame.Colours.push_back(ShownWet(Group, OfLevel));
			}
			// Characters have their shades in the level's order, from light to dark.
			Whole.InGlass = static_cast<uint8>(Frame.Colours.size());
			Frame.Colours.push_back(bIsGuest ? InGlass(OfLevel) : OfLevel);
			for (std::size_t Player = 0; Player < Group.Members.size(); ++Player)
			{
				uint8& Its = (bIsGuest ? GuestSets : HeroSets)[Player];
				Its = Group.Members[Player] ? Set : Its;
			}
		}
	}
}
