#include "Jazz2/Play/PlayerContacts.h"
#include "Jazz2/Play/TargetHits.h"

#include <algorithm>
#include <cstdlib>

namespace Carrotus::Jazz2
{
	using namespace TargetState;

	namespace
	{
		constexpr int8 Blow = 4;
		constexpr int32 AfterBossHit = -0x23;

		/** True when that was too much for it. */
		bool TakeBlow(FTouch& Touch)
		{
			Touch.O.JustHit = HitFlash;
			Touch.O.Health = static_cast<int8>(Touch.O.Health - Blow);
			Thaw(Touch);
			return Touch.O.Health < 1;
		}

		void Defeat(FTouch& Touch)
		{
			Touch.O.Health = 0;
			Touch.O.State = ObjectState::Defeated;
			Break(Touch);
		}

		/** After a blow against a boss a special move is over. */
		void BounceOffBoss(FTouch& Touch)
		{
			Touch.P.Special = 0;
			BounceSafely(Touch, AfterBossHit);
		}
	}

	void TouchEnemy(FTouch& Touch)
	{
		FObject& O = Touch.O;
		if (!Touch.IsBlow())
		{
			Hurt(Touch);
			return;
		}
		const bool bFrozen = O.Frozen != 0;
		O.Health = static_cast<int8>(O.Health - Blow);
		const bool bDefeated = O.Health < 1;
		if (bDefeated)
		{
			O.Health = 0;
			GivePoints(Touch.C, Touch.Maker(), Touch.Index);
			O.State = ObjectState::Defeated;
		}
		else
		{
			O.JustHit = HitFlash;
		}
		if (bFrozen)
		{
			AddIceShards(Touch.C, Touch.Index, EShards::Many);
		}
		else
		{
			Touch.C.PlaySoundAt(O, FirstDefeatSound + static_cast<int32>(Touch.C.Random() & 3));
		}
		if (Touch.Manner == EManner::Stomps)
		{
			HopOffStomp(Touch.P);
			Touch.P.Invincible = AfterStomp;
			Touch.P.Special = 0;
		}
		if (bDefeated && !bFrozen)
		{
			BreakToSplinters(Touch.C, Touch.Index, ESplinters::FlyFar);
		}
	}

	void TouchEnemyShot(FTouch& Touch)
	{
		constexpr int32 SpellTime = 0x8c;
		constexpr int32 SpellSound = 0xdd;
		FPlayer& P = Touch.P;
		if (Touch.O.Behaviour != EBehaviour::WitchSpell || P.Dying > 0 || P.Invincible != 0)
		{
			Hurt(Touch);
		}
		else if (IsRabbit(P))
		{
			P.Character = Character::Frog;
			P.FrogTime = SpellTime;
			P.Riding = FPlayer::RidesNothing;
			Touch.C.PlaySoundAt(Touch.O, SpellSound);
		}
		Touch.O.State = ObjectState::Bursts;
	}

	/** Enemies that take blows as bosses do, but are gone after the last. */
	void TouchToughEnemy(FTouch& Touch)
	{
		if (!Touch.IsBlow())
		{
			Hurt(Touch);
			return;
		}
		if (TakeBlow(Touch))
		{
			Defeat(Touch);
			Touch.bBreaks = Touch.O.Number != Thing::UterusBall;
		}
		BounceOffBoss(Touch);
	}

	void TouchShell(FTouch& Touch)
	{
		constexpr int32 ShellSound = 0x9d;
		if (Touch.IsBlow())
		{
			Touch.O.State = ObjectState::Defeated;
			Touch.Sound = ShellSound;
			Break(Touch);
			BounceSafely(Touch, AfterStomp);
		}
		else if (Touch.O.Number == Thing::TubeTurtle)
		{
			Hurt(Touch);
		}
	}

