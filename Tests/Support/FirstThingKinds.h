#pragma once

#include "Support/FirstThingsVisit.h"

#define CARROTUS_REQUIRE_BOTH_GAMES() \
	CARROTUS_REQUIRE_EDITION(Second, EEdition::Jazz2); \
	CARROTUS_REQUIRE_EDITION(First, EEdition::Jazz1); \
	const FJazz2Game Game = OpenJazz2(EEdition::Jazz2)

/** What the tests of the first game's things in the second's levels call them. */
namespace Carrotus::Tests::Lent
{
	/** A few steps away from where they begin. */
	inline constexpr int32 Near = FHostLevel::Column + 5;
	inline constexpr Jazz2::FPlayerInput Right{.X = 1};

	/** As the first game numbers them. */
	namespace Kind
	{
		inline constexpr uint8 Enemy = 0;
		inline constexpr uint8 Safety = 1;
		inline constexpr uint8 Health = 2;
		inline constexpr uint8 FullHealth = 3;
		inline constexpr uint8 Life = 4;
		inline constexpr uint8 HighJump = 5;
		inline constexpr uint8 Platform = 6;
		inline constexpr uint8 Checkpoint = 0x0a;
		inline constexpr uint8 Item = 0x0b;
		inline constexpr uint8 RapidFire = 0x0c;
		inline constexpr uint8 BouncerCrate = 0x0f;
		inline constexpr uint8 FirstAmmo = 0x12;
		inline constexpr uint8 FastFeet = 0x1a;
		inline constexpr uint8 EndSign = 0x1b;
		inline constexpr uint8 Belt = 0x1c;
		inline constexpr uint8 Spring = 0x1d;
		inline constexpr uint8 Fan = 0x20;
		inline constexpr uint8 SmallShield = 0x21;
		inline constexpr uint8 Bird = 0x22;
		inline constexpr uint8 Board = 0x23;
		inline constexpr uint8 Exit = 0x29;
	}
	namespace Behaviour
	{
		inline constexpr uint8 Patrols = 2;
		inline constexpr uint8 Bridge = 0x1c;
	}

	inline constexpr std::string_view Diamondus = "jazz1/level0.000";
	inline constexpr std::string_view SecondOfDiamondus = "jazz1/level1.000";
	inline constexpr std::string_view Medivo = "jazz1/level0.002";
	inline constexpr std::string_view Letni = "jazz1/level0.003";
	inline constexpr std::string_view Technoir = "jazz1/level0.004";

	/** An enemy that walks to and fro. */
	inline int32 Turtle()
	{
		static const int32 Number = EventWhere(Diamondus, [](const Jazz1::FEvent& Event) { return Event.Kind == Kind::Enemy && Event.Behaviour == Behaviour::Patrols && Event.Health > 0; });
		return Number;
	}
	inline bool IsEnemy(const Jazz1::FObject& Object) { return Object.Kind == Kind::Enemy && Object.Health > 0 && Object.Behaviour == Behaviour::Patrols; }

	/** Fires again and again, to the right from the first step on. */
	inline Jazz2::FPlayerInput Shoots(int32 Step) { return {.X = Step < 3 ? int8{1} : int8{0}, .bFire = Step >= 3 && Step % 12 < 3}; }
}
