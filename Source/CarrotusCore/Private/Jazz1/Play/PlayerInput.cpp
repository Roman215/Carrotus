#include "Jazz1/Play/Player.h"

#include "Jazz1/Play/Contacts.h"
#include "Jazz1/Play/Guest.h"
#include "Jazz1/Play/LevelEnd.h"
#include "Jazz1/Play/Shots.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		bool IsDown(const FPlayContext& C, uint32 Key)
		{
			return (C.S.KeysDown & Key) != 0;
		}

		/** A key that has done its work counts as let go until it is pressed anew. */
		bool UseUp(FPlayContext& C, uint32 Key)
		{
			const bool bDown = IsDown(C, Key);
			C.S.KeysDown &= ~Key;
			return bDown;
		}

		void ReadStick(FPlayContext& C)
		{
			FPlayState& S = C.S;
			if ((S.Step & 3) != 1)
			{
				return;
			}
			S.Stick = {};
			if (S.DemoPlace < 0 || S.DemoPlace >= static_cast<int32>(C.World.Demo.size()))
			{
				return;
			}
			constexpr uint8 FireBit = 0x10;
			constexpr uint8 WeaponBit = 0x20;
			constexpr uint8 JumpBit = 0x40;
			constexpr uint8 LastByte = 0x80;
			const uint8 Recorded = C.World.Demo[static_cast<std::size_t>(S.DemoPlace++)];
			S.Stick.X = static_cast<int16>((Recorded & 3) - 1);
			S.Stick.Y = static_cast<int16>((Recorded >> 2 & 3) - 1);
			S.Stick.bFire = (Recorded & FireBit) != 0;
			S.Stick.bWeapon = (Recorded & WeaponBit) != 0;
			S.Stick.bJump = (Recorded & JumpBit) != 0;
			if ((Recorded & LastByte) != 0)
			{
				S.LeaveTime = 0x32;
				S.DemoPlace = -1;
				C.FadeTo(EFadeTo::Black, 0x0f);
				S.Player.Lives = 0;
			}
		}

		void SteerDown(FPlayContext& C)
		{
			FPlayer& Player = C.S.Player;
			const bool bOnBoard = Player.Flying == LastingEffect;
			if (!IsDown(C, PlayKey::Down) && C.S.Stick.Y != 1)
			{
				if (bOnBoard && !IsDown(C, PlayKey::Up) && C.S.Stick.Y != -1)
				{
					Player.SpeedY = 0;
				}
				return;
			}
			Player.IdleTime = 0;
			if (bOnBoard)
			{
				Player.SpeedY = Player.FastFeet == 0 ? 2 : 4;
				Player.LookTime = 0;
			}
			else if (!Player.bCanFall)
			{
				Player.SpeedY = 0;
				Player.bCrouches = true;
				++Player.LookTime;
			}
			else
			{
				++Player.SpeedY;
			}
		}

		void SteerUp(FPlayContext& C)
		{
			FPlayer& Player = C.S.Player;
			const bool bOnBoard = Player.Flying == LastingEffect;
			if (!IsDown(C, PlayKey::Up) && C.S.Stick.Y != -1)
			{
				if (bOnBoard && !IsDown(C, PlayKey::Down) && C.S.Stick.Y != 1)
				{
					Player.SpeedY = 0;
				}
				return;
			}
			Player.IdleTime = 0;
			if (bOnBoard)
			{
				if (Player.bCanRise)
				{
					Player.SpeedY = Player.FastFeet == 0 ? -2 : -4;
				}
				Player.LookTime = 0;
			}
			else if (Player.SpeedX == 0)
			{
				--Player.LookTime;
			}
		}

		void ChooseWeapon(FPlayContext& C)
		{
			constexpr std::array<uint8, PlayKey::WeaponKeys> WeaponOfKey{0, 1, 2, 3, 5};
			constexpr uint16 AlwaysLoaded = 999;
			FPlayer& Player = C.S.Player;
			for (std::size_t Key = 0; Key < WeaponOfKey.size(); ++Key)
			{
				if (UseUp(C, uint32{PlayKey::FirstWeapon} << Key))
				{
					Player.Weapon = WeaponOfKey[Key];
					if (Player.Weapon == 0)
					{
						Player.Ammo[0] = AlwaysLoaded;
					}
					return;
				}
			}
			for (int32 Key = 0; Key < LentWeapons; ++Key)
			{
				const auto Lent = static_cast<uint8>(FirstLentWeapon + Key);
				if (UseUp(C, PlayKey::FirstLentWeapon << Key) && C.HasShots(Lent))
				{
					Player.Weapon = Lent;
				}
			}
		}

		void LookAround(FPlayContext& C)
		{
			constexpr int16 LooksAfter = 0x3c;
			constexpr int16 Highest = -0x4a;
			constexpr int16 Lowest = 0x3c;
			FPlayer& Player = C.S.Player;
			if (Player.LookTime == 0)
			{
				return;
			}
			if (!IsDown(C, PlayKey::Down) && !IsDown(C, PlayKey::Up) && C.S.Stick.Y != 1 && C.S.Stick.Y != -1)
			{
				Player.LookOffset = 0;
				Player.LookTime = 0;
			}
			if (Player.LookTime < -LooksAfter)
			{
				Player.LookOffset = static_cast<int16>(Player.LookOffset - 2);
			}
			else if (Player.LookTime > LooksAfter)
			{
				Player.LookOffset = static_cast<int16>(Player.LookOffset + 2);
			}
			Player.LookOffset = std::clamp(Player.LookOffset, Highest, Lowest);
		}

		void BeginJump(FPlayContext& C, bool bOffGround)
		{
			FPlayer& Player = C.S.Player;
			Player.bJumpFromStick = C.S.Stick.bJump;
			Player.LookTime = 0;
			Player.LookOffset = 0;
			Player.JumpLeft = RiseOfJump(Player, bOffGround);
			Player.bJumping = true;
			Player.IdleTime = 0;
			Player.JumpLook = 8;
		}

		void JumpUp(FPlayContext& C)
		{
			FPlayer& Player = C.S.Player;
			BeginJump(C, true);
			if (Player.FastFeet != 0)
			{
				Player.JumpLook = 1;
			}
			else if (Magnitude(Player.SpeedX) >= 4)
			{
				Player.JumpLook = static_cast<int16>(C.Random(10));
			}
			if (static_cast<uint16>(C.S.Step - Player.JumpStep) > 7 && !C.GuestSays(EGuestWord::Leap))
			{
				C.PlaySound(C.World.Level.JumpSound);
			}
		}

		void Jump(FPlayContext& C)
		{
			FPlayer& Player = C.S.Player;
			const int16 WaterY = C.S.WaterY;
			const bool bKey = IsDown(C, PlayKey::Jump);
			const bool bStick = C.S.Stick.bJump;
			Player.bSwimJump = false;
			if (((bKey && Player.Flying == 0) || bStick) && Player.SpeedY >= 0 && WaterY > Player.Y && Player.bCanRise && !Player.bClearBelow)
			{
				JumpUp(C);
				Player.JumpStep = C.S.Step;
			}
			else if (WaterY < Player.Y - 10 && (bKey || bStick))
			{
				BeginJump(C, false);
				Player.JumpLeft = static_cast<int16>(Player.JumpLeft / 3);
				Player.bSwimJump = true;
				Player.JumpStep = C.S.Step;
			}
			else if (WaterY < Player.Y && Player.bCanRise && (bKey || bStick))
			{
				BeginJump(C, false);
				Player.JumpStep = C.S.Step;
			}

			const bool bHeld = Player.bJumpFromStick ? bStick : IsDown(C, PlayKey::Jump);
			if (Player.bJumping && !bHeld)
			{
				CutJump(C.Pace(), Player);
			}
		}

		void ChangeWeapon(FPlayContext& C)
		{
			FPlayer& Player = C.S.Player;
			if (!IsDown(C, PlayKey::NextWeapon) && !C.S.Stick.bWeapon)
			{
				if (!C.HasShots(Player.Weapon))
				{
					TakeLoadedWeapon(C);
				}
				return;
			}
			C.S.Stick.bWeapon = false;
			const uint8 Before = Player.Weapon;
			Player.Ammo[0] = 1;
			do
			{
				Player.Weapon = static_cast<uint8>((Player.Weapon + 1) % WeaponCount);
			} while (!C.HasShots(Player.Weapon));
			UseUp(C, PlayKey::NextWeapon);
			if (Player.Weapon == Before)
			{
				C.S.Panel.WeaponTurn = -1;
			}
			Player.IdleTime = 0;
		}
	}

	void FireBird(FPlayContext& C)
	{
		FPlayer& Player = C.S.Player;
		if (Player.Bird == 0 || !Player.bBirdSees || static_cast<uint16>(C.S.Step - Player.BirdStep) <= 0x10)
		{
			return;
		}
		Player.BirdStep = C.S.Step;
		const FAnimation& Looks = C.Animation(Player.bFacesRight ? C.World.Level.BirdRight : C.World.Level.BirdLeft);
		Fire(C, true, C.World.Level.BirdShotKind, Player.bFacesRight ? 1 : -1, Player.BirdY + Looks.MuzzleRow,
			Player.BirdColumn + Looks.MuzzleColumn, {.SeenAbove = C.ShowsGuest() ? GuestHeight::HeadAbove : 0});
	}

	namespace
	{
		constexpr uint8 BlastWeapon = 5;

		/** What strikes all there is in sight takes a press each, and so does what hurries the sums at a level's end. */
		bool TakesPress(const FPlayState& S)
		{
			return (S.Player.Weapon >= BlastWeapon && S.Player.Weapon < FirstLentWeapon) || S.End.Phase != EEndPhase::None;
		}

		/** For how many steps a held key waits for the next shot; nothing where it takes another press. */
		std::optional<int32> WaitToFire(const FPlayWorld& World, const FPlayState& S, const IGuest* Guest)
		{
			const FPlayer& Player = S.Player;
			const bool bGuests = Guest != nullptr && Guest->Fires(Player.Weapon);
			const std::optional<int32> Found = bGuests ? Guest->WaitToFire(Player) : Player.bRapidFire ? std::optional<int32>(Player.RapidFireWait) : std::nullopt;
			const std::optional<int32> Chosen = WaitOf(World.AutoFire);
			const bool bLikeTheirs = bGuests && World.AutoFire == EAutoFire::SecondGame;
			if (!Chosen || TakesPress(S) || bLikeTheirs)
			{
				return Found;
			}
			return Found ? std::min(*Found, *Chosen) : *Chosen;
		}

		/** From where Jazz's weapon ends to where a guest's does. */
		void FireOfGuest(FPlayContext& C, uint8 Kind, const FAnimation& Looks)
		{
			constexpr int32 Middle = 16;
			const FPlayer& Player = C.S.Player;
			const FPoint Gun = C.Guest->Gun();
			const int32 AheadOfJazz = Magnitude(static_cast<int16>(Looks.MuzzleColumn * PixelsPerColumn - Middle));
			const int32 Ahead = (std::max(Gun.X - AheadOfJazz, 0) + PixelsPerColumn - 1) / PixelsPerColumn;
			Fire(C, true, Kind, Player.bFacesRight ? 1 : -1, Looks.MuzzleRow + Player.Y, Looks.MuzzleColumn + Player.Column,
				{.Ahead = Ahead, .Above = std::max(Looks.MuzzleRow - Gun.Y, 0)});
		}
	}

	bool FiresWhileHeld(const FPlayWorld& World, const FPlayState& State, const IGuest* Guest)
	{
		return !TakesPress(State) && WaitToFire(World, State, Guest).has_value();
	}

	uint8 AnimationToFire(const FPlayer& Player)
	{
		const bool bLow = Player.bCrouches && Player.SpeedX == 0;
		return Player.Animations[Player.bFacesRight ? (bLow ? PlayerMove::CrouchRight : PlayerMove::FireRight)
													: (bLow ? PlayerMove::CrouchLeft : PlayerMove::FireLeft)];
	}

	void FireWeapon(FPlayContext& C)
	{
		constexpr uint8 FourthWeapon = 4;
		constexpr uint8 ChargeWeapon = 6;
		FPlayer& Player = C.S.Player;
		const uint8 Weapon = Player.Weapon;
		if (Weapon != 0 && !C.IsEndless(Weapon))
		{
			--Player.Ammo[Weapon];
		}
		if (Weapon >= BlastWeapon)
		{
			if (Weapon != ChargeWeapon)
			{
				BlowUpAll(C);
			}
			TakeLoadedWeapon(C);
			return;
		}
		const FAnimation& Looks = C.Animation(AnimationToFire(Player));
		const uint8 Kind = Weapon == FourthWeapon ? C.World.Level.FourthWeaponShotKind : Weapon;
		if (C.ShowsGuest())
		{
			FireOfGuest(C, Kind, Looks);
			return;
		}
		Fire(C, true, Kind, Player.bFacesRight ? 1 : -1, Looks.MuzzleRow + Player.Y, Looks.MuzzleColumn + Player.Column);
	}

	void TakeLoadedWeapon(FPlayContext& C)
	{
		uint8 Weapon = 4;
		while (Weapon != 0 && !C.HasShots(Weapon))
		{
			--Weapon;
		}
		C.S.Player.Weapon = Weapon;
	}

	void FirePlayer(FPlayContext& C)
	{
		constexpr int16 LooksAtSums = 0x8c;
		FPlayState& S = C.S;
		FPlayer& Player = S.Player;
		FireBird(C);
		if ((!IsDown(C, PlayKey::Fire) && !S.Stick.bFire) || Player.Dying != 0)
		{
			Player.bFiring = false;
			return;
		}
		Player.WallTime = 0;
		if (const std::optional<int32> Wait = WaitToFire(C.World, S, C.Guest))
		{
			const int32 Since = S.Step - Player.FireStep;
			if (Since > *Wait || Since < -*Wait)
			{
				Player.bFiring = false;
			}
		}
		if (Player.bFiring)
		{
			return;
		}
		Player.bFiring = true;
		if (S.End.Phase == EEndPhase::Counting && S.End.Time > LooksAtSums)
		{
			FinishLevelEnd(C);
		}
		Player.IdleTime = 0;
		Player.FireStep = S.Step;
		Player.bFiredNow = true;
		Player.Frame = 0;
		if (!C.ShowsGuest() && !C.FiresForGuest())
		{
			FireWeapon(C);
		}
	}

	void SteerGuest(FPlayContext& C)
	{
		FPlayer& Player = C.S.Player;
		Player.IdleTime = 0;
		Player.WallTime = 0;
		if (IsDown(C, PlayKey::Down) && !Player.bCanFall)
		{
			Player.bCrouches = true;
			++Player.LookTime;
		}
		else if (IsDown(C, PlayKey::Up) && Player.SpeedX == 0)
		{
			--Player.LookTime;
		}
		if (Player.SpeedY < 0 || Player.Flying == LastingEffect)
		{
			Player.LookTime = 0;
			Player.LookOffset = 0;
		}
		ChooseWeapon(C);
		LookAround(C);
		ChangeWeapon(C);
		FirePlayer(C);
	}

	void SteerPlayer(FPlayContext& C)
	{
		FPlayer& Player = C.S.Player;
		ReadStick(C);
		SteerDown(C);
		const bool bLeft = IsDown(C, PlayKey::Left);
		const bool bRight = IsDown(C, PlayKey::Right);
		if (!bLeft && !bRight && C.S.Stick.X == 0)
		{
			Player.WallTime = 0;
		}
		SteerSide(C.Pace(), Player, -1, (bLeft && !bRight) || C.S.Stick.X == -1);
		SteerSide(C.Pace(), Player, 1, (bRight && !bLeft) || C.S.Stick.X == 1);
		ChooseWeapon(C);
		SteerUp(C);
		LookAround(C);
		Jump(C);
		ChangeWeapon(C);
		FirePlayer(C);
	}
}
