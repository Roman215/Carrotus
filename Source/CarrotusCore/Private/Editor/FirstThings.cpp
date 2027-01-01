#include "Editor/FirstThings.h"

#include "Jazz1/Picture/Passages.h"
#include "Jazz1/Play/Objects.h"

#include <algorithm>
#include <format>

namespace Carrotus::Editor
{
	namespace
	{
		using Jazz1::FEvent;
		namespace Kind = Jazz1::ObjectKind;
		namespace Behaviour = Jazz1::ObjectBehaviour;

		struct FNamed
		{
			uint8 Number;
			EThingGroup Group;
			std::string_view Name;
			std::string_view First;
			std::string_view Second;
		};

		/** Events that no level's table speaks of: they mean something for the block they stand on. */
		constexpr std::array OfBlocks{
			FNamed{Jazz1::InWallEvent, EThingGroup::Zones, "Jump-Through Floor", "Jump", "Thru"},
			FNamed{Jazz1::FrontEvent::Flickering, EThingGroup::Zones, "In Front, Flickering", "Flick", "Front"},
			FNamed{Jazz1::FrontEvent::Whole, EThingGroup::Zones, "In Front, All of It", "All in", "Front"},
			FNamed{Jazz1::FrontEvent::WithSky, EThingGroup::Zones, "In Front", "In", "Front"},
			FNamed{Jazz1::SpikesEvent, EThingGroup::Zones, "Spikes", "Hurts", ""},
		};

		constexpr std::array OfBehaviours{
			FNamed{Behaviour::BreakingBlock, EThingGroup::Objects, "Breaking Block", "Break", "Block"},
			FNamed{Behaviour::Bridge, EThingGroup::Objects, "Bridge", "Bridge", ""},
			FNamed{Behaviour::TubeBehind, EThingGroup::Zones, "Tube, Behind", "Tube", "Behind"},
			FNamed{Behaviour::TubeInFront, EThingGroup::Zones, "Tube, in Front", "Tube", "Front"},
			FNamed{Behaviour::Rains, EThingGroup::Scenery, "Rain", "Rain", ""},
			FNamed{Behaviour::Storms, EThingGroup::Scenery, "Storm", "Storm", ""},
			FNamed{Behaviour::Shades, EThingGroup::Scenery, "Shade", "Shade", ""},
			FNamed{Behaviour::Mirror, EThingGroup::Scenery, "Mirror", "Mirror", ""},
			FNamed{Behaviour::OtherMirror, EThingGroup::Scenery, "Mirror", "Mirror", ""},
			FNamed{Behaviour::Glass, EThingGroup::Scenery, "Glass", "Glass", ""},
			FNamed{Behaviour::Scenery, EThingGroup::Scenery, "Scenery", "Scene", "ry"},
			FNamed{Behaviour::Sinks, EThingGroup::Objects, "Sinking Block", "Sinks", ""},
		};

