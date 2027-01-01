#include "Guests/Planets.h"

#include "Foundation/Inflate.h"
#include "Jazz1/Menus/FlyingStars.h"
#include "PlanetArt.h"

#include <algorithm>
#include <array>

namespace Carrotus
{
	namespace
	{
		using Guests::FPlanetArt;

		/** The worlds that the first game has too, by what the names of their tilesets begin with. */
		struct FSharedWorld
		{
			std::string_view Tileset;
			int32 World;
			bool bInHolidayHare = false;
		};
		constexpr std::array<FSharedWorld, 18> SharedWorlds{{
			{"diam", 0},
			{"tube", 1},
			{"medivo", 2},
			{"jungle", 11},
			{"xmas", 50},
			{"j1day", 50},
			{"j1evening", 50},
			{"j1night", 50},
			{"j1marbler", 12},
			{"j1exoticu", 30},
			{"j1industrial", 31},
			{"j1muckamo", 32},
			{"j1rainforest", 33},
			{"j1stonar", 34},
			{"j1decksta", 35},
			{"j1candy", 50, true},
			{"qobcandi", 50, true},
			{"j1blocks", 51, true},
		}};

		struct FOwnWorld
		{
			std::string_view Tileset;
			const FPlanetArt& Art;
		};
		const std::array<FOwnWorld, 14> OwnWorlds{{
			{"beach", Guests::BeachoniusPlanet},
			{"carrot", Guests::CarrotusPlanet},
			{"castle", Guests::CastellusPlanet},
			{"colon", Guests::ColoniusPlanet},
			{"damn", Guests::DamnatiusPlanet},
			{"easter", Guests::EasterionPlanet},
			{"j2lc_easter", Guests::EasterionPlanet},
			{"j2lc_snoweaster", Guests::EasterionPlanet},
			{"haunted", Guests::SpookulusPlanet},
			{"newhaunt", Guests::SpookulusPlanet},
			{"inferno", Guests::InfernicusPlanet},
			{"labrat", Guests::LabrattusPlanet},
			{"psych", Guests::GroovionPlanet},
			{"town", Guests::SuburbiusPlanet},
		}};

		/** What the letters and the stars are drawn with: greys again and again, and the stars' own. */
		void AddSky(FColourSet& Colours)
		{
			constexpr int32 Brightest = 63;
			constexpr std::size_t FirstGrey = 0x80;
			constexpr std::size_t Greys = 16;
			for (std::size_t Number = FirstGrey; Number < Jazz1::FirstStarColour; ++Number)
			{
				Colours[Number].fill(static_cast<uint8>(Number % Greys * Brightest / (Greys - 1)));
			}
			Jazz1::AddStarColours(Colours);
		}

		Jazz1::FPlanet PlanetOf(const FPlanetArt& Art)
		{
			Jazz1::FPlanet Planet;
			Planet.Name = Art.Name;
			for (std::size_t Number = 0; Number < Art.Colours.size() / 3; ++Number)
			{
				std::ranges::copy(Art.Colours.subspan(Number * 3, 3), Planet.Colours[Number].begin());
			}
			AddSky(Planet.Colours);
			constexpr std::size_t PixelCount = std::size_t{Jazz1::FPlanet::Width} * Jazz1::FPlanet::Height;
			TResult<std::vector<uint8>> Pixels = Inflate(Art.Pixels, PixelCount);
			Planet.Pixels = Pixels ? std::move(Pixels.Value()) : std::vector<uint8>(PixelCount);
			return Planet;
		}

		constexpr int32 ToSmall = 'a' - 'A';

		template <typename TWorlds>
		auto FindWorld(const TWorlds& Worlds, std::string_view Name)
		{
			return std::ranges::find_if(Worlds, [Name](const auto& Each) { return Name.starts_with(Each.Tileset); });
		}

		std::string Changed(std::string_view Text, char From, char To, int32 By)
		{
			std::string Out(Text);
			std::ranges::transform(Out, Out.begin(), [=](char Letter) { return Letter >= From && Letter <= To ? static_cast<char>(Letter + By) : Letter; });
			return Out;
		}
	}

	std::string WorldOfTileset(std::string_view Tileset)
	{
		std::string Name = Changed(Tileset, 'A', 'Z', ToSmall);
		if (const auto Shared = FindWorld(SharedWorlds, Name); Shared != SharedWorlds.end())
		{
			return std::to_string(Shared->World) + (Shared->bInHolidayHare ? "h" : "");
		}
		const auto Own = FindWorld(OwnWorlds, Name);
		return Own != OwnWorlds.end() ? std::string(Own->Art.Name) : Name;
	}

	std::optional<Jazz1::FPlanet> FPlanets::OfFirstGame(std::string_view Tileset) const
	{
		const auto Shared = FindWorld(SharedWorlds, Tileset);
		const FGameFolder* const Folder = Shared == SharedWorlds.end() ? nullptr : !Shared->bInHolidayHare ? &FirstGame : HolidayHare ? &*HolidayHare : nullptr;
		return Folder != nullptr ? Jazz1::LoadPlanet(*Folder, Shared->World) : std::nullopt;
	}

	FWorldAfar FPlanets::Find(std::string_view Tileset, std::string_view LevelName) const
	{
		std::string Name = Changed(Tileset, 'A', 'Z', ToSmall);
		if (std::optional<Jazz1::FPlanet> Shared = OfFirstGame(Name))
		{
			return {Shared->Name, std::move(*Shared)};
		}
		if (const auto Own = FindWorld(OwnWorlds, Name); Own != OwnWorlds.end())
		{
			return {std::string(Own->Art.Name), PlanetOf(Own->Art)};
		}
		FWorldAfar World{std::move(Name), PlanetOf(Guests::UnknownPlanet)};
		World.Planet.Name = Changed(LevelName, 'a', 'z', -ToSmall);
		return World;
	}
}
