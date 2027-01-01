#include "Jazz2/Picture/PictureColours.h"

#include "Guests/FirstThings.h"
#include "Jazz2/Mods/Look.h"
#include "Jazz2/Play/PlayerState.h"
#include "Presentation/FrameView.h"

#include <algorithm>
#include <array>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 Brightest = 255;
		constexpr uint8 White = 0x0f;

		/** The colours of a player that can be others. */
		constexpr std::size_t FirstPlayerColour = 0x10;
		constexpr std::size_t PlayerRanges = 4;
		constexpr std::size_t PlayerShades = 8;

		/** The number a shade of 16 of a player's colours has in the menus, where the ranges lie elsewhere and three are not as long. */
		uint8 MenuNumberOf(int32 Kind, int32 Shade)
		{
			enum EKind : int32
			{
				Dark = 4,
				Greys = 5,
				Bright = 7,
			};
			constexpr std::array<uint8, 9> FirstNumbers{0x10, 0x40, 0x30, 0x50, 0x40, 0x0f, 0x80, 0xf0, 0x70};
			constexpr int32 Slow = 8;
			const int32 First = FirstNumbers[static_cast<std::size_t>(std::clamp(Kind, 0, static_cast<int32>(FirstNumbers.size()) - 1))];
			switch (Kind)
			{
			case Dark:
				return static_cast<uint8>(First + (Shade < Slow ? Shade / 2 : Slow / 2 + (Shade - Slow) * 3 / 2));
			case Greys:
				return static_cast<uint8>(First - Shade * 6 / 16);
			case Bright:
				return static_cast<uint8>(First + Shade * 6 / 16);
			default:
				return static_cast<uint8>(First + Shade);
			}
		}

		uint8 Clamped(int32 Part)
		{
			return static_cast<uint8>(std::clamp(Part, 0, Brightest));
		}

		FColour IceOf(int32 Bright)
		{
			return {Clamped(Bright / 2), Clamped(0x20 + 2 * Bright), Clamped(0x20 + Bright * Bright)};
		}

		/** Runs of 32 shades from each of the gem's colours to the next, at three quarters of their light. */
		FColourSet MakeGem(const FColourSet& Level, const FGemColours& Gem)
		{
			constexpr int32 FirstNumber = 0x80;
			constexpr int32 Shades = 32;
			FColourSet Made{};
			for (std::size_t Run = 0; Run + 1 < Gem.size(); ++Run)
			{
				const FColour& From = Level[Gem[Run]];
				const FColour& To = Level[Gem[Run + 1]];
				for (int32 Shade = 0; Shade < Shades; ++Shade)
				{
					FColour& Colour = Made[static_cast<std::size_t>(FirstNumber + static_cast<int32>(Run) * Shades + Shade)];
					for (std::size_t Part = 0; Part < Colour.size(); ++Part)
					{
						Colour[Part] = static_cast<uint8>((From[Part] * 0xc0 + (To[Part] - From[Part]) * 6 * Shade) >> 8);
					}
				}
			}
			return Made;
		}
	}

	namespace
	{
		/** Two runs that fall faster and faster; what they fall to and from is 256 times a colour. */
		FColourSet MakeGlint()
		{
			FColourSet Made{};
			int32 Green = 0xb400;
			int32 Blue = 0x12c00;
			for (int32 Place = 0; Place < FFrameWater::GlintCount; ++Place)
			{
				Green = std::max(Green - 0x80 - Place * 0x60, 0x3bc4);
				Blue = std::clamp(Blue - 0x2a - Place * 0x40, 0x7788, 0xfe01);
				Made[static_cast<std::size_t>(Place)] = {static_cast<uint8>(Green >> 9), static_cast<uint8>(Green >> 8), static_cast<uint8>(Blue >> 8)};
			}
			return Made;
		}
	}

	namespace
	{
		FColour Halfway(const FColour& One, const FColour& Other)
		{
			return {static_cast<uint8>((One[0] + Other[0]) / 2), static_cast<uint8>((One[1] + Other[1]) / 2), static_cast<uint8>((One[2] + Other[2]) / 2)};
		}
	}

	/** What he wears of a player's choice is as much of him as it is of the other Jazz. */
	FColourSet DressedFirstJazz(const FColourSet& Level, const FFirstJazz& Jazz, uint32 Worn, bool bInMenus)
	{
		struct FPart
		{
			std::size_t First;
			int32 Shades;
		};
		/** Fur, headband, weapon and what is yellow on it. */
		constexpr std::array<FPart, PlayerRanges> Parts{{{0x30, 16}, {0x20, 16}, {0x17, 8}, {0x58, 8}}};
		constexpr uint32 Usual = 0x28201810;
		constexpr int32 AllShades = 16;
		FColourSet Made = Level;
		std::ranges::copy(Jazz.Colours, Made.begin() + FFirstJazz::FirstColour);
		for (std::size_t Range = 0; Worn != 0 && Range < Parts.size(); ++Range)
		{
			const auto First = static_cast<uint8>(Worn >> Range * 8);
			if (First == static_cast<uint8>(Usual >> Range * 8))
			{
				continue;
			}
			for (int32 Number = 0; Number < Parts[Range].Shades; ++Number)
			{
				const int32 Shade = Number * AllShades / Parts[Range].Shades;
				const auto InLevel = [&](int32 Place) { return Level[static_cast<uint8>(First + std::min(Place, static_cast<int32>(PlayerShades) - 1))]; };
				Made[FFirstJazz::FirstColour + Parts[Range].First + static_cast<std::size_t>(Number)] =
					bInMenus ? Level[MenuNumberOf(PlayerColourKind(Worn, static_cast<int32>(Range)), Shade)] : Halfway(InLevel(Shade / 2), InLevel((Shade + 1) / 2));
			}
		}
		return Made;
	}

	namespace
	{
		FColourSet DressInMenus(const FColourSet& Menus, uint32 Worn)
		{
			constexpr std::array<std::size_t, PlayerRanges> FirstNumbers{0x10, 0x40, 0x30, 0x50};
			constexpr int32 Shades = 16;
			FColourSet Set = Menus;
			for (std::size_t Range = 0; Range < PlayerRanges; ++Range)
			{
				const int32 Kind = PlayerColourKind(Worn, static_cast<int32>(Range));
				for (int32 Shade = 0; Shade < Shades; ++Shade)
				{
					Set[FirstNumbers[Range] + static_cast<std::size_t>(Shade)] = Menus[MenuNumberOf(Kind, Shade)];
				}
			}
			return Set;
		}
	}

	FColourSet Dressed(const FColourSet& Level, uint32 Worn)
	{
		FColourSet Set = Level;
		for (std::size_t Place = 0; Place < PlayerRanges * PlayerShades; ++Place)
		{
			const auto First = static_cast<uint8>(Worn >> Place / PlayerShades * 8);
			Set[FirstPlayerColour + Place] = Level[static_cast<uint8>(First + Place % PlayerShades)];
		}
		return Set;
	}

	int32 PlayerColourKind(uint32 OwnColours, int32 Range)
	{
		constexpr int32 FirstKind = 2;
		constexpr int32 Unused = 5;
		const int32 Kind = static_cast<int32>(OwnColours >> Range * 8 >> 3 & 0x1f) - FirstKind;
		return Kind < Unused ? Kind : Kind - 1;
	}

	int32 Brightness(const FColour& Colour)
	{
		return (Colour[0] * 0x4c87 + Colour[1] * 0x962e + Colour[2] * 0x1d4b) >> 16;
	}

	FColourSet InIce(const FColourSet& Colours)
	{
		FColourSet Set;
		std::ranges::transform(Colours, Set.begin(), [](const FColour& Colour) { return IceOf(Brightness(Colour)); });
		return Set;
	}

	FPictureColours::FPictureColours(const FColourSet& InLevel, std::span<const FGemColours> InGems, std::shared_ptr<const FFirstJazz> InFirstJazz, std::vector<std::shared_ptr<const FLook>> InLooks,
		std::shared_ptr<const Guests::FFirstThings> InThings)
		: Level(InLevel)
		, Gems(InGems)
		, FirstJazz(std::move(InFirstJazz))
		, Looks(std::move(InLooks))
		, Things(std::move(InThings))
	{
		Find(EColours::Level);
	}

	uint8 FPictureColours::Find(EColours Kind, int32 Which, int32 Look)
	{
		const FMade Wanted{Kind, Which, Look};
		const auto Found = std::ranges::find(Made, Wanted);
		const auto Number = static_cast<uint8>(Found - Made.begin());
		if (Found == Made.end())
		{
			Made.push_back(Wanted);
			Sets.push_back(Make(Wanted));
		}
		return Number;
	}

	uint8 FPictureColours::FindOther(const FColourSet& Colours)
	{
		int32 Others = 0;
		for (std::size_t Number = 0; Number < Made.size(); ++Number)
		{
			if (Made[Number].Kind == EColours::OtherGame)
			{
				if (Sets[Number] == Colours)
				{
					return static_cast<uint8>(Number);
				}
				++Others;
			}
		}
		Made.push_back({EColours::OtherGame, Others, 0});
		Sets.push_back(Colours);
		return static_cast<uint8>(Made.size() - 1);
	}

	void FPictureColours::ForgetOthers()
	{
		std::size_t Kept = 0;
		for (std::size_t Number = 0; Number < Made.size(); ++Number)
		{
			if (Made[Number].Kind != EColours::OtherGame)
			{
				Made[Kept] = Made[Number];
				Sets[Kept++] = Sets[Number];
			}
		}
		Made.resize(Kept);
		Sets.resize(Kept);
	}

	uint8 FPictureColours::FindPlayer(const FAnimationBank& Bank, int32 Frame, uint32 OwnColours)
	{
		if (const int32 Look = Bank.LookOf(Frame); Look != 0)
		{
			return Find(EColours::Look, static_cast<int32>(OwnColours), Look);
		}
		if (Bank.IsOf(Frame, Character::FirstJazz))
		{
			return Find(EColours::FirstJazz, static_cast<int32>(OwnColours));
		}
		if (constexpr int32 Lent = Guests::FFirstThings::SetNumber; Bank.IsOf(Frame, Lent))
		{
			return Find(EColours::FirstThings, Things->ColoursOf[static_cast<std::size_t>(Frame - Bank.Animation(Bank.First(Lent)).FirstFrame)]);
		}
		return OwnColours != 0 ? Find(EColours::Player, static_cast<int32>(OwnColours)) : Find(EColours::Level);
	}

	FColourSet FPictureColours::Make(const FMade& What) const
	{
		FColourSet Set = Level;
		const auto Each = [&Set](auto&& Change)
		{
			for (std::size_t Number = 0; Number < Set.size(); ++Number)
			{
				Set[Number] = Change(Number);
			}
		};
		const auto Mixed = [](const FColour& Colour, auto&& Mix) { return FColour{Mix(Colour[0]), Mix(Colour[1]), Mix(Colour[2])}; };
		switch (What.Kind)
		{
		case EColours::Level:
		// Found with what they are.
		case EColours::OtherGame:
			break;
		case EColours::Flash:
			Each([&](std::size_t Number) { return FColour{Clamped((Level[Number][0] + Level[White][0]) / 2), Clamped((Level[Number][1] + Level[White][1]) / 2), Clamped((Level[Number][2] + Level[White][2]) / 2)}; });
			break;
		case EColours::Ice:
			Each([&](std::size_t Number) { return IceOf(static_cast<int32>(Number)); });
			break;
		case EColours::IceByColour:
			Set = InIce(Level);
			break;
		case EColours::Gem:
			Set = MakeGem(Level, Gems[static_cast<std::size_t>(What.Which) % Gems.size()]);
			break;
		case EColours::Further:
			Each([&](std::size_t Number) { return Level[(Number + static_cast<std::size_t>(What.Which)) % Level.size()]; });
			break;
		case EColours::Lit:
			Each([&](std::size_t Number) { return Mixed(Level[Number], [&](int32 Part) { return Clamped(Part * What.Which / 32); }); });
			break;
		case EColours::Grey:
			Each([](std::size_t Number) { return FColour{static_cast<uint8>(Number), static_cast<uint8>(Number), static_cast<uint8>(Number)}; });
			break;
		case EColours::Part:
			Each([&](std::size_t Number) { FColour Colour{}; Colour[static_cast<std::size_t>(What.Which)] = static_cast<uint8>(Number); return Colour; });
			break;
		case EColours::Glint:
			Set = MakeGlint();
			break;
		case EColours::Shine:
			Each([&](std::size_t Number) { return FColour{Clamped(static_cast<int32>(Number) * 2 * 255 / 31), Clamped(static_cast<int32>(Number) * 2 * 255 / 63), Clamped(static_cast<int32>(Number) * 3 * 255 / 31)}; });
			break;
		case EColours::Pane:
			Each([](std::size_t Number) { return FColour{Clamped(static_cast<int32>(Number) * 255 / 31), Clamped(static_cast<int32>(Number) * 255 / 63), Clamped(static_cast<int32>(Number) * 255 / 31)}; });
			break;
		case EColours::Smoke:
			Each([&](std::size_t Number)
			{
				constexpr std::size_t DarkGrey = 0x2e;
				FColour Colour = Level[Number];
				for (std::size_t Part = 0; Part < Colour.size(); ++Part)
				{
					Colour[Part] = static_cast<uint8>((2 * Colour[Part] + Level[DarkGrey][Part]) / 3);
				}
				return Colour;
			});
			break;
		case EColours::FirstJazz:
		case EColours::FirstJazzInMenus:
			Set = DressedFirstJazz(Level, *FirstJazz, static_cast<uint32>(What.Which), What.Kind == EColours::FirstJazzInMenus);
			break;
		case EColours::FirstJazzPortrait:
			Each([&](std::size_t Number) { return Mixed(FirstJazz->PortraitColours[Number], [&](int32 Part) { return Clamped(Part * What.Which / 32); }); });
			break;
		case EColours::FirstThings:
			Set = Things->Colours[static_cast<std::size_t>(What.Which)];
			break;
		case EColours::Fire:
			// Where no light runs through it, it is just to be seen.
			Set[0] = {8, 4, 0};
			break;
		case EColours::Player:
			Set = Dressed(Level, static_cast<uint32>(What.Which));
			break;
		case EColours::PlayerInMenus:
			Set = DressInMenus(Level, static_cast<uint32>(What.Which));
			break;
		case EColours::Look:
		{
			const FLook& Look = *Looks[static_cast<std::size_t>(What.Look) - 1];
			const auto Worn = static_cast<uint32>(What.Which);
			Set = Look.Colours.In(Look.FirstJazz != nullptr ? DressedFirstJazz(Level, *Look.FirstJazz, Worn, false) : Worn != 0 ? Dressed(Level, Worn) : Level);
			break;
		}
		}
		return Set;
	}
}
