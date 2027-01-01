#pragma once

#include "Jazz1/Picture/HeroImages.h"
#include "Jazz1/Picture/PlayColours.h"
#include "Jazz1/Play/Play.h"
#include "Presentation/Frame.h"

#include <array>
#include <span>
#include <vector>

namespace Carrotus::Jazz1
{
	/** Who plays in Jazz's stead for each of the players; nobody where he plays himself. */
	using FGuests = std::array<const IGuest*, FPlayState::MostPlayers>;
	/** The player's own characters among those who play as he does; none where one is he, or a guest. */
	using FHeroes = std::array<const FHeroImages*, FPlayState::MostPlayers>;

	/** What the players are painted in besides the level's colours: a guest in none of those, a character of the player's own in a few more. Who have the same share a set. */
	class FPlayerColours
	{
	public:
		/** Of the level, as its file has them. */
		explicit FPlayerColours(const FColourSet& OfLevel);

		/** For the view of the player whose turn it is, whose guest is the first of a frame's own. */
		void Set(const FLevel& Level, const FPlayState& State, const FGuests& Guests, const FHeroes& Heroes);
		/** Puts them into a frame that has the level's already. */
		void ShowIn(const FLevel& Level, FFrame& Frame);

		template <typename TDo>
		void ForEach(TDo Do)
		{
			for (FGroup& Group : Groups)
			{
				Do(Group.Dry);
				Do(Group.Wet);
			}
		}

		/** By player, which of the frame's sets has a guest's colours, and which a character's; the level's for whom has none. */
		std::span<const uint8> OfGuests() const { return GuestSets; }
		std::span<const uint8> OfHeroes() const { return HeroSets; }
		/** The level's own shades behind glass, for the numbers a guest is painted in. */
		FColourSet InGlass(const FColourSet& Level) const;

	private:
		using FSets = std::array<uint8, FPlayState::MostPlayers>;

		struct FGroup
		{
			FColourSet Own{};
			/** Nothing for guests. */
			const FHeroLook* Hero = nullptr;
			std::array<bool, FPlayState::MostPlayers> Members{};
			FPlayColours Dry;
			FPlayColours Wet;
		};

		void Add(const FLevel& Level, const FColourSet& Own, const FHeroLook* Hero, std::size_t Player);
		/** What a group looks like dry and wet, in a level that has these colours. */
		static FColourSet ShownDry(const FGroup& Group, const FColourSet& Level);
		static FColourSet ShownWet(const FGroup& Group, const FColourSet& Level);
		std::vector<FGroup> Groups;
		FSets GuestSets{};
		FSets HeroSets{};
		/** The level's own colour for each of a guest's shades: they have eight in a row from light to dark. */
		std::array<uint8, 16> OwnShades{};
	};
}
