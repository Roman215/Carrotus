#include "Guests/FirstStep.h"
#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/Players.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 HurtTime = 0x46;
		constexpr int32 SafeTime = -0xd2;

		bool IsObject(const FStepContext& C, int32 By)
		{
			return By > 0 && By < C.S.ObjectEnd;
		}

		void MakeSafe(FPlayer& P)
		{
			P.Invincible = SafeTime;
			P.Blinking = SafeTime;
		}
	}

	void Cry(FStepContext& C, const FPlayer& P, bool bBehindShield)
	{
		constexpr std::array<int32, 8> JazzCries{0x10c, 0x10d, 0x10e, 0x10f, 0x111, 0x112, 0x113, 0x114};
		constexpr int32 FirstLoriCry = 0x122;
		constexpr int32 SpazCry = 0x1a8;
		constexpr int32 SpazAnger = 0x1b7;
		switch (P.Character)
		{
		case Character::Jazz:
			C.PlaySoundAt(P.X, P.Y, JazzCries[C.Random() & 7]);
			break;
		case Character::Lori:
			C.PlaySoundAt(P.X, P.Y, FirstLoriCry + static_cast<int32>(C.Random() & 7));
			break;
		case Character::Spaz:
			C.PlaySoundAt(P.X, P.Y, bBehindShield ? SpazAnger : SpazCry + static_cast<int32>(C.Random() & 1));
			break;
		case Character::FirstJazz:
			C.PlaySoundAt(P.X, P.Y, C.World.FirstJazz->HurtSound);
			break;
		default:
			break;
		}
	}

	namespace
	{
		void HitShieldOf(FStepContext& C, int32 Index)
		{
			constexpr int32 TimeLost = 0x15e;
			constexpr int32 BreakingSound = 0x9b;
			constexpr int32 FireShield = 1;
			constexpr int32 PlasmaShield = 3;
			constexpr int32 MostSparks = 10;
			FPlayer& P = C.Player(Index);
			MakeSafe(P);
			P.IdleTime = 0;
			P.ShieldTime -= TimeLost;
			if (P.Shield == PlasmaShield || P.Shield == FireShield)
			{
				const bool bPlasma = P.Shield == PlasmaShield;
				for (int32 Sparks = 0; Sparks < MostSparks; ++Sparks)
				{
					const int32 Spark = AddObject(C, P.X, P.Y, bPlasma ? Thing::Splinter : Thing::LandingPiece, MakerOf(Index));
					if (Spark < 1)
					{
						break;
					}
					FObject& O = C.Object(Spark);
					O.Animation = bPlasma ? C.AnimationOf(AnimationSet::Ammo, 0x4b) : C.AnimationOf(AnimationSet::Pickups, 0x56);
					O.Light = 1;
					O.LightType = 2;
				}
			}
			if (P.ShieldTime < 1)
			{
				C.PlaySoundAt(P.X, P.Y, BreakingSound);
				P.ShieldTime = -1;
			}
			Cry(C, P, true);
		}

		int32 GemsShotOff(const FStepContext& C, int32 By)
		{
			if (By >= ObjectMaker::FirstPlayer)
			{
				return 10;
			}
			const FObject& Shot = C.S.Objects[static_cast<std::size_t>(By)];
			const int32 Weapon = Shot.Own[5];
			return Weapon < 4 || Weapon == 6 ? 3 : Shot.Number == Thing::LaserBeam ? 25 : 10;
		}

		/** In a treasure hunt gems fly off instead, the way the blow came. */
		void LoseGems(FStepContext& C, int32 Index, int32 By)
		{
			constexpr int32 PerStep = 0x20000;
			constexpr int32 Most = 7;
			FPlayer& P = C.Player(Index);
			int32 Aside = 0;
			int32 Down = 0;
			if (By >= ObjectMaker::FirstPlayer)
			{
				const FPlayer& Other = C.Player(By - ObjectMaker::FirstPlayer);
				Aside = Other.SpeedX;
				Down = Other.SpeedY;
			}
			else if (IsObject(C, By))
			{
				Aside = C.Object(By).SpeedX;
				Down = C.Object(By).SpeedY;
			}
			Aside = std::clamp(Aside / PerStep, -Most, Most);
			Down = std::clamp(Down / PerStep, -Most, Most);
			for (int32 Left = std::min(P.Gems[0], GemsShotOff(C, By)); Left != 0; --Left)
			{
				const int32 Gem = AddObject(C, P.X, P.Y, Thing::RedGem, MakerOf(Index));
				if (Gem < 1)
				{
					break;
				}
				FObject& O = C.Object(Gem);
				O.SpeedX = static_cast<int32>(C.Random() & 0x3f) * Aside * 0x1000;
				O.SpeedY = Down * PerStep - static_cast<int32>(C.Random() & 0x7fff) * 0x10;
				O.Class = ObjectClass::PickupSoon;
				O.Behaviour = EBehaviour::LooseDiamond;
				--P.Gems[0];
			}
		}

		int32 DamageOf(const FStepContext& C, int32 By)
		{
			if (By >= ObjectMaker::FirstPlayer)
			{
				return 2;
			}
			if (!IsObject(C, By))
			{
				return 1;
			}
			const FObject& O = C.S.Objects[static_cast<std::size_t>(By)];
			if (C.World.Mode == EGameMode::Battle || C.World.Mode == EGameMode::CaptureTheFlag)
			{
				return (O.ShotTraits() & ShotTrait::Powered) != 0 ? 2 : 1;
			}
			return O.Kind() == ObjectClass::EnemyShot ? static_cast<int8>(O.Damage()) : 1;
		}

		/** In a battle a defeat counts for the other and costs no life. */
		bool CountsForOther(FStepContext& C, FPlayer& P, int32 By)
		{
			if (C.World.Mode != EGameMode::Battle || By < 1)
			{
				return false;
			}
			const int32 Winner = (IsObject(C, By) ? C.Object(By).Maker : By) - ObjectMaker::FirstPlayer;
			if (Winner < 0 || Winner >= MostPlayers)
			{
				return true;
			}
			FPlayer& Other = C.Player(Winner);
			++Other.Laps;
			if (Other.Laps >= C.World.GemsToWin && Other.Finished == 0)
			{
				P.Health = 1;
				Other.Finished = 1;
				Other.LapStart = C.S.Steps;
			}
			return true;
		}

	}

	bool HurtPlayer(FStepContext& C, int32 Index, int32 By)
	{
		constexpr int32 StillStomps = 0x28;
		FPlayer& P = C.Player(Index);
		const bool bFrozen = By > 0 && By < C.ObjectLimit() && C.Object(By).Frozen != 0;
		if (P.Dying > 0 || P.Stomp < StillStomps || P.Invincible != 0 || P.SugarRush != 0 || C.S.LevelEnd != ELevelEnd::NotYet ||
			P.Blinking != 0 || bFrozen)
		{
			return false;
		}
		P.IdleTime = 0;
		if (C.World.bHurtsElsewhere)
		{
			C.Out.Struck[static_cast<std::size_t>(Index)] = true;
			return true;
		}
		C.Out.Hurt[static_cast<std::size_t>(Index)] = true;
		if (P.bHasBird)
		{
			P.bHasBird = false;
			MakeSafe(P);
			P.Dying = HurtTime;
			return true;
		}
		if (Guests::TakesHit(C.S, Index))
		{
			MakeSafe(P);
			Cry(C, P, true);
			return true;
		}
		if (P.ShieldTime > 0)
		{
			HitShieldOf(C, Index);
			return true;
		}
		if (C.World.Mode == EGameMode::TreasureHunt &&
			(By >= ObjectMaker::FirstPlayer || (By > 0 && By < C.ObjectLimit() && C.Object(By).Class == ObjectClass::Shot)))
		{
			LoseGems(C, Index, By);
			P.Dying = HurtTime;
			return true;
		}
		P.Health = static_cast<int8>(P.Health - DamageOf(C, By));
		if (P.Health < 1)
		{
			P.Health = 0;
			// Who carries a flag goes on doing so: only a game over the network takes it from them.
			if (C.World.Mode != EGameMode::CaptureTheFlag && !CountsForOther(C, P, By))
			{
				--P.Lives;
			}
		}
		Cry(C, P, false);
		P.Dying = HurtTime;
		return true;
	}
}
