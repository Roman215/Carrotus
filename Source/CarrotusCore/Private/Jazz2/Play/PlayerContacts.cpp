#include "Jazz2/Play/PlayerContacts.h"
#include "Jazz2/Play/TargetHits.h"

#include <algorithm>
#include <cstdlib>

namespace Carrotus::Jazz2
{
	using namespace TargetState;

	namespace
	{
		// The objects that are no common enemies -------------------------------------------------------------------------

		void TouchTarget(FTouch& Touch)
		{
			FObject& O = Touch.O;
			FPlayer& P = Touch.P;
			switch (O.Number)
			{
			case Thing::SwayingPiece:
				TouchSwayingPiece(Touch);
				break;
			case Thing::UterusBall:
			case Thing::FloatingSucker:
			case Thing::FloatLizard:
			case Thing::XmasFloatLizard:
				TouchToughEnemy(Touch);
				break;
			case Thing::Robot:
				if (O.Health >= 0)
				{
					TouchToughEnemy(Touch);
				}
				break;
			case Thing::TurtleShell:
			case Thing::TubeTurtle:
				TouchShell(Touch);
				break;
			case Thing::SwingingVine:
				if (O.State == Opens)
				{
					P.Swinging = Touch.Index;
				}
				break;
			case Thing::Bomb:
				O.State = ObjectState::Bursts;
				break;
			case Thing::AmmoCrate:
			case Thing::CarrotCrate:
			case Thing::LifeCrate:
			case Thing::GemBarrel:
			case Thing::CarrotBarrel:
			case Thing::LifeBarrel:
			case Thing::BombCrate:
			case Thing::SpringCrate:
			case Thing::SuperRedGem:
			case Thing::AmmoBarrel:
			case Thing::GemCrate:
			case Thing::TriggerCrate:
				TouchCrate(Touch);
				break;
			case Thing::IceBox:
			case Thing::BouncerBox:
			case Thing::SeekerBox:
			case Thing::RocketBox:
			case Thing::FlameBox:
				TouchAmmoBox(Touch);
				break;
			case Thing::FrozenSpring:
			case Thing::RedSpring:
			case Thing::GreenSpring:
			case Thing::BlueSpring:
				if (P.Y <= O.Y + 4 * Pixel)
				{
					TouchSpring(Touch);
				}
				break;
			case Thing::RedSideSpring:
			case Thing::GreenSideSpring:
			case Thing::BlueSideSpring:
				TouchSpring(Touch);
				break;
			case Thing::Morph:
				TouchMorph(Touch);
				break;
			case Thing::FireShield:
			case Thing::WaterShield:
			case Thing::LightningShield:
				TouchShield(Touch);
				break;
			case Thing::SaveSign:
				TouchSaveSign(Touch);
				break;
			case Thing::TufBoss:
			case Thing::BilsyBoss:
			case Thing::RocketTurtle:
			case Thing::Bubba:
			case Thing::XmasBilsy:
				TouchBoss(Touch);
				break;
			case Thing::BollyBoss:
				if (O.Behaviour != EBehaviour::BollyGun)
				{
					TouchBoss(Touch);
				}
				else if (!Touch.IsBlow())
				{
					Hurt(Touch);
				}
				break;
			case Thing::Cheshire2:
				TouchCheshire(Touch);
				break;
			case Thing::Skeleton:
			case Thing::DoggyDogg:
			case Thing::XmasDoggy:
				TouchRunner(Touch);
				break;
			case Thing::Turtle:
			case Thing::XmasTurtle:
				TouchTurtle(Touch);
				break;
			case Thing::Fencer:
				TouchFencer(Touch);
				break;
			case Thing::Steam:
				P.SpeedY = -Pixel;
				P.IdleTime = 0;
				break;
			case Thing::RotatingRock:
				TouchRock(Touch);
				break;
			case Thing::BlasterPower:
			case Thing::BouncerPower:
			case Thing::IcePower:
			case Thing::SeekerPower:
			case Thing::RocketPower:
			case Thing::FlamePower:
			case Thing::TntPower:
			case Thing::PepperPower:
			case Thing::ElectroPower:
				TouchWeaponPower(Touch);
				break;
			case Thing::Bump:
			case Thing::CarrotBump:
				O.State = Opens;
				O.Own[2] = Touch.Player;
				break;
			case Thing::CollapsingScenery:
				if (O.State == ObjectState::Walks && P.Y < O.Y && O.Counter == 0)
				{
					O.Counter = 1;
				}
				break;
			case Thing::GemStomp:
				if (Touch.IsBlow())
				{
					O.State = ObjectState::Defeated;
				}
				break;
			case Thing::Uterus:
				TouchUterus(Touch);
				break;
			case Thing::DevilDevan:
				TouchDevilDevan(Touch);
				break;
			case Thing::SpikePlatform:
				if (P.SpeedY < 0 && P.Y > O.Y)
				{
					Hurt(Touch);
				}
				break;
			case Thing::SpikeBall:
			case Thing::SpikeBall3D:
				Hurt(Touch);
				break;
			case Thing::Copter:
				TouchCopter(Touch);
				break;
			default:
				break;
			}
		}