		constexpr std::array OfKinds{
			FNamed{Kind::Enemy, EThingGroup::Enemies, "Enemy", "Enemy", ""},
			FNamed{Kind::Invulnerability, EThingGroup::Goodies, "Invincibility", "Safe", ""},
			FNamed{Kind::SmallHealth, EThingGroup::Goodies, "Carrot", "Carrot", ""},
			FNamed{Kind::FullHealth, EThingGroup::Goodies, "Full Health", "Full", "Health"},
			FNamed{Kind::Life, EThingGroup::Goodies, "Extra Life", "Extra", "Life"},
			FNamed{Kind::HighJump, EThingGroup::Goodies, "High Jump", "High", "Jump"},
			FNamed{Kind::Platform, EThingGroup::Objects, "Platform", "Plat", "form"},
			FNamed{Kind::Hidden, EThingGroup::Scenery, "Hidden", "Hidden", ""},
			FNamed{Kind::Boss, EThingGroup::Enemies, "Boss", "Boss", ""},
			FNamed{Kind::Time, EThingGroup::Goodies, "Extra Time", "Extra", "Time"},
			FNamed{Kind::Checkpoint, EThingGroup::Signs, "Checkpoint Sign", "Check", "Point"},
			FNamed{Kind::Item, EThingGroup::Goodies, "Item", "Item", ""},
			FNamed{Kind::RapidFire, EThingGroup::Weapons, "Rapid Fire", "Rapid", "Fire"},
			FNamed{Kind::Warp, EThingGroup::Signs, "Warp", "Warp", ""},
			FNamed{Kind::ManyCharges, EThingGroup::Weapons, "TNT, Ten", "TNT", "+10"},
			FNamed{Kind::FirstWeapon, EThingGroup::Weapons, "Toaster", "Toast", "+15"},
			FNamed{Kind::FirstWeapon + 1, EThingGroup::Weapons, "RF-Missile", "RF", "+15"},
			FNamed{Kind::FirstWeapon + 2, EThingGroup::Weapons, "Launcher", "Launch", "+15"},
			FNamed{Kind::FirstAmmo, EThingGroup::Weapons, "Toaster Ammo", "Toast", "+2"},
			FNamed{Kind::FirstAmmo + 1, EThingGroup::Weapons, "RF-Missile Ammo", "RF", "+2"},
			FNamed{Kind::FirstAmmo + 2, EThingGroup::Weapons, "Launcher Ammo", "Launch", "+2"},
			FNamed{Kind::Charge, EThingGroup::Weapons, "TNT", "TNT", "+1"},
			FNamed{Kind::FirstGuise, EThingGroup::Objects, "Back on Foot", "On", "Foot"},
			FNamed{Kind::FirstGuise + 1, EThingGroup::Objects, "Flying Shape", "Shape", "Fly"},
			FNamed{Kind::FirstGuise + 2, EThingGroup::Objects, "Third Shape", "Shape", "3"},
			FNamed{Kind::LastGuise, EThingGroup::Objects, "Fourth Shape", "Shape", "4"},
			FNamed{Kind::FastFeet, EThingGroup::Goodies, "Fast Feet", "Fast", "Feet"},
			FNamed{Kind::EndSign, EThingGroup::Signs, "End Sign", "End", "Sign"},
			FNamed{Kind::Belt, EThingGroup::Zones, "Belt", "Belt", ""},
			FNamed{Kind::Spring, EThingGroup::Objects, "Spring", "Spring", ""},
			FNamed{Kind::Blast, EThingGroup::Weapons, "Blast", "Blast", ""},
			FNamed{Kind::WaterLevel, EThingGroup::Zones, "Water Level", "Water", "Level"},
			FNamed{Kind::Fan, EThingGroup::Zones, "Fan", "Fan", ""},
			FNamed{Kind::SmallShield, EThingGroup::Weapons, "Shield, One Hit", "Shield", "1"},
			FNamed{Kind::Bird, EThingGroup::Goodies, "Bird Cage", "Bird", "Cage"},
			FNamed{Kind::Board, EThingGroup::Objects, "Airboard", "Air", "Board"},
			FNamed{Kind::FullShield, EThingGroup::Weapons, "Shield, Four Hits", "Shield", "4"},
			FNamed{Kind::BonusStage, EThingGroup::Signs, "Bonus Stage", "Bonus", "Stage"},
			FNamed{Kind::LoseBoard, EThingGroup::Zones, "No More Airboard", "Lose", "Board"},
			FNamed{Kind::FourthWeapon, EThingGroup::Weapons, "Fourth Weapon", "Gun 4", "+15"},
			FNamed{Kind::FourthAmmo, EThingGroup::Weapons, "Fourth Weapon Ammo", "Gun 4", "+2"},
			FNamed{Kind::Exit, EThingGroup::Signs, "Secret Level Sign", "Secret", "Level"},
			FNamed{Kind::QuietSpring, EThingGroup::Objects, "Quiet Spring", "Quiet", "Spring"},
		};

		FThingKind Made(const FNamed& Named, std::size_t Number)
		{
			FThingKind Thing;
			Thing.Number = static_cast<uint32>(Number);
			Thing.Name = Named.Name;
			Thing.Group = Named.Group;
			Thing.Label = {std::string(Named.First), std::string(Named.Second)};
			return Thing;
		}

		/** The level's own word for when something is there. */
		std::string NoteOf(uint8 Difficulty)
		{
			switch (Difficulty)
			{
			case 0:
			case 1:
				return {};
			case 2:
				return "From Medium on";
			case 3:
				return "On Easy only";
			case 4:
				return "On Medium only";
			case 5:
				return "On Easy and Medium";
			default:
				return "Never there";
			}
		}
	}

	std::vector<FThingKind> NameThings(const Jazz1::FLevel& Level)
	{
		std::vector<FThingKind> Things;
		for (std::size_t Number = 1; Number < Level.Events.size() - 1; ++Number)
		{
			if (const auto Block = std::ranges::find(OfBlocks, Number, &FNamed::Number); Block != OfBlocks.end())
			{
				Things.push_back(Made(*Block, Number));
				continue;
			}
			const FEvent& Event = Level.Events[Number];
			const bool bIsNone = Event.Kind == Kind::Enemy && Event.Behaviour == 0 && Event.AnimationLeft == 0 && Event.AnimationRight == 0;
			const auto ByBehaviour = std::ranges::find(OfBehaviours, Event.Behaviour, &FNamed::Number);
			const auto ByKind = std::ranges::find(OfKinds, Event.Kind, &FNamed::Number);
			if (bIsNone || (ByBehaviour == OfBehaviours.end() && ByKind == OfKinds.end()))
			{
				continue;
			}
			// What things do comes first only where it is all there is to them.
			const bool bActs = ByBehaviour != OfBehaviours.end() && (ByKind == OfKinds.end() || Event.Kind == Kind::Enemy || Event.Kind == Kind::Hidden);
			FThingKind& Thing = Things.emplace_back(Made(bActs ? *ByBehaviour : *ByKind, Number));
			Thing.Note = NoteOf(Event.Difficulty);
		}
		std::ranges::stable_sort(Things, {}, &FThingKind::Group);
		return Things;
	}
}
