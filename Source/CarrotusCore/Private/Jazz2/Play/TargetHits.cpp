#include "Jazz2/Play/Players.h"
#include "Jazz2/Play/TargetHits.h"

#include <algorithm>
#include <cstdlib>

namespace Carrotus::Jazz2
{
	using namespace TargetState;

	namespace
	{
		constexpr int32 ShieldTime = 2800;
		constexpr int32 ChangeTime = 2100;

		void HitMorph(FObjectHit& Hit)
		{
			constexpr int32 ChangeSound = 0x70;
			constexpr int32 MonitorSound = 0x4a;
			if (Hit.Player == nullptr)
			{
				return;
			}
			FPlayer& P = *Hit.Player;
			Hit.O.State = ObjectState::Defeated;
			Hit.Reward = EReward::Points;
			Hit.C.PlaySoundAt(P.X, P.Y, BreakingSound);
			Hit.C.PlaySoundAt(P.X, P.Y, ChangeSound);
			P.Changing = ChangeTime;
			ChangeCharacter(P, Hit.O.Number == Thing::BirdMorph ? Character::Bird
				: IsJazz(P.Character) ? Character::Spaz
				: P.Character == Character::Spaz ? Character::Lori : Character::Jazz);
			Hit.C.PlaySoundAt(Hit.O, MonitorSound);
		}

		void HitShield(FObjectHit& Hit)
		{
			constexpr int32 ShieldSound = 0x98;
			if (Hit.Player == nullptr)
			{
				return;
			}
			FPlayer& P = *Hit.Player;
			P.ShieldTime = ShieldTime;
			P.Shield = Hit.O.Number - Thing::FireShield + 1;
			P.Weapon = 0;
			Hit.Reward = EReward::Points;
			Hit.C.PlaySoundAt(P.X, P.Y, BreakingSound);
			Hit.C.PlaySoundAt(Hit.O, ShieldSound);
		}

		EAfterHit HitEndSign(FObjectHit& Hit)
		{
			if (Hit.Player == nullptr)
			{
				return EAfterHit::EndsShot;
			}
			FPlayer& P = *Hit.Player;
			if (Hit.C.World.Mode == EGameMode::TreasureHunt)
			{
				if (P.Gems[0] < Hit.C.World.GemsToWin)
				{
					return EAfterHit::Rewards;
				}
				if (P.LapStart == 0)
				{
					P.LapStart = Hit.C.S.Steps;
				}
				if (P.Finished == 0)
				{
					P.Finished = 1;
				}
			}
			Hit.O.State = Opens;
			EndLevelAt(Hit.C, P, Hit.O.Own[2] == 0 ? EDestination::Next : EDestination::SecretLevel);
			return EAfterHit::EndsShot;
		}

		void HitSaveSign(FObjectHit& Hit)
		{
			FObject& O = Hit.O;
			if (O.State == ObjectState::Walks || (Hit.C.World.Mode == EGameMode::Cooperative && O.State == Ends))
			{
				GivePoints(Hit.C, Hit.By.Maker, Hit.Index);
				O.State = Opens;
				O.Own[1] = Hit.By.Maker;
				O.Traits = ObjectTrait::HasOwnHits;
			}
		}

		void HitWeaponPower(FObjectHit& Hit)
		{
			if (Hit.Player == nullptr)
			{
				return;
			}
			FPlayer& P = *Hit.Player;
			const int32 Weapon = Hit.O.Own[5];
			const bool bFlame = Hit.O.Number == Thing::FlamePower;
			const int32 Given = bFlame ? 640 : 20;
			const auto Slot = static_cast<std::size_t>(Weapon);
			int32& Ammo = P.Ammo[Slot];
			if (P.PowerUp[Slot] == 0)
			{
				P.PowerUp[Slot] = 1;
				P.Weapon = Weapon;
				if (Ammo == 0)
				{
					Ammo = Given;
				}
				TellPowerUp(P);
			}
			else
			{
				Ammo += Given;
				if (Hit.C.World.IsVersus())
				{
					Ammo = std::min(Ammo, bFlame ? 1600 : 50);
				}
			}
			Hit.Reward = EReward::Points;
			Hit.O.Traits = ObjectTrait::Untouched;
			Hit.C.PlaySoundAt(Hit.O, BreakingSound);
		}
	}