		void EndTouch(FTouch& Touch)
		{
			constexpr int32 HelplessFor = 0x11;
			FPlayer& P = Touch.P;
			if (Touch.bBounces && Touch.Manner == EManner::Stomps)
			{
				HopOffStomp(P);
			}
			else if (Touch.bBounces && Touch.Manner == EManner::Rams)
			{
				P.AccelerationX = 0;
				P.SpeedY = -6 * Pixel;
				P.SpeedX = -(P.SpeedX / 2);
				P.Helpless = HelplessFor;
			}
			if (Touch.Sound == 0 && Touch.bBreaks)
			{
				Touch.Sound = FirstDefeatSound + static_cast<int32>(Touch.C.Random() & 3);
			}
			if (Touch.Sound != 0)
			{
				Touch.C.PlaySoundAt(Touch.O, Touch.Sound);
			}
			if (Touch.bBreaks)
			{
				BreakToSplinters(Touch.C, Touch.Index, ESplinters::FlyFar);
			}
		}

		EManner MannerOf(const FPlayer& P, const FObject& O)
		{
			constexpr int32 FastFall = 6 * Pixel;
			if (O.Health < 0)
			{
				return EManner::Touches;
			}
			if (P.SugarRush != 0)
			{
				return EManner::Stomps;
			}
			if (IsInSpecialMove(P))
			{
				return EManner::SpecialMove;
			}
			if (O.Frozen != 0 && std::abs(P.SpeedX) > RamsIceFrom)
			{
				return EManner::Rams;
			}
			return P.Stomp < FPlayer::NoStomp && P.SpeedY > FastFall ? EManner::Stomps : EManner::Touches;
		}
	}

	int32 FrameOfFirstWay(const FStepContext& C, const FPlayer& P)
	{
		return Shows(C, P, Pose::Runs) ? C.FrameAt(C.AnimationOf(P.Character, Pose::Stands), 0) : P.Frame;
	}

	void StepPlayerContacts(FStepContext& C, int32 Index)
	{
		constexpr int32 EnoughPixels = 8;
		FObject& O = C.Object(Index);
		for (int32 Player = 0; Player < MostPlayers; ++Player)
		{
			FPlayer& P = C.Player(Player);
			const int32 Frame = MovesFirstWay(C, P) ? FrameOfFirstWay(C, P) : P.Frame;
			if (!P.bPlays || (C.World.Mode == EGameMode::TreasureHunt && P.Blinking != 0) || CountSharedPixels(C.World.Bank, O, P, Frame) < EnoughPixels)
			{
				continue;
			}
			FTouch Touch{C, Index, Player, O, P, MannerOf(P, O)};
			switch (O.Kind())
			{
			case ObjectClass::Enemy:
				TouchEnemy(Touch);
				break;
			case ObjectClass::EnemyShot:
				TouchEnemyShot(Touch);
				break;
			case ObjectClass::Pickup:
				TakePickup(C, Index, Player);
				break;
			case ObjectClass::Target:
				TouchTarget(Touch);
				EndTouch(Touch);
				break;
			default:
				break;
			}
		}
	}
}
