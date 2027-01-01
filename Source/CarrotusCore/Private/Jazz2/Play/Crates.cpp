#include "Jazz2/Play/Pushing.h"

#include <array>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 LiesFor = 0x11;

		/** Something comes out a little above. */
		int32 AddAbove(FStepContext& C, const FObject& O, uint8 Number)
		{
			const int32 Up = static_cast<int32>(C.Random() & 0x7fff) * 8;
			const int32 Aside = static_cast<int32>(C.Random() & 0x7fff) * 8 - 0x1fff8;
			return AddObject(C, O.X + Aside, O.Y - Up, Number, 0);
		}

		/** The same with a speed; it can be taken only after a while. */
		void SpillOut(FStepContext& C, const FObject& O, uint8 Number)
		{
			if (const int32 Index = AddAbove(C, O, Number); Index > 0)
			{
				FObject& Out = C.Object(Index);
				Out.Class = ObjectClass::PickupSoon;
				Out.Own[4] = LiesFor;
				Out.SpeedX = (static_cast<int32>(C.Random() & 0x7fff) - 0x3fff) * 0x10;
				Out.SpeedY = static_cast<int32>(C.Random() & 0x7fff) * 8 - 0x1fff8;
				if (Out.SpeedX < 0)
				{
					Out.Direction = -1;
				}
			}
		}

		void AnimateEachEighth(FStepContext& C, FObject& O)
		{
			if ((C.S.Steps & 7) == 0)
			{
				C.Animate(O);
				C.ShowStep(O);
			}
		}

		void ThawToPush(FObject& O)
		{
			Thaw(O);
			if (O.Frozen == 0)
			{
				PushedTo(O) = 0;
			}
		}

		int32 AtHome(const FStepContext& C, const FObject& O, int32 Shift, int32 Bits)
		{
			return C.EventParameter(TileOf(O.HomeX), TileOf(O.HomeY), Shift, Bits);
		}
	}

	void StepMonitor(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		switch (O.State)
		{
		case ObjectState::Starts:
			PutOnGround(C, Index);
			if (O.Direction == 0)
			{
				O.Direction = 1;
			}
			else if (((O.Y ^ O.X) & TileUnits) != 0)
			{
				O.Direction = -1;
			}
			O.State = ObjectState::Walks;
			break;
		case ObjectState::Walks:
			AnimateEachEighth(C, O);
			StandToPush(C, Index);
			break;
		case ObjectState::Defeated:
			LetGo(C, Index);
			if (O.LastAnimation == 0)
			{
				DeleteObject(C, Index);
				break;
			}
			O.AnimationStep = 0;
			O.Frozen = 0;
			O.Behaviour = EBehaviour::Vanishing;
			break;
		case ObjectState::FallsAsleep:
			LetGo(C, Index);
			PutToSleep(C, Index);
			break;
		case BreaksOpen:
		case BreaksOpen + 1:
			C.Show(Index);
			LetGo(C, Index);
			break;
		case FallsDown:
			FallToPush(C, Index);
			break;
		case ObjectState::Frozen:
			ThawToPush(O);
			StandToPush(C, Index);
			break;
		default:
			break;
		}
	}

	namespace
	{
		/** What a crate or barrel holds. */
		enum class EContent : int32
		{
			Gems = -1,
			Ammo = 1,
			Carrot = 2,
			Life = 3,
			Spring = 4,
			Bomb = 5,
			Trigger = 6,
		};

		void BreakBoards(FStepContext& C, const FObject& O)
		{
			constexpr int32 Barrel = 0x03;
			constexpr int32 BarrelSound = 0x4d;
			constexpr int32 CrateSound = 0xb3;
			constexpr int32 BarrelPiece = 0x06;
			constexpr int32 CratePiece = 0x5d;
			const bool bBarrel = O.Animation == C.AnimationOf(AnimationSet::Pickups, Barrel);
			int32 Pieces = static_cast<int32>(C.Random() & 7) + 8;
			C.PlaySoundAt(O, bBarrel ? BarrelSound : CrateSound);
			for (; Pieces != 0; --Pieces)
			{
				if (const int32 Index = AddObject(C, O.X, O.Y, Thing::Splinter, 0); Index > 0)
				{
					const int32 Piece = static_cast<int32>(C.Random());
					C.Object(Index).Animation = C.AnimationOf(AnimationSet::Pickups, bBarrel ? BarrelPiece + (Piece & 3) : CratePiece + (Piece & 1));
				}
			}
		}

		void SpillGems(FStepContext& C, const FObject& O)
		{
			constexpr std::array<uint8, 4> Kinds{Thing::RedGem, Thing::GreenGem, Thing::BlueGem, Thing::PurpleGem};
			constexpr std::array<uint8, 8> Any{Thing::RedGem, Thing::GreenGem, Thing::BlueGem, Thing::PurpleGem,
				Thing::RedSquareGem, Thing::RedSquareGem, Thing::GreenSquareGem, Thing::BlueSquareGem};
			std::array<int32, 4> Asked{};
			int32 Count = 0;
			for (std::size_t Kind = 0; Kind < Asked.size(); ++Kind)
			{
				Asked[Kind] = AtHome(C, O, static_cast<int32>(Kind) * 4, 4);
				Count += Asked[Kind];
			}
			if (Count == 0)
			{
				for (Count = static_cast<int32>(C.Random() & 3) + 4; Count != 0; --Count)
				{
					SpillOut(C, O, Any[C.Random() & 7]);
				}
				return;
			}
			for (std::size_t Kind = 0; Kind < Asked.size(); ++Kind)
			{
				for (int32 Left = Asked[Kind]; Left > 0; --Left)
				{
					SpillOut(C, O, Kinds[Kind]);
				}
			}
		}

		/** Ammunition for a weapon the first player has shots for, or for the bouncer. */
		void SpillAmmo(FStepContext& C, const FObject& O)
		{
			constexpr std::array<uint8, 6> Ammo{0, Thing::BouncerAmmo, Thing::IceAmmo, Thing::SeekerAmmo, Thing::RocketAmmo, Thing::FlameAmmo};
			const auto& Owned = C.Player(0).Ammo;
			for (int32 Count = static_cast<int32>(C.Random() & 3) + 5; Count != 0; --Count)
			{
				std::size_t Weapon = 1;
				bool bOwnsAny = false;
				for (std::size_t Each = 1; Each < Ammo.size(); ++Each)
				{
					bOwnsAny |= Owned[Each] > 0;
				}
				if (bOwnsAny)
				{
					do
					{
						Weapon = (C.Random() & 0x3fff) % 5 + 1;
					} while (Owned[Weapon] < 1);
				}
				SpillOut(C, O, Ammo[Weapon]);
			}
		}

		void BreakOpen(FStepContext& C, int32 Index)
		{
			constexpr int32 HardDifficulty = 2;
			FObject& O = C.Object(Index);
			BreakBoards(C, O);
			switch (static_cast<EContent>(O.Own[1]))
			{
			case EContent::Gems:
				SpillGems(C, O);
				break;
			case EContent::Ammo:
				SpillAmmo(C, O);
				break;
			case EContent::Carrot:
				AddAbove(C, O, Thing::Carrot);
				break;
			case EContent::Life:
				if (const int32 Life = AddAbove(C, O, Thing::ExtraLife); Life > 0)
				{
					C.Object(Life).Light = 1;
				}
				break;
			case EContent::Bomb:
				AddObject(C, O.X, O.Y, Thing::Bomb, 0);
				break;
			case EContent::Trigger:
				C.S.Triggers[static_cast<std::size_t>(AtHome(C, O, 0, 5))] = true;
				break;
			default:
				break;
			}
			const bool bMayHoldMore = O.Number == Thing::AmmoCrate || O.Number == Thing::CarrotCrate || O.Number == Thing::LifeCrate ||
				O.Number == Thing::BombCrate || O.Number == Thing::SpringCrate;
			if (const int32 More = bMayHoldMore ? AtHome(C, O, 0, 8) : 0; More != 0)
			{
				const int32 Count = AtHome(C, O, 8, 4);
				if (AtHome(C, O, 0x0c, 1) != 0 && (C.Random() & 3) == 3 && C.World.Difficulty == HardDifficulty)
				{
					AddAbove(C, O, Thing::Bee);
				}
				for (int32 Left = Count; Left > 0; --Left)
				{
					AddAbove(C, O, static_cast<uint8>(More));
				}
			}
			if (O.Number != Thing::SpringCrate)
			{
				O.State = ObjectState::Defeated;
				O.Class = ObjectClass::Broken;
				C.Show(Index);
				LetGo(C, Index);
				return;
			}
			LetGo(C, Index);
			DeleteObject(C, Index);
			if (const int32 Spring = AddObject(C, O.X, O.Y, Thing::GreenSpring, 0); Spring > 0)
			{
				C.Object(Spring).Class |= ObjectClass::NeverSleeps;
			}
		}
	}

	void StepCrate(FStepContext& C, int32 Index)
	{
		constexpr int32 GreenSpring = 5;
		FObject& O = C.Object(Index);
		switch (O.State)
		{
		case ObjectState::Starts:
			if (O.Number == Thing::SpringCrate && C.World.PlayerCount > 1)
			{
				// Where several play there is only the spring.
				O.Number = Thing::GreenSpring;
				O.Class = ObjectClass::Target;
				O.SpeedY = -0x180000;
				O.Behaviour = EBehaviour::Spring;
				O.Traits = ObjectTrait::Untouched | ObjectTrait::Blastproof;
				O.Animation = C.AnimationOf(AnimationSet::Spring, GreenSpring);
				break;
			}
			PutOnGround(C, Index);
			O.State = ObjectState::Walks;
			break;
		case ObjectState::Defeated:
			Defeat(C, Index);
			LetGo(C, Index);
			break;
		case ObjectState::FallsAsleep:
			PutToSleep(C, Index);
			LetGo(C, Index);
			break;
		case BreaksOpen:
			BreakOpen(C, Index);
			break;
		case FallsDown:
			FallToPush(C, Index);
			break;
		case ObjectState::Frozen:
			ThawToPush(O);
			[[fallthrough]];
		case ObjectState::Walks:
			StandToPush(C, Index);
			break;
		default:
			break;
		}
	}

	void StepSuperRedGem(FStepContext& C, int32 Index)
	{
		constexpr int32 BreakingSound = 0x69;
		constexpr uint8 IsBroken = 0x11;
		FObject& O = C.Object(Index);
		switch (O.State)
		{
		case ObjectState::Starts:
			O.State = ObjectState::Walks;
			break;
		case ObjectState::Walks:
			AnimateEachEighth(C, O);
			C.Show(Index);
			break;
		case ObjectState::Defeated:
			Defeat(C, Index);
			break;
		case ObjectState::FallsAsleep:
			PutToSleep(C, Index);
			break;
		case BreaksOpen:
			C.PlaySoundAt(O, BreakingSound);
			for (int32 Left = static_cast<int32>(C.Random() & 7) + 5; Left != 0; --Left)
			{
				const int32 Up = static_cast<int32>(C.Random() & 0x7fff) * 0x10;
				const int32 Aside = (static_cast<int32>(C.Random() & 0x7fff) - 0x3fff) * 0x10;
				if (const int32 Gem = AddObject(C, O.X + Aside, O.Y - Up, Thing::ThrownPickup, 0); Gem > 0)
				{
					FObject& Out = C.Object(Gem);
					Out.SpeedX = (static_cast<int32>(C.Random() & 0x7fff) - 0x3fff) * 0x20;
					Out.SpeedY = static_cast<int32>(C.Random() & 0x7fff) * -0x10;
					if (C.World.Mode == EGameMode::TreasureHunt)
					{
						Out.Behaviour = EBehaviour::LooseDiamond;
					}
					Out.Class = ObjectClass::PickupSoon;
					Out.Own[4] = LiesFor;
				}
			}
			O.Class = ObjectClass::Broken;
			if (C.World.Mode != EGameMode::Single)
			{
				O.State = IsBroken;
			}
			else
			{
				DeleteObject(C, Index);
			}
			break;
		case IsBroken:
			O.Class = ObjectClass::Broken;
			break;
		case FallsDown:
			FallToPush(C, Index);
			break;
		case ObjectState::Frozen:
			Thaw(O);
			C.Show(Index);
			break;
		default:
			break;
		}
	}

	namespace
	{
		/** In the ice it slides on where it was pushed to last. */
		void SlideFrozen(FStepContext& C, int32 Index)
		{
			FObject& O = C.Object(Index);
			if (const int32 Pushers = FindPushers(C, Index); Pushers == -1 || Pushers == 1)
			{
				PushedTo(O) = Pushers;
			}
			O.SpeedX = PushedTo(O) == 0 ? 0 : Push(C, Index, PushedTo(O));
		}

		void SlideOnGround(FStepContext& C, int32 Index)
		{
			const int32 Pushers = FindPushers(C, Index);
			C.Object(Index).SpeedX = Pushers == -1 || Pushers == 1 ? Push(C, Index, Pushers) : 0;
		}

		void MeltPushed(FObject& O)
		{
			if (O.Frozen == 0)
			{
				PushedTo(O) = 0;
				O.State = O.StateBefore;
			}
		}
	}

	void StepAmmoCrate(FStepContext& C, int32 Index)
	{
		constexpr int32 Shots = 5;
		constexpr int32 Pieces = 8;
		constexpr int32 FirstPiece = 0x4e;
		FObject& O = C.Object(Index);
		switch (O.State)
		{
		case ObjectState::Starts:
			PutOnGround(C, Index);
			O.State = ObjectState::Walks;
			break;
		case ObjectState::Walks:
			C.Show(Index);
			SlideOnGround(C, Index);
			break;
		case ObjectState::Defeated:
			Defeat(C, Index);
			LetGo(C, Index);
			break;
		case ObjectState::FallsAsleep:
			PutToSleep(C, Index);
			LetGo(C, Index);
			break;
		case BreaksOpen:
			if (const int32 Held = O.Own[4]; Held != 0)
			{
				for (int32 Left = Shots; Left != 0; --Left)
				{
					SpillOut(C, O, static_cast<uint8>(Held));
				}
			}
			for (int32 Left = Pieces; Left != 0; --Left)
			{
				if (const int32 Piece = AddObject(C, O.X, O.Y, Thing::Splinter, 0); Piece > 0)
				{
					C.Object(Piece).Animation = C.AnimationOf(AnimationSet::Ammo, FirstPiece + static_cast<int32>(C.Random() & 1));
				}
			}
			O.State = ObjectState::Defeated;
			O.Class = ObjectClass::Broken;
			LetGo(C, Index);
			break;
		case FallsDown:
			FallToPush(C, Index);
			break;
		case ObjectState::Frozen:
			if (O.Frozen != 0)
			{
				--O.Frozen;
			}
			C.Show(Index);
			SlideFrozen(C, Index);
			MeltPushed(O);
			break;
		default:
			break;
		}
	}

	void StepBigRock(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		switch (O.State)
		{
		case ObjectState::Starts:
			PutOnGround(C, Index);
			O.State = ObjectState::Walks;
			break;
		case ObjectState::Walks:
		case BreaksOpen:
			SlideOnGround(C, Index);
			C.Show(Index);
			break;
		case ObjectState::Defeated:
			Defeat(C, Index);
			LetGo(C, Index);
			break;
		case ObjectState::FallsAsleep:
			PutToSleep(C, Index);
			LetGo(C, Index);
			break;
		case FallsDown:
			FallToPush(C, Index);
			break;
		case ObjectState::Frozen:
			if ((C.S.Steps & 3) == 0 && O.Frozen != 0)
			{
				--O.Frozen;
			}
			SlideFrozen(C, Index);
			MeltPushed(O);
			C.Show(Index);
			break;
		default:
			break;
		}
	}
}