	EAfterHit HitTarget(FObjectHit& Hit)
	{
		FObject& O = Hit.O;
		switch (O.Number)
		{
		case Thing::UterusBall:
			return HitUterusBall(Hit);
		case Thing::TurtleShell:
			HitTurtleShell(Hit);
			break;
		case Thing::AmmoCrate:
		case Thing::CarrotCrate:
		case Thing::LifeCrate:
		case Thing::BombCrate:
		case Thing::SpringCrate:
		case Thing::GemCrate:
			O.State = Opens;
			O.Traits = ObjectTrait::Untouched;
			GivePoints(Hit.C, Hit.By.Maker, Hit.Index);
			return EAfterHit::EndsShot;
		case Thing::GemBarrel:
		case Thing::CarrotBarrel:
		case Thing::LifeBarrel:
		case Thing::AmmoBarrel:
		case Thing::TriggerCrate:
			HitBarrel(Hit);
			break;
		case Thing::IceBox:
		case Thing::BouncerBox:
		case Thing::SeekerBox:
		case Thing::RocketBox:
		case Thing::FlameBox:
			O.State = Opens;
			O.Traits = ObjectTrait::Untouched;
			Hit.C.PlaySoundAt(O, BreakingSound);
			break;
		case Thing::Tnt:
			return HitTnt(Hit);
		case Thing::FrozenSpring:
		case Thing::RedSpring:
		case Thing::GreenSpring:
		case Thing::BlueSpring:
			if (!Hit.IsWithout(ShotTrait::Burns))
			{
				O.Frozen = 0;
				O.Traits = ObjectTrait::Untouched;
			}
			break;
		case Thing::SuperRedGem:
			HitSuperRedGem(Hit);
			break;
		case Thing::CagedBird:
			return HitCage(Hit);
		case Thing::Morph:
		case Thing::BirdMorph:
			HitMorph(Hit);
			break;
		case Thing::FireShield:
		case Thing::WaterShield:
		case Thing::LightningShield:
			HitShield(Hit);
			break;
		case Thing::EndSign:
			return HitEndSign(Hit);
		case Thing::SaveSign:
			HitSaveSign(Hit);
			return EAfterHit::EndsShot;
		case Thing::BonusSign:
			if (Hit.Player != nullptr)
			{
				O.State = Opens;
				EndLevelAt(Hit.C, *Hit.Player, EDestination::SecretLevel);
			}
			return EAfterHit::EndsShot;
		case Thing::RedSideSpring:
		case Thing::GreenSideSpring:
		case Thing::BlueSideSpring:
			ThrowBackOrBurst(Hit);
			break;
		case Thing::TufBoss:
		case Thing::BilsyBoss:
		case Thing::RocketTurtle:
		case Thing::Bubba:
		case Thing::BollyBoss:
		case Thing::XmasBilsy:
			HitBoss(Hit);
			break;
		case Thing::Caterpillar:
			O.State = IsHit;
			break;
		case Thing::Cheshire1:
			if (O.State == ObjectState::Walks)
			{
				O.State = Attacks;
			}
			Hit.bShotFliesOn = true;
			break;
		case Thing::Skeleton:
			HitSkeleton(Hit);
			break;
		case Thing::DoggyDogg:
		case Thing::XmasDoggy:
			HitDoggy(Hit);
			break;
		case Thing::Turtle:
		case Thing::XmasTurtle:
			HitTurtle(Hit);
			break;
		case Thing::RotatingRock:
			HitRock(Hit);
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
			HitWeaponPower(Hit);
			break;
		case Thing::QueenBoss:
			HitQueen(Hit);
			break;
		case Thing::FloatingSucker:
			HitFloatingSucker(Hit);
			break;
		case Thing::FloatLizard:
		case Thing::XmasFloatLizard:
			HitFloatLizard(Hit);
			break;
		case Thing::ShotScenery:
			return HitShotScenery(Hit);
		case Thing::BombScenery:
			return HitBombScenery(Hit);
		case Thing::CollapsingScenery:
			return HitCollapsingScenery(Hit);
		case Thing::StompScenery:
			HitStompScenery(Hit);
			break;
		case Thing::SmallTree:
		case Thing::CarrotusPole:
		case Thing::PsychPole:
		case Thing::DiamondusPole:
		case Thing::JunglePole:
			HitPole(Hit);
			break;
		case Thing::Uterus:
			HitUterus(Hit);
			return EAfterHit::EndsShot;
		case Thing::DevilDevan:
			return HitDevilDevan(Hit);
		case Thing::Robot:
			HitRobot(Hit);
			break;
		case Thing::FruitPlatform:
		case Thing::BollyPlatform:
		case Thing::GrassPlatform:
		case Thing::PinkPlatform:
		case Thing::SonicPlatform:
		case Thing::SpikePlatform:
			if (O.Own[3] == 0)
			{
				PushPlatform(Hit);
			}
			break;
		case Thing::SpikeBall:
			PushPlatform(Hit);
			O.Health = static_cast<int8>(O.Health - Hit.Strength);
			if (O.Health < 1)
			{
				O.State = ObjectState::Defeated;
			}
			break;
		case Thing::BigRock:
		case Thing::BigBox:
			if (Hit.IsShot() && !Hit.IsWithout(ShotTrait::Burns | ShotTrait::Beam))
			{
				O.Frozen = 0;
			}
			break;
		default:
			break;
		}
		return EAfterHit::Rewards;
	}
}
