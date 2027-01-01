#include "Jazz2/Play/ObjectHits.h"
#include "Jazz2/Play/Players.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 LeastThaw = 3;
		constexpr uint32 SoonAgain = 8;
		constexpr uint8 HitFlash = 5;

		/** One enemy in so many leaves something to take, and every eighth something better. */
		void LeaveSomething(FStepContext& C, int32 Maker, int32 Index, int32 Odds)
		{
			const FObject& O = C.Object(Index);
			if (C.World.IsVersus() || O.Maker < ObjectMaker::Level || Maker < ObjectMaker::FirstPlayer)
			{
				return;
			}
			const auto Leave = [&](uint8 Number)
			{
				const int32 Up = static_cast<int32>(C.Random() & 0x7fff) * 0x20;
				return AddObject(C, O.X, O.Y - Up, Number, Maker);
			};
			FPlayer& Player = C.Player(Maker - ObjectMaker::FirstPlayer);
			if ((++Player.Defeats & 7) == 0)
			{
				constexpr int32 SpazGun = 0x1e;
				if (const int32 Left = Leave(Thing::FastFire); Left > 0 && Player.Character == Character::Spaz)
				{
					C.Object(Left).Animation = C.AnimationOf(AnimationSet::Pickups, SpazGun);
				}
				return;
			}
			if (const int32 Drawn = static_cast<int32>(C.Random() & 0x3fff); Drawn % Odds == 0)
			{
				constexpr std::array<uint8, 4> Things{Thing::Carrot, Thing::RedGem, Thing::GreenGem, Thing::BlueGem};
				Leave(Things[static_cast<std::size_t>(Drawn >> 8 & 3)]);
			}
		}

		/** Of either game. */
		bool IsPlainBlasterShot(const FStepContext& C, const FObject& Shot)
		{
			constexpr int32 Picture = 0x11;
			constexpr int32 Blaster = 1;
			return Shot.Animation == C.AnimationOf(AnimationSet::Ammo, Picture) ||
				(Shot.Behaviour == EBehaviour::FirstShot && Shot.Own[5] == Blaster && (Shot.ShotTraits() & ShotTrait::Powered) == 0);
		}

		void HitByCommonRules(FObjectHit& Hit)
		{
			FObject& O = Hit.O;
			const bool bFrozen = O.Frozen != 0;
			O.JustHit = HitFlash;
			O.Health = static_cast<int8>(O.Health - (bFrozen ? std::max(Hit.Strength, LeastThaw) : Hit.Strength));
			O.Frozen = 0;
			if (O.Health > 0)
			{
				return;
			}
			O.Health = 0;
			if (bFrozen)
			{
				AddIceShards(Hit.C, Hit.Index, EShards::Some);
			}
			else
			{
				Hit.Reward = EReward::Defeat;
			}
			O.State = ObjectState::Defeated;
			GivePoints(Hit.C, Hit.By.Maker, Hit.Index);
		}

		void GiveReward(FObjectHit& Hit)
		{
			constexpr int32 BurningSound = 0x4b;
			FStepContext& C = Hit.C;
			GivePoints(C, Hit.By.Maker, Hit.Index);
			if (Hit.Reward != EReward::Points)
			{
				LeaveSomething(C, Hit.By.Maker, Hit.Index, Hit.IsShot() && IsPlainBlasterShot(C, Hit.Shot) ? 5 : 10);
				if (Hit.Reward == EReward::DefeatLater)
				{
					return;
				}
			}
			if (Hit.IsWithout(ShotTrait::Burns))
			{
				BreakToSplinters(C, Hit.Index, ESplinters::Fall);
				return;
			}
			C.PlaySoundAt(Hit.O, BurningSound);
			BreakToSplinters(C, Hit.Index, ESplinters::Burn);
		}

		void Burst(FStepContext& C, FObject& Shot)
		{
			constexpr int32 PlasmaSound = 0x5f;
			Shot.State = ObjectState::Bursts;
			if (Shot.Number == Thing::PlasmaBall)
			{
				C.PlaySoundAt(Shot, PlasmaSound);
			}
			if (IsOfShield(Shot))
			{
				ScatterSparks(C, Shot, static_cast<int32>(C.Random() & 7) + 1);
			}
		}

		/** A beam meets all that is on its side at about its height. */
		bool IsInBeam(const FObject& Shot, int32 X, int32 Y)
		{
			constexpr int32 Reach = 16 * Pixel;
			return (Shot.Direction < 0 ? X <= Shot.X : Shot.X <= X) && std::abs(Shot.Y - Y) < Reach;
		}

		bool CanShoot(FStepContext& C, const FObject& Shot, int32 Index)
		{
			const FPlayer& P = C.Player(Index);
			if (!P.bPlays || Shot.Maker == MakerOf(Index))
			{
				return false;
			}
			if (C.World.Mode != EGameMode::Battle && C.World.Mode != EGameMode::CaptureTheFlag)
			{
				return true;
			}
			if (P.Blinking != 0)
			{
				return false;
			}
			if (Shot.Maker < ObjectMaker::FirstPlayer)
			{
				return true;
			}
			const FPlayer& Shooter = C.Player(Shot.Maker - ObjectMaker::FirstPlayer);
			return Shooter.Blinking == 0 && (C.World.Mode != EGameMode::CaptureTheFlag || Shooter.Team != P.Team);
		}

		void ShootPlayer(FStepContext& C, int32 Shot, int32 Index)
		{
			constexpr uint8 NeverThaws = 0xff;
			const FObject& S = C.Object(Shot);
			FPlayer& P = C.Player(Index);
			const bool bByPlayer = S.Maker >= ObjectMaker::FirstPlayer;
			if (S.Frozen != 0)
			{
				if (bByPlayer || P.Frozen != NeverThaws)
				{
					P.Frozen = S.Frozen;
				}
				return;
			}
			if (bByPlayer)
			{
				P.SpeedX = S.SpeedX < 1 ? S.Damage() * -0x20000 : S.Damage() * 0x20000;
				P.SpeedY = (-2 - S.Damage()) * 0x40000;
				if (P.Frozen != 0)
				{
					AddIceShards(C, MakerOf(Index), EShards::Many);
				}
				if (C.World.Mode == EGameMode::Race)
				{
					P.Helpless = S.Damage() * 8 + 8;
					P.IdleTime = 0;
					return;
				}
			}
			HurtPlayer(C, Index, Shot);
		}

		void Freeze(FObject& O, uint8 Time)
		{
			if (O.Frozen != 0xff)
			{
				O.Frozen = Time;
			}
			if (O.State != ObjectState::Frozen)
			{
				O.StateBefore = O.State;
			}
			O.State = ObjectState::Frozen;
		}
	}

	void ScatterSparks(FStepContext& C, const FObject& Shot, int32 Count)
	{
		constexpr int32 PlasmaSpark = 0x4b;
		constexpr int32 FireSpark = 0x56;
		const bool bPlasma = Shot.Number == Thing::PlasmaBall;
		for (; Count > 0; --Count)
		{
			const int32 Index = AddObject(C, Shot.X, Shot.Y, bPlasma ? Thing::Splinter : Thing::LandingPiece, 0);
			if (Index < 1)
			{
				return;
			}
			FObject& Spark = C.Object(Index);
			Spark.Animation = bPlasma ? C.AnimationOf(AnimationSet::Ammo, PlasmaSpark) : C.AnimationOf(AnimationSet::Pickups, FireSpark);
			Spark.Light = 1;
			Spark.LightType = 2;
		}
	}

	void TurnBack(FStepContext& C, FObject& Shot)
	{
		constexpr int32 MostY = 8 * Pixel;
		Shot.X -= Shot.SpeedX;
		Shot.SpeedX = -Shot.SpeedX;
		Shot.AccelerationX = -Shot.AccelerationX;
		Shot.Direction = static_cast<int8>(-Shot.Direction);
		const int32 Aside = (static_cast<int32>(C.Random() & 0x7fff) - 0x3fff) * 0x10;
		Shot.SpeedY = std::clamp(Aside - Shot.SpeedY, -MostY, MostY);
		C.Random();
		int32 Sparks = 0;
		do
		{
			AddSpark(C, Shot.X, Shot.Y, -Shot.Direction);
			++Sparks;
		} while (Sparks < static_cast<int32>(C.Random() & 7) + 8);
	}

	void ThrowBack(FObjectHit& Hit)
	{
		constexpr int32 FirstSound = 9;
		TurnBack(Hit.C, Hit.Shot);
		Hit.C.PlaySoundAt(Hit.O, FirstSound + static_cast<int32>(Hit.C.Random() & 3));
		++Hit.Shot.Rebounds();
		Hit.Shot.SinceRebound() = 0;
	}

	namespace
	{
		bool WasJustThrownBack(FObject& Shot)
		{
			return Shot.Rebounds() != 0 && static_cast<uint32>(Shot.SinceRebound()) < SoonAgain;
		}
	}

	void ThrowBackOrBurst(FObjectHit& Hit)
	{
		if (!Hit.IsShot() || !Hit.IsWithout(ShotTrait::Burns | ShotTrait::Beam))
		{
			return;
		}
		Hit.bShotFliesOn = true;
		if (WasJustThrownBack(Hit.Shot))
		{
			Hit.Shot.State = ObjectState::Bursts;
			return;
		}
		ThrowBack(Hit);
	}

	void HitObject(FStepContext& C, int32 Index, const FHit& By)
	{
		constexpr int32 PepperWeapon = 8;
		FObject& Shot = C.Object(By.Shot);
		if (By.Shot == 0)
		{
			Shot = {};
		}
		FObject& O = C.Object(Index);
		if (O.State == ObjectState::Defeated)
		{
			return;
		}
		FObjectHit Hit{C, By, Index, O, Shot, By.Maker < ObjectMaker::FirstPlayer ? nullptr : &C.Player(By.Maker - ObjectMaker::FirstPlayer),
			By.Shot == 0 ? By.Strength : Shot.Damage()};
		if ((O.Traits & ObjectTrait::ThrowsBack) != 0)
		{
			if (Hit.IsWithout(ShotTrait::Burns | ShotTrait::Beam))
			{
				Hit.bShotFliesOn = true;
				if (!WasJustThrownBack(Shot))
				{
					ThrowBack(Hit);
				}
			}
			else if (Hit.IsShot() && Hit.IsWithout(ShotTrait::Beam))
			{
				DeleteObject(C, By.Shot);
			}
		}
		const int32 Hits = O.Traits & ObjectTrait::HitsMask;
		if (Hits == ObjectTrait::Untouched)
		{
			return;
		}
		if (Hits == ObjectTrait::StopsShots)
		{
			Shot.State = ObjectState::Bursts;
			return;
		}
		if (O.Health > 0 && Hits != ObjectTrait::HasOwnHits)
		{
			HitByCommonRules(Hit);
		}
		Hit.bShotFliesOn |= Shot.Own[5] == PepperWeapon;

		const EAfterHit After = O.Kind() == ObjectClass::Target ? HitTarget(Hit) : EAfterHit::Rewards;
		if (After == EAfterHit::Ends)
		{
			return;
		}
		if (After == EAfterHit::Rewards && Hit.Reward != EReward::None)
		{
			GiveReward(Hit);
		}
		if (!Hit.bShotFliesOn && Hit.IsShot())
		{
			Burst(C, Shot);
		}
	}

	void StepShotContacts(FStepContext& C, int32 Index)
	{
		FObject& Shot = C.Object(Index);
		const bool bBeam = (Shot.ShotTraits() & ShotTrait::Beam) != 0;
		if (C.World.IsVersus())
		{
			for (int32 Each = 0; Each < MostPlayers; ++Each)
			{
				const FPlayer& P = C.Player(Each);
				if (CanShoot(C, Shot, Each) && (bBeam ? IsInBeam(Shot, P.X, P.Y) : CountSharedPixels(C.World.Bank, Shot, P) != 0))
				{
					ShootPlayer(C, Index, Each);
					if (!bBeam)
					{
						Shot.State = ObjectState::Bursts;
					}
					if (Shot.State == ObjectState::Bursts)
					{
						break;
					}
				}
			}
		}
		for (int32 Each = 1; Each < C.S.ObjectEnd; ++Each)
		{
			FObject& O = C.Object(Each);
			const uint8 Kind = O.Kind();
			if (O.Behaviour == EBehaviour::None || (Kind != ObjectClass::Enemy && Kind != ObjectClass::Target && Kind != ObjectClass::Pickup) ||
				!(bBeam ? IsInBeam(Shot, O.X, O.Y) : CountSharedPixels(C.World.Bank, Shot, O) != 0))
			{
				continue;
			}
			if (Kind == ObjectClass::Pickup)
			{
				if (O.SpeedX == 0 && O.SpeedY == 0)
				{
					O.SpeedX = Shot.SpeedX / 2;
					O.SpeedY = Shot.SpeedY / 2;
					O.Direction = Shot.Direction;
				}
				continue;
			}
			if (Shot.Frozen == 0 || (O.Traits & ObjectTrait::NeverFreezes) != 0)
			{
				HitObject(C, Each, {.Maker = Shot.Maker, .Shot = Index});
			}
			else
			{
				Freeze(O, Shot.Frozen);
				Shot.State = ObjectState::Bursts;
			}
			if (!bBeam)
			{
				return;
			}
		}
	}
}