	void TouchBoss(FTouch& Touch)
	{
		constexpr uint8 Throws = 0x22;
		constexpr int32 ThrownFor = 0x23;
		FObject& O = Touch.O;
		FPlayer& P = Touch.P;
		if (O.Health < 0)
		{
			return;
		}
		if (!Touch.IsBlow())
		{
			Hurt(Touch);
			if (O.Number == Thing::Bubba && O.State == Throws)
			{
				P.SpeedX = O.SpeedX;
				P.AccelerationX = O.SpeedX / 64;
				P.SpeedY = O.SpeedY;
				P.AccelerationY = 0;
				P.Helpless = ThrownFor;
				P.IdleTime = 0;
			}
			return;
		}
		if (TakeBlow(Touch))
		{
			O.Health = 0;
			O.Counter = 0;
			O.State = Ends;
			Break(Touch);
		}
		BounceOffBoss(Touch);
	}

	/** Skeletons, and dogs, who get angry when they are touched. */
	void TouchRunner(FTouch& Touch)
	{
		constexpr uint8 Runs = 0x10;
		constexpr int32 AngrySound = 0xc2;
		constexpr int32 XmasAngrySound = 0x1fc;
		FObject& O = Touch.O;
		if (O.Number != Thing::Skeleton && O.State != Runs)
		{
			Touch.C.PlaySoundAt(O, O.Number == Thing::DoggyDogg ? AngrySound : XmasAngrySound);
		}
		if (!Touch.IsBlow())
		{
			Hurt(Touch);
		}
		else
		{
			if (TakeBlow(Touch))
			{
				Defeat(Touch);
			}
			BounceSafely(Touch, AfterStomp);
		}
		if (O.State == ObjectState::Frozen || O.State == ObjectState::Defeated)
		{
			return;
		}
		if (O.State != Runs)
		{
			O.State = Runs;
			O.Own[3] = 0xff;
			O.Counter = Touch.C.S.Steps & 7;
		}
		O.Own[2] = Touch.Player;
	}

	void TouchTurtle(FTouch& Touch)
	{
		if (!Touch.IsBlow())
		{
			if (Touch.O.Traits == 0)
			{
				Hurt(Touch);
			}
			return;
		}
		if (TakeBlow(Touch))
		{
			DeleteObject(Touch.C, Touch.Index);
			Break(Touch);
		}
		BounceSafely(Touch, AfterStomp);
	}

	void TouchFencer(FTouch& Touch)
	{
		constexpr int32 LaughingSound = 0xd6;
		if (!Touch.IsBlow())
		{
			const int32 Before = Touch.P.Health;
			Hurt(Touch);
			Touch.Sound = Before != Touch.P.Health ? LaughingSound : 0;
			return;
		}
		if (TakeBlow(Touch))
		{
			Defeat(Touch);
		}
		BounceSafely(Touch, AfterStomp);
	}

	void TouchUterus(FTouch& Touch)
	{
		if (Touch.O.State != Attacks)
		{
			Touch.O.Health = Touch.C.World.Templates[Thing::Uterus].Health;
		}
		else if (Touch.O.Traits == 0 && !Touch.IsBlow())
		{
			Hurt(Touch);
		}
	}

	void TouchDevilDevan(FTouch& Touch)
	{
		constexpr uint8 Changes = 2;
		constexpr int32 LastAnimation = 5;
		FObject& O = Touch.O;
		int32& Life = O.Own[2];
		int32& SecondShape = O.Own[9];
		if (Life <= 0)
		{
			return;
		}
		if (!Touch.IsBlow())
		{
			Hurt(Touch);
			return;
		}
		O.JustHit = HitFlash;
		Thaw(Touch);
		Life -= 8;
		O.Health = static_cast<int8>(Life / 4);
		if (O.Health < 1 && SecondShape != 0)
		{
			Life = 0;
			O.Health = 0;
			O.State = Ends;
			O.Animation = Touch.C.AnimationOf(AnimationSet::DevilDevan, LastAnimation);
			O.Traits = ObjectTrait::HasOwnHits;
			Break(Touch);
		}
		else if (O.Health < 1)
		{
			// Shots leave its second shape half as much as this.
			O.State = Changes;
			O.AnimationStep = 0;
			O.Counter = 0;
			SecondShape = 1;
			Life = 400;
			O.Health = 100;
		}
		BounceOffBoss(Touch);
	}
}
