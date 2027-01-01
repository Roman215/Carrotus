#include "Jazz1/Play/Player.h"

#include "Jazz1/Play/Annex.h"
#include "Jazz1/Play/Contacts.h"
#include "Jazz1/Play/Guest.h"
#include "Jazz1/Play/Objects.h"
#include "Jazz1/Play/Shots.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int32 Feet = 0x1f;

		/** Where broader guests are stopped Jazz may get by, for it takes more than a corner to stop him, or he falls where they bridge a gap. */
		bool SlipsBy(const FPlayContext& C)
		{
			constexpr int32 FarDown = 0x20;
			constexpr int32 Cell = 4;
			const FPlayer& Player = C.S.Player;
			if (!C.Guest->IsStopped())
			{
				return false;
			}
			if (Player.bCanFall || (C.S.KeysDown & PlayKey::Jump) == 0)
			{
				const int32 Front = Player.Column + ((C.S.KeysDown & PlayKey::Right) != 0 ? 8 : 0);
				if (C.IsFree(Player.Y + 6, Front) || C.IsFree(Player.Y + 0x12, Front))
				{
					return true;
				}
			}
			if (Player.bOnPlatform || Player.bOnBridge)
			{
				return false;
			}
			for (int32 Down = 0; Down <= FarDown; Down += Cell)
			{
				if (!C.IsFree(Player.Y + Feet + Down, Player.Column + 3) || !C.IsFree(Player.Y + Feet + Down, Player.Column + 5))
				{
					return false;
				}
			}
			return true;
		}

		/** The first game moves whoever plays: by its own style, in one of its guises, in a tube, through a floor, at the end of a life, and where the guest does not fit or get by. */
		bool IsLed(const FPlayContext& C)
		{
			const FPlayer& Player = C.S.Player;
			const bool bLifeEnds = (Player.Dying != 0 && !Player.bThrown) || Player.RespawnWait > 0;
			const bool bInTube = Player.bPushed && Player.PushTakesOver != 0;
			if (!C.GuestMoves() || bLifeEnds)
			{
				return true;
			}
			return !C.Guest->IsHeld() && (bInTube || Player.DropTime != 0 || !C.Guest->Fits(C.S) || SlipsBy(C));
		}

		FHit HitOn(const FPlayContext& C, const FObject& Object, FPoint Place, bool bToRight)
		{
			FHit Hit;
			Hit.EffectAnimation = C.ShotKind(Object.Behaviour).HitAnimation;
			Hit.EffectY = Place.Y;
			Hit.EffectColumn = Place.X;
			Hit.SoundColumn = Place.X;
			Hit.PieceSpeedX = bToRight ? 1 : -1;
			return Hit;
		}

		class FTargets final : public IGuestTargets
		{
		public:
			explicit FTargets(FPlayContext& InC) : C(InC) {}

			int32 FirstIn(const Carrotus::FBox& Box) const override
			{
				const FBox Cells{static_cast<int16>(Box.X >> 2), static_cast<int16>(Box.Y), static_cast<int16>((Box.X + Box.Width + PixelsPerColumn - 1) >> 2),
					static_cast<int16>(Box.Y + Box.Height)};
				for (int32 Index = 0; Index < ObjectCount; ++Index)
				{
					if (CanHit(C, Cells, static_cast<std::size_t>(Index)))
					{
						return Index;
					}
				}
				return -1;
			}

			int32 Count() const override { return ObjectCount; }

			std::optional<FPoint> MiddleOf(int32 Index) const override
			{
				const auto Place = static_cast<std::size_t>(Index);
				const FObject& Object = C.S.Objects[Place];
				return C.S.ObjectUsed[Place] != 0 && Object.Health >= 1 ? Jazz1::MiddleOf(C, Object) : std::nullopt;
			}

			bool IsFoe(int32 Index) const override
			{
				const FObject& Object = C.S.Objects[static_cast<std::size_t>(Index)];
				const bool bIsPartOfLevel = Object.Behaviour == ObjectBehaviour::BreakingBlock || Object.Behaviour == ObjectBehaviour::Scenery;
				return !bIsPartOfLevel && (Object.Kind == ObjectKind::Enemy || Object.Kind == ObjectKind::Boss);
			}

			bool Freeze(int32 Index, uint8 Steps) override
			{
				const auto Place = static_cast<std::size_t>(Index);
				const bool bCan = CanFreeze(C.S.Objects[Place]);
				C.S.ObjectFrozen[Place] = bCan ? Steps : uint8{0};
				return bCan;
			}

			void Hurt(int32 Index, int32 Strength, FPoint Place, bool bToRight) override
			{
				Place.X = static_cast<int16>(Place.X / PixelsPerColumn);
				HurtObject(C, Index, Strength, HitOn(C, C.S.Objects[static_cast<std::size_t>(Index)], Place, bToRight));
			}

		private:
			FPlayContext& C;
		};
	}

	void LandOnBridge(FPlayContext& C, int32 YBefore)
	{
		FPlayer& Player = C.S.Player;
		for (const FBridge& Bridge : C.S.Bridges)
		{
			int32 X = Bridge.X;
			for (int32 Number = 1; Bridge.bUsed && Number <= Bridge.LastPlank; ++Number)
			{
				const int32 Lowest = Bridge.Planks[static_cast<std::size_t>(Number)].Y + Bridge.PlankHeight;
				if (Player.Column <= X && X < Player.Column + 8 && YBefore + Feet <= Lowest && Player.Y + Feet > Lowest)
				{
					Player.Y = static_cast<int16>(Lowest - Feet);
					return;
				}
				X += Bridge.PlankWidth;
			}
		}
	}

	void ShowGuestShots(FPlayContext& C)
	{
		if (C.Guest != nullptr && !C.ShowsGuest())
		{
			C.ShowGuest();
		}
	}

	void StepGuestShots(FPlayContext& C)
	{
		if (C.Guest != nullptr)
		{
			FTargets Targets(C);
			C.Guest->Shoot(Targets);
			if (C.Annex != nullptr)
			{
				C.Annex->MeetGuestShots(C);
			}
		}
	}

	void StepAnnexShots(FPlayContext& C)
	{
		if (C.Annex != nullptr)
		{
			FTargets Targets(C);
			C.Annex->Shoot(Targets);
		}
	}

	void BreakIce(FPlayContext& C, const FObject& Object, bool bByBlow)
	{
		const std::optional<FPoint> Middle = MiddleOf(C, Object);
		if (C.Guest != nullptr && Middle)
		{
			C.Guest->BreakIce(*Middle, bByBlow);
		}
	}

	void StepGuest(FPlayContext& C, bool bSteered)
	{
		constexpr int16 Bottom = 0x7df;
		constexpr uint8 Falls = 0x3c;
		FPlayer& Player = C.S.Player;
		if (IsLed(C))
		{
			if (bSteered)
			{
				SteerPlayer(C);
			}
			MovePlayer(C);
			C.Guest->Follow(C.World, C.S);
		}
		else
		{
			if (bSteered)
			{
				SteerGuest(C);
			}
			const int32 YBefore = Player.Y;
			C.Guest->Move(C.World, C.S);
			LandOnBridge(C, YBefore);
			if (Player.Y > Bottom && Player.Dying == 0)
			{
				Player.Dying = Falls;
				Player.DeathFrame = 0;
			}
		}
		C.Out.Blast = std::max(C.Out.Blast, C.Guest->Blast());
		if (Player.bFiredNow && C.ShowsGuest() && !C.FiresForGuest())
		{
			FireWeapon(C);
		}
	}

	bool MeetGuest(FPlayContext& C, int32 Index)
	{
		constexpr int32 Blow = 4;
		FObject& Object = C.S.Objects[static_cast<std::size_t>(Index)];
		const bool bBlock = Object.Behaviour == ObjectBehaviour::BreakingBlock;
		uint8& Frozen = C.S.ObjectFrozen[static_cast<std::size_t>(Index)];
		if (Frozen != 0 && !C.ShowsGuest())
		{
			return true;
		}
		if (!C.ShowsGuest() || Object.Health < 1 || (!bBlock && Object.Kind != ObjectKind::Enemy && Object.Kind != ObjectKind::Boss))
		{
			return false;
		}
		switch (C.Guest->Touch(Index, Frozen != 0))
		{
		case EGuestTouch::Hurts:
			return false;
		case EGuestTouch::Passes:
			return true;
		case EGuestTouch::Strikes:
			break;
		}
		if (Frozen != 0)
		{
			Frozen = 0;
			BreakIce(C, Object, true);
		}
		HurtObject(C, Index, Blow, HitOn(C, Object, {Object.X, Object.Y}, C.S.Player.bFacesRight));
		C.Guest->EndStrike(bBlock && Object.Health < 1);
		return true;
	}
}
