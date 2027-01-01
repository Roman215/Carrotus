#include "Jazz2/Play/Enemies.h"
#include "Jazz2/Play/Players.h"

#include <cmath>

namespace Carrotus::Jazz2
{
	namespace
	{
		namespace Part
		{
			constexpr int32 Casts = 0;
			constexpr int32 Flies = 2;
			constexpr int32 Spell = 3;
		}
	}

	/** It flies after whom it is meant for, a player or an object. */
	void StepWitchSpell(FStepContext& C, int32 Index)
	{
		constexpr int32 LastsUntil = 0x8d;
		constexpr int32 Speed = 4 * Pixel;
		constexpr int32 Flash = 4;
		FObject& O = C.Object(Index);
		int32& Victim = O.Own[2];
		int32& Age = O.Own[3];
		switch (O.State)
		{
		case ObjectState::Defeated:
		case ObjectState::FallsAsleep:
			DeleteObject(C, Index);
			return;
		case ObjectState::Starts:
			O.Damage() = 1;
			O.Class = ObjectClass::EnemyShot;
			ChangeTo(C, O, AnimationSet::Witch, Part::Spell);
			O.LastAnimation = C.AnimationOf(AnimationSet::Ammo, Flash);
			O.LightType = 2;
			C.ShowStep(O);
			O.State = ObjectState::Flies;
			break;
		case ObjectState::Bursts:
			O.Frozen = 0;
			Vanish(C, Index);
			return;
		case ObjectState::Flies:
			break;
		default:
			return;
		}
		if (++Age >= LastsUntil)
		{
			O.State = ObjectState::Bursts;
			Vanish(C, Index);
			return;
		}
		if ((Age & 3) == 3)
		{
			const bool bPlayer = Victim >= ObjectMaker::FirstPlayer;
			const int32 X = ((bPlayer ? C.Player(Victim - ObjectMaker::FirstPlayer).X : C.Object(Victim).X) - O.X) / Pixel;
			const int32 Y = ((bPlayer ? C.Player(Victim - ObjectMaker::FirstPlayer).Y : C.Object(Victim).Y) - O.Y) / Pixel;
			const int32 Distance = static_cast<int32>(std::sqrt(static_cast<double>(X * X + Y * Y)));
			if (Distance > 0)
			{
				O.SpeedX = X * (Speed / Distance);
				O.SpeedY = Y * (Speed / Distance);
				LookAlong(O);
			}
		}
		O.X += O.SpeedX;
		O.Y += O.SpeedY;
		if (AnimateAfter(C, O, 3))
		{
			O.AnimationStep = 0;
		}
		C.ShowStep(O);
		C.Show(Index);
	}

	void StepWitch(FStepContext& C, int32 Index)
	{
		constexpr uint8 Casts = 0x16;
		constexpr uint8 FliesAway = 0x19;
		constexpr int32 SeesWithin = 0x20000;
		constexpr int32 FollowsFor = 0x8c;
		constexpr int32 SpellStep = 9;
		constexpr int32 Laughter = 0x1e4;
		constexpr int32 SpellSound = 0x1e5;
		constexpr int32 Above = 96 * Pixel;
		FObject& O = C.Object(Index);
		int32& Victim = O.Own[2];
		int32& Followed = O.Own[3];
		int32& Turn = O.Own[5];
		const auto ShowNext = [&]
		{
			if (AnimateAfter(C, O, 6))
			{
				O.AnimationStep = 0;
			}
			C.ShowStep(O);
			C.Show(Index);
		};
		switch (O.State)
		{
		case ObjectState::Starts:
		case EnemyState::Rests:
			O.State = EnemyState::Rests;
			Turn += 4;
			O.X = Sine(Turn) * 0x60 + O.HomeX;
			O.Direction = (Turn & 0x3ff) < 0x200 ? 1 : -1;
			O.Y = Cosine(Turn) * 0x40 + O.HomeY;
			if (const int32 Seen = FindPlayer(C, Index, SeesWithin).Index; Seen >= 0)
			{
				O.State = ObjectState::Flies;
				O.Animation = C.AnimationOf(AnimationSet::Witch, Part::Flies);
				Victim = MakerOf(Seen);
				Followed = 0;
			}
			ShowNext();
			break;
		case ObjectState::Flies:
		{
			Victim = std::max(Victim, ObjectMaker::FirstPlayer);
			const FPlayer& P = C.Player(Victim - ObjectMaker::FirstPlayer);
			if (P.Character == Character::Frog)
			{
				C.PlaySoundAt(O, Laughter);
				O.State = FliesAway;
				Followed = 0;
			}
			O.SpeedX = (O.SpeedX + std::clamp(Sine(C.S.Steps) * 0x40 + P.X - O.X, -8 * Pixel, 8 * Pixel)) / 4;
			O.SpeedY = (O.SpeedY + std::clamp(P.Y - O.Y - Above, -4 * Pixel, 4 * Pixel)) / 4;
			LookAlong(O);
			O.X += O.SpeedX;
			O.Y += O.SpeedY;
			++Followed;
			if (O.Y > O.HomeY + Above)
			{
				O.Y = O.HomeY + Above;
			}
			else if (Followed > FollowsFor)
			{
				O.State = Casts;
				Followed = 0;
				ChangeTo(C, O, AnimationSet::Witch, Part::Casts);
			}
			ShowNext();
			break;
		}
		case Casts:
			if (AnimateAfter(C, O, 4))
			{
				O.State = ObjectState::Flies;
				ChangeTo(C, O, AnimationSet::Witch, Part::Flies);
			}
			else if (O.Counter == 0 && O.AnimationStep == SpellStep)
			{
				if (const int32 Added = AddAtGun(C, Index, Thing::Bare); Added >= 0)
				{
					FObject& Spell = C.Object(Added);
					Spell.Behaviour = EBehaviour::WitchSpell;
					Spell.Own[2] = Victim;
					Spell.Range = 0x23;
				}
				C.PlaySoundAt(O, SpellSound);
			}
			C.ShowStep(O);
			C.Show(Index);
			break;
		case ObjectState::Frozen:
			Thaw(O);
			C.Show(Index);
			break;
		case FliesAway:
			O.SpeedX += O.Direction < 0 ? -0x4000 : 0x4000;
			O.X += O.SpeedX;
			ShowNext();
			break;
		default:
			StepAsUsual(C, Index);
			break;
		}
	}
}
