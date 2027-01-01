#include "Editor/SecondThings.h"

#include "Jazz2/Formats/LevelFile.h"
#include "Jazz2/Play/StepContext.h"
#include "Jazz2/Play/Things.h"

#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <format>

namespace Carrotus::Editor
{
	namespace
	{
		constexpr int32 KindCount = 256;
		constexpr int32 BitsOfWord = 32;
		/** The place of Jazz2::EventWord::Illuminated. */
		constexpr int32 LitShift = 10;

		std::string_view Trimmed(std::string_view Text)
		{
			constexpr std::string_view Blanks = " \t\r\n";
			const std::size_t First = Text.find_first_not_of(Blanks);
			return First == std::string_view::npos ? std::string_view() : Text.substr(First, Text.find_last_not_of(Blanks) - First + 1);
		}

		/** The part of a text up to a sign, which is taken off it. */
		std::string_view TakePart(std::string_view& Text, char Sign)
		{
			const std::size_t End = Text.find(Sign);
			const std::string_view Part = Text.substr(0, End);
			Text.remove_prefix(End == std::string_view::npos ? Text.size() : End + 1);
			return Trimmed(Part);
		}

		std::optional<int32> NumberIn(std::string_view Text)
		{
			int32 Number = 0;
			const auto [End, Error] = std::from_chars(Text.data(), Text.data() + Text.size(), Number);
			return Error == std::errc() && End == Text.data() + Text.size() ? std::optional(Number) : std::nullopt;
		}

		EThingGroup GroupOf(std::string_view Name)
		{
			struct FGroup
			{
				std::string_view Name;
				EThingGroup Group;
			};
			constexpr std::array Groups{FGroup{"Enemy", EThingGroup::Enemies}, FGroup{"Boss", EThingGroup::Enemies}, FGroup{"Goodies", EThingGroup::Goodies},
				FGroup{"Gem", EThingGroup::Goodies}, FGroup{"Food", EThingGroup::Goodies}, FGroup{"Ammo", EThingGroup::Weapons}, FGroup{"PowerUp", EThingGroup::Weapons},
				FGroup{"Shield", EThingGroup::Weapons}, FGroup{"Area", EThingGroup::Signs}, FGroup{"SignPost", EThingGroup::Signs}, FGroup{"StartPos", EThingGroup::Signs},
				FGroup{"Modifier", EThingGroup::Zones}, FGroup{"Trigger", EThingGroup::Zones}, FGroup{"Light", EThingGroup::Zones}, FGroup{"Sound", EThingGroup::Zones},
				FGroup{"Scenery", EThingGroup::Scenery}};
			const auto Found = std::ranges::find(Groups, Name, &FGroup::Name);
			return Found != Groups.end() ? Found->Group : EThingGroup::Objects;
		}

		/** A bridge without a width, a tube without a speed: so that nobody has to find out what a thing lacks, these start with something. */
		uint32 UsualOf(uint32 Number)
		{
			namespace Thing = Jazz2::Thing;
			namespace Event = Jazz2::Event;
			constexpr uint32 Breeze = 8;
			constexpr uint32 IntoTube = 10;
			constexpr uint32 RedGems = 3;
			constexpr uint32 Swarm = 5;
			constexpr uint32 SecondsOfFlight = 5;
			constexpr uint32 FourTilesTaut = 4 | 15 << 7;
			constexpr uint32 SlowOnFiveLinks = 3 << 2 | 5 << 8;
			const uint32 Said = [Number]() -> uint32
			{
				switch (Number)
				{
				case Event::WindLeft:
				case Event::WindRight:
					return Breeze;
				case Event::Tube:
					return IntoTube;
				case Thing::GemBarrel:
					return RedGems;
				case Thing::Bees:
				case Thing::BeeBoy:
					return Swarm;
				case Thing::Copter:
					return SecondsOfFlight;
				case Thing::Bridge:
					return FourTilesTaut;
				case Thing::FruitPlatform:
				case Thing::BollyPlatform:
				case Thing::GrassPlatform:
				case Thing::PinkPlatform:
				case Thing::SonicPlatform:
				case Thing::SpikePlatform:
				case Thing::SpikeBall:
				case Thing::SpikeBall3D:
					return SlowOnFiveLinks;
				default:
					return 0;
				}
			}();
			return Said << Jazz2::EventWord::ParameterShift;
		}

		void AddCommonNumbers(FThingKind& Thing)
		{
			Thing.Numbers.push_back({std::string(CommonNumbers[0]), Jazz2::EventWord::DifficultyShift, 2, false, {"Always", "On Easy", "On Hard", "Together"}});
			Thing.Numbers.push_back({std::string(CommonNumbers[1]), LitShift, 1, false, {"No", "Yes"}});
		}

		/** `17=Area End Of Level |+|Area |End |Area |Secret:1` */
		std::optional<FThingKind> ReadThing(std::string_view Line)
		{
			const std::optional<int32> Number = NumberIn(TakePart(Line, '='));
			if (!Number || *Number <= 0 || *Number >= KindCount)
			{
				return std::nullopt;
			}
			FThingKind Thing;
			Thing.Number = static_cast<uint32>(*Number);
			Thing.Name = TakePart(Line, '|');
			TakePart(Line, '|');
			Thing.Group = GroupOf(TakePart(Line, '|'));
			for (std::string& Word : Thing.Label)
			{
				Word = TakePart(Line, '|');
			}
			AddCommonNumbers(Thing);
			int32 Shift = Jazz2::EventWord::ParameterShift;
			while (!Line.empty())
			{
				std::string_view Said = TakePart(Line, '|');
				const std::string_view Name = TakePart(Said, ':');
				const int32 Bits = NumberIn(Said).value_or(0);
				const int32 Wide = std::abs(Bits);
				if (Wide == 0 || Shift + Wide > BitsOfWord)
				{
					break;
				}
				// Some of the room is left empty.
				if (Name != "Empty")
				{
					FThingNumber& Added = Thing.Numbers.emplace_back(FThingNumber{std::string(Name), Shift, Wide, Bits < 0, {}});
					if (Wide == 1)
					{
						Added.Meanings = {"No", "Yes"};
						Added.bSigned = false;
					}
				}
				Shift += Wide;
			}
			return Thing;
		}
	}

	std::vector<FThingKind> ReadThingList(std::string_view List)
	{
		constexpr std::string_view Heading = "[Events]";
		constexpr std::string_view NoThing = "EMPTY";
		std::vector<FThingKind> Things;
		bool bIsInside = false;
		while (!List.empty())
		{
			const std::string_view Line = TakePart(List, '\n');
			if (Line.starts_with('['))
			{
				bIsInside = Line == Heading;
				continue;
			}
			std::optional<FThingKind> Thing = bIsInside ? ReadThing(Line) : std::nullopt;
			if (Thing && Thing->Name != NoThing && std::ranges::find(Things, Thing->Number, &FThingKind::Number) == Things.end())
			{
				Things.push_back(std::move(*Thing));
			}
		}
		if (Things.empty())
		{
			for (int32 Number = 1; Number < KindCount; ++Number)
			{
				FThingKind& Thing = Things.emplace_back();
				Thing.Number = static_cast<uint32>(Number);
				Thing.Name = std::format("Thing {}", Number);
				Thing.Label = {"Thing", std::to_string(Number)};
				AddCommonNumbers(Thing);
			}
		}
		std::ranges::for_each(Things, [](FThingKind& Thing) { Thing.Usual = UsualOf(Thing.Number); });
		std::ranges::stable_sort(Things, {}, &FThingKind::Group);
		return Things;
	}
}
