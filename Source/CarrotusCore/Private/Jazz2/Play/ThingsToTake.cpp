#include "Jazz2/Play/Objects.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		bool Moves(const FObject& O)
		{
			return O.SpeedX != 0 || O.SpeedY != 0;
		}

		/** Things that lie about look to the left and to the right by turns. */
		void LookByTile(FObject& O)
		{
			if (O.Direction == 0)
			{
				O.Direction = 1;
			}
			else if (((O.X ^ O.Y) & TileUnits) != 0)
			{
				O.Direction = -1;
			}
		}

		void LookAhead(FObject& O)
		{
			if (O.Direction == 0)
			{
				O.Direction = 1;
			}
			else if (O.SpeedX < 0)
			{
				O.Direction = -1;
			}
		}

		/** What was just thrown out can be taken after a while. */
		void Ripen(FObject& O)
		{
			if (O.Class == ObjectClass::PickupSoon)
			{
				int32& Left = O.Own[4];
				if (Left > 0)
				{
					--Left;
				}
				if (Left < 1)
				{
					O.Class = ObjectClass::Pickup;
				}
			}
		}

		/** After a warp has been paid the level's coins are gems. */
		void TurnToGem(FStepContext& C, FObject& O)
		{
			constexpr int32 GemAnimation = 0x23;
			constexpr int32 GlitterAnimation = 0x56;
			const bool bSilver = O.Number == Thing::SilverCoin;
			if (C.World.Mode != EGameMode::Single || C.S.WarpsPaid == 0 || (!bSilver && O.Number != Thing::GoldCoin))
			{
				return;
			}
			O.Number = bSilver ? Thing::RedGem : Thing::GreenGem;
			O.Animation = C.AnimationOf(AnimationSet::Pickups, GemAnimation);
			O.LastAnimation = C.AnimationOf(AnimationSet::Pickups, GlitterAnimation);
			O.Own[2] = bSilver ? 1 : 2;
			O.Points = bSilver ? 100 : 500;
		}

		/** Ammunition looks as the first player's weapon shoots. */
		void ShowAsPoweredUp(FStepContext& C, FObject& O)
		{
			constexpr std::array<int32, WeaponCount> Plain{0, 0x19, 0x1d, 0x22, 0x31, 0x39, 0, 0x3e, 0x44, 0};
			const auto Weapon = static_cast<std::size_t>(O.Own[5]);
			if (Weapon < Plain.size() && Plain[Weapon] != 0)
			{
				O.Animation = C.AnimationOf(AnimationSet::Ammo, Plain[Weapon] - (C.Player(0).PowerUp[Weapon] != 0 ? 1 : 0));
			}
		}
	}

	void StepPickup(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		TurnToGem(C, O);
		switch (O.State)
		{
		case ObjectState::Starts:
			if (Moves(O))
			{
				O.State = ObjectState::Thrown;
				LookAhead(O);
			}
			else
			{
				O.State = ObjectState::Hovers;
				LookByTile(O);
			}
			break;
		case ObjectState::Defeated:
		case ObjectState::Bursts:
			Defeat(C, Index);
			break;
		case ObjectState::FallsAsleep:
			PutToSleep(C, Index);
			break;
		case ObjectState::Hovers:
			Hover(C, Index);
			if (Moves(O))
			{
				O.State = ObjectState::Thrown;
			}
			break;
		case ObjectState::Thrown:
			Tumble(C, Index);
			break;
		case ObjectState::Frozen:
			Thaw(O);
			C.Show(Index);
			break;
		default:
			break;
		}
		ShowAsPoweredUp(C, O);
		Ripen(O);
	}

	void StepHoveringPickup(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		switch (O.State)
		{
		case ObjectState::Starts:
			O.State = ObjectState::Hovers;
			O.Direction = 1;
			break;
		case ObjectState::Defeated:
			Defeat(C, Index);
			break;
		case ObjectState::FallsAsleep:
			PutToSleep(C, Index);
			break;
		case ObjectState::Hovers:
		case ObjectState::Thrown:
			Hover(C, Index);
			break;
		case ObjectState::Frozen:
			Thaw(O);
			C.Show(Index);
			break;
		default:
			break;
		}
	}

	void StepThrownPickup(FStepContext& C, int32 Index)
	{
		constexpr int32 BlinksFor = 210;
		FObject& O = C.Object(Index);
		switch (O.State)
		{
		case ObjectState::Starts:
			if (Moves(O))
			{
				O.State = ObjectState::Thrown;
			}
			else
			{
				O.State = ObjectState::Hovers;
				LookByTile(O);
			}
			break;
		case ObjectState::Defeated:
			Defeat(C, Index);
			break;
		case ObjectState::FallsAsleep:
			PutToSleep(C, Index);
			break;
		case ObjectState::Hovers:
			--O.Counter;
			if (O.Counter >= BlinksFor || (C.S.Steps & 1) == 0)
			{
				Hover(C, Index);
			}
			if (O.Counter < 1)
			{
				DeleteObject(C, Index);
				return;
			}
			if (Moves(O))
			{
				O.State = ObjectState::Thrown;
			}
			break;
		case ObjectState::Thrown:
			Tumble(C, Index);
			if (O.SpeedY == 0)
			{
				O.State = ObjectState::Hovers;
			}
			break;
		case ObjectState::Frozen:
			Thaw(O);
			C.Show(Index);
			break;
		default:
			break;
		}
		Ripen(O);
	}

	void StepLooseDiamond(FStepContext& C, int32 Index)
	{
		constexpr int32 Fastest = 15 * Pixel;
		FObject& O = C.Object(Index);
		if (O.State == ObjectState::Frozen)
		{
			O.Frozen = 0;
			O.State = O.StateBefore;
		}
		if (O.State == ObjectState::Starts)
		{
			O.State = ObjectState::Thrown;
			LookAhead(O);
			O.SpeedX = std::clamp(O.SpeedX, -Fastest, Fastest);
			O.Own[4] = 17;
		}
		else if (O.State == ObjectState::Hovers)
		{
			Hover(C, Index);
			if (Moves(O))
			{
				O.State = ObjectState::Thrown;
			}
		}
		else
		{
			Tumble(C, Index);
		}
		Ripen(O);
	}
}
