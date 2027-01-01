#pragma once

#include "Support/GuestVisit.h"

namespace Carrotus::Tests
{
	/** Somebody of the second game, or with its weapons, on open ground of the first, and a target that lasts. */
	struct FGuestRange
	{
		static constexpr std::size_t Place = 0;
		static constexpr int8 Health = 100;
		/** What crawls in the second level, here without going anywhere. */
		static constexpr std::size_t Crawler = 6;
		static constexpr uint8 StaysThere = 0;
		/** The kind of thing that a boss is. */
		static constexpr uint8 Boss = 8;

		FGuestRange(const FJazz1Game& Game, Jazz1::EHero Hero, EPlayStyle Style, uint8 Weapon, uint16 Ammo = 10, EPlayStyle Arms = EPlayStyle::SecondGame)
			: Visit(Game, 0, 1, OpenAny(Hero, Style, Arms))
		{
			Visit.PutAt(Flat);
			Visit.StepAlone(Jazz1::PlayKey::Right, 4);
			// Until the camera has come after them.
			Visit.StepAlone(0, 600);
			Visit.State->Player.Weapon = Weapon;
			Visit.State->Player.Ammo[Weapon] = Ammo;
		}

		/** Steps with a target so many columns ahead that stays where it is. */
		void Step(int32 Keys, int32 Steps, int32 Columns)
		{
			Jazz1::FPlayState& State = *Visit.State;
			for (; Steps > 0; --Steps)
			{
				State.ObjectUsed.fill(0);
				State.ObjectUsed[Place] = 1;
				Jazz1::FObject& Object = State.Objects[Place];
				Object = {};
				static_cast<Jazz1::FEvent&>(Object) = State.Events[Crawler];
				Object.Number = Crawler;
				Object.Direction = -1;
				Object.X = Object.HomeX = static_cast<int16>(State.Player.Column + Columns);
				Object.HomeY = static_cast<int16>(State.Player.Y - Above);
				Object.Y = static_cast<int16>(Object.HomeY + 32 - Visit.World.Value().Level.Animations[Object.AnimationLeft].Height);
				Object.TileX = static_cast<uint8>(Object.X / 8);
				Object.TileY = static_cast<uint8>(Object.Y / 32);
				Object.Health = Health;
				Object.Behaviour = StaysThere;
				Object.ShotKind = 0;
				Object.Kind = bBoss ? Boss : Object.Kind;
				Visit.Step(Keys);
				Taken += Health - Object.Health;
				State.Player.Health = State.Player.FullHealth;
			}
		}

		uint16 Ammo() const { return Visit.Player().Ammo[Visit.Player().Weapon]; }

		FGuestLevel Visit;
		/** So many pixels higher than the player the target is. */
		int32 Above = 0;
		bool bBoss = false;
		int32 Taken = 0;
	};
}
