#pragma once

#include "Jazz2/Play/Bosses.h"

namespace Carrotus::Jazz2
{
	/** Devan himself: he runs, leaps and shoots, and when he has had enough he goes on as a flying devil. */
	struct FDevan
	{
		static constexpr uint8 Changes = 2;
		static constexpr uint8 Shoots = 7;
		static constexpr uint8 Laughs = 0x0c;
		static constexpr uint8 Spits = 0x16;
		static constexpr uint8 Arrives = 0x18;
		static constexpr uint8 Lands = 0x1d;
		static constexpr uint8 TurnsHome = 0x1f;
		static constexpr uint8 Ducks = 0x23;

		enum EPart : int32
		{
			DevilSpits = 0,
			LiesStill = 1,
			FallsDown = 2,
			HitsGround = 3,
			DevilFire = 4,
			DevilFlies = 5,
			TurnsToDevil = 6,
			DevilDies = 7,
			LaughsLoud = 8,
			ComesIn = 0x0a,
			Dissolves = 0x0b,
			Duck = 0x0d,
			Shoot = 0x0e,
			Leap = 0x10,
			Bullet = 0x11,
			Run = 0x12,
			Brake = 0x13,
			StartToRun = 0x14,
		};
		enum ERun : int32
		{
			BeginsToRun = 0,
			IsRunning = 1,
			Stops = 2,
		};
		enum EDeath : int32
		{
			Writhes = 0,
			Drops = 1,
			Lies = 2,
			Fades = 3,
			LastPart = 4,
		};

		FStepContext& C;
		int32 Index;
		FObject& O;

		/** Which part of its run or its death it is in. */
		int32& Phase() const { return O.Own[3]; }
		int32& Time() const { return O.Own[4]; }
		int32& ShotsInRow() const { return O.Own[5]; }
		int32& Height() const { return O.Own[5]; }
		/** While he flies: how far beside the player he keeps. */
		int32& Beside() const { return O.Own[6]; }
		int32& Victim() const { return O.Own[7]; }
		int32& LastWords() const { return O.Own[7]; }

		void Change(EPart Part) const { O.Animation = C.AnimationOf(AnimationSet::DevilDevan, Part); }
		void Begin(uint8 State, EPart Part) const
		{
			O.State = State;
			Change(Part);
			O.AnimationStep = 0;
			O.Counter = 0;
		}
		void RunAgain() const
		{
			Phase() = BeginsToRun;
			O.State = EnemyState::WalksOn;
			O.AnimationStep = 0;
			Change(StartToRun);
		}
		void ShowNow() const
		{
			C.ShowStep(O);
			C.Show(Index);
		}
		/** The nearest player, or the first when none is near. */
		FNearest Look(int32 Within) const
		{
			const FNearest Seen = FindPlayer(C, Index, Within);
			Victim() = std::max(Seen.Index, 0);
			return Seen;
		}
		FObject* AddShot(EPart Part, uint8 Range) const
		{
			constexpr int32 Flash = 0x50;
			FObject* const Shot = AddEnemyShot(C, Index, EBehaviour::Shot, C.AnimationOf(AnimationSet::DevilDevan, Part));
			if (Shot != nullptr)
			{
				Shot->Direction = O.Direction;
				Shot->LightType = 2;
				Shot->LastAnimation = C.AnimationOf(AnimationSet::Ammo, Flash);
				Shot->State = ObjectState::Flies;
				Shot->Range = Range;
			}
			return Shot;
		}
		void StayInLevel() const { O.X = std::min(O.X, C.World.RightEnd()); }

		void Come() const;
		void Arrive() const;
		void Laugh() const;
		void ShootOn() const;
		void Jump() const;
		void Fall() const;
		void Land() const;
		void MoveAlong() const;
		void ChooseAttack() const;
		void RunOn() const;
		void DuckDown() const;
		void ChangeShape() const;
		void BeginToFly() const;
		void Fly() const;
		void Spit() const;
		void Die() const;
	};
}
