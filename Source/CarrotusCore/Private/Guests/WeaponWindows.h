#pragma once

#include "Foundation/Colour.h"
#include "Jazz1/Formats/PanelPictures.h"
#include "Jazz1/Play/Guest.h"
#include "Jazz2/Formats/AnimationLibrary.h"
#include "Jazz2/Play/PlayerState.h"

namespace Carrotus::Guests
{
	/** Which picture the window for weapons on the first game's panel shows for each of the second game's, plain and powered up; Spaz has a blaster of his own then. */
	struct FWeaponWindows
	{
		std::array<uint8, Jazz2::WeaponCount> Plain{};
		std::array<uint8, Jazz2::WeaponCount> Powered{};
		uint8 PoweredOfSpaz = 0;

		uint8 Of(const Jazz2::FPlayer& Player) const;
	};

	/**
	 * Weapons that both games have keep the first one's picture. For the others one is added, made as those are: the second game's
	 * signs one after another with arrows between them, in the panel's colours, and the weapon's name below.
	 */
	FWeaponWindows AddWeaponWindows(Jazz1::FPanelPictures& Pictures, const FColourSet& PanelColours, const Jazz2::FAnimationSet& Ammo, const FColourSet& FigureColours);

	/** The same for the weapons that the first game's levels have numbers for from FirstLentWeapon on, in these inks alone: the pixels of one after another. */
	std::vector<uint8> PaintLentWindows(std::span<const Jazz1::FPanelInk> Inks, const Jazz2::FAnimationSet& Ammo, const FColourSet& FigureColours);
}
