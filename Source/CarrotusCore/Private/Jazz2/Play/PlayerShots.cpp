#include "Jazz2/Play/FirstArms.h"
#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/Players.h"

#include <algorithm>
#include <array>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** Weapons from here on up are the shields' shots. */
		constexpr int32 FirstShieldShot = 10;
		constexpr int32 FastDive = 0x20000;

		/** The objects shots are, by weapon; those of 1 to 8 have their powered likes 8 further on. */
		namespace ShotNumber
		{
			constexpr int32 PoweredBy = 8;
			constexpr std::array<int32, 9> Plain{Thing::Blaster, Thing::Bouncer, Thing::Ice, Thing::Seeker, 0, Thing::Flame, 0, 0, Thing::Electro};
			constexpr std::array<int32, 4> Shield{Thing::FireBall, Thing::WaterBall, Thing::PlasmaBall, Thing::LaserBeam};
		}

		/** Swimming fast up or down sends a shot along: which way, or 0. */
		int32 DiveOf(const FPlayer& P)
		{
			return !P.bUnderWater ? 0 : P.SpeedY < -FastDive ? -1 : P.SpeedY > FastDive ? 1 : 0;
		}

		void SendOff(FStepContext& C, const FPlayer& P, int32 Index)
		{
			if (Index <= 0 || Index >= C.ObjectLimit())
			{
				return;
			}
			FObject& Shot = C.Object(Index);
			if (const int32 Dive = DiveOf(P); Dive != 0)
			{
				Shot.SpeedY = Dive * (FastDive + Shot.SpeedX);
			}
			if (P.Aim == AimsUp && Shot.Own[1] != 0)
			{
				Shot.AccelerationY = -Shot.AccelerationX;
				Shot.SpeedY = -Shot.SpeedX;
				Shot.Animation = static_cast<uint16>(Shot.Own[1]);
				Shot.SpeedX = 0;
				Shot.AccelerationX = 0;
				Shot.Direction = 0;
				Shot.Range = static_cast<uint8>(Shot.Range * 2 / 3);
			}
			else
			{
				Shot.Direction = P.Direction;
				Shot.SpeedX *= P.Direction;
				Shot.AccelerationX *= P.Direction;
				Shot.Own[9] = std::clamp(P.SpeedX, -0x80000, 0x80000);
				Shot.Own[10] = 0;
			}
		}

		/** One rocket of a volley, which spread out by Aside. */
		void AddRocket(FStepContext& C, int32 X, int32 Y, int32 Player, int32 Number, int32 Aside)
		{
			const FPlayer& P = C.Player(Player);
			const int32 Index = AddObject(C, X, Y, Number, MakerOf(Player));
			if (Index <= 0)
			{
				return;
			}
			FObject& Shot = C.Object(Index);
			const bool bPowered = Number == Thing::PoweredRocket;
			if (P.Aim == AimsUp)
			{
				Shot.Animation = C.AnimationOf(AnimationSet::Ammo, bPowered ? 0x33 : 0x35);
				Shot.SpeedY = -Shot.SpeedX;
				Shot.AccelerationY = -Shot.AccelerationX;
				Shot.SpeedX = Aside;
				Shot.AccelerationX = 0;
				if (Aside == 0)
				{
					Shot.Direction = 0;
				}
				return;
			}
			Shot.Animation = C.AnimationOf(AnimationSet::Ammo, bPowered ? 0x32 : 0x2d);
			Shot.Direction = P.Direction;
			Shot.SpeedX = P.Direction * Shot.SpeedX + P.SpeedX;
			Shot.AccelerationX *= P.Direction;
			Shot.SpeedY = Aside;
			if (const int32 Dive = DiveOf(P); Dive != 0)
			{
				Shot.SpeedY += Dive * (FastDive + Shot.SpeedX);
			}
		}

		/**
		 * The angle of the last is what comes back: the original takes it for the number of an object and sends that one off
		 * instead, so that spraying to the left turns round whatever stands among the first sixteen.
		 */
		int32 AddPeppers(FStepContext& C, int32 X, int32 Y, int32 Player)
		{
			constexpr int32 AtOnce = 2;
			constexpr int32 Turn = 0x40;
			constexpr int32 ToLeft = 0;
			constexpr int32 Upwards = 0x100;
			constexpr int32 ToRight = 0x200;
			FPlayer& P = C.Player(Player);
			int32 Wanted = Upwards;
			if (P.Aim != AimsUp)
			{
				Wanted = P.Direction == 1 ? ToRight : ToLeft;
				if (Wanted == ToRight ? P.PepperAngle < 0x80 : P.PepperAngle > 0x180)
				{
					P.PepperAngle = Wanted;
				}
			}
			P.PepperAngle += P.PepperAngle > Wanted ? -Turn : P.PepperAngle < Wanted ? Turn : 0;
			int32 Angle = 0;
			for (int32 Each = 0; Each < AtOnce; ++Each)
			{
				Angle = 0;
				const int32 Index = AddObject(C, X, Y, Thing::Bare, MakerOf(Player));
				if (Index <= 0)
				{
					continue;
				}
				FObject& Shot = C.Object(Index);
				Shot.Behaviour = EBehaviour::Pepper;
				Shot.Class = ObjectClass::Shot;
				Shot.Damage() = 1;
				Angle = static_cast<int32>(C.Random() & 0x1f) - 0x0f + P.PepperAngle;
				const int32 Speed = -0xc1 - static_cast<int32>(C.Random() & 0x7f);
				Shot.SpeedX = Cosine(Angle) * Speed / 64 + P.SpeedX;
				Shot.SpeedY = Sine(Angle) * Speed / 64;
			}
			return C.World.Fixes.bPepperAlone ? 0 : Angle;
		}

		int32 OneOf(FStepContext& C, std::span<const int32> Sounds)
		{
			return Sounds[(C.Random() & 0xff) % Sounds.size()];
		}

		void PlayShotSound(FStepContext& C, const FPlayer& P, int32 X, int32 Y)
		{
			constexpr std::array<int32, 3> Blaster{0x12, 0x10, 0x11};
			constexpr std::array<int32, 6> Bouncer{0x18, 0x13, 0x14, 0x15, 0x16, 0x17};
			constexpr std::array<int32, 6> BouncerPowered{2, 3, 4, 5, 6, 7};
			constexpr std::array<int32, 3> Ice{0x1b, 0x1c, 0x1d};
			constexpr std::array<int32, 4> IcePowered{0x1e, 0x1f, 0x20, 0x21};
			constexpr int32 UsualRate = 0x5622;
			constexpr int32 LowRate = 0x2b11;
			const bool bPowered = P.PowerUp[static_cast<std::size_t>(P.Weapon)] != 0;
			const bool bJazz = IsJazz(P.Character);
			int32 Sound = -1;
			int32 Rate = 0;
			switch (P.Weapon == 0 && P.ShieldTime > 0 ? P.Shield + FirstShieldShot - 1 : P.Weapon)
			{
			case 0:
				if (!bPowered)
				{
					Sound = bJazz ? 0x19 : OneOf(C, Blaster);
					Rate = UsualRate;
				}
				else if (P.Character == Character::Spaz)
				{
					Sound = (C.Random() & 1) != 0 ? 0x0f : 0x12;
				}
				else
				{
					Sound = 0x0f;
					Rate = UsualRate;
				}
				break;
			case 1:
				Sound = bPowered ? OneOf(C, BouncerPowered) : OneOf(C, Bouncer);
				Rate = bJazz ? LowRate : UsualRate;
				break;
			case 2:
				Sound = bPowered ? OneOf(C, IcePowered) : OneOf(C, Ice);
				break;
			case 3:
				Sound = 0x26;
				break;
			case 4:
				Sound = 0x25;
				break;
			case 7:
				Sound = 0x1a;
				break;
			case 8:
				Sound = 0x23 + static_cast<int32>(C.Random() & 1);
				break;
			case 10:
				Sound = (C.Random() & 1) != 0 ? 0x0d : 0x0e;
				Rate = 0x1f59;
				break;
			case 11:
				Sound = (C.Random() & 1) != 0 ? 0 : 1;
				break;
			case 12:
				Sound = 0x5d;
				break;
			case 13:
				Sound = 0x22;
				break;
			default:
				break;
			}
			if (Sound >= 0)
			{
				C.PlaySoundAt(X, Y, Sound, 0, Rate);
			}
		}
	}

	int32 AddShot(FStepContext& C, int32 X, int32 Y, int32 Player, int32 Weapon, bool bPowered)
	{
		const FPlayer& P = C.Player(Player);
		const int32 Maker = MakerOf(Player);
		const auto Slot = static_cast<std::size_t>(Weapon);
		int32 Index = 0;
		switch (Weapon)
		{
		case 2:
			if (!bPowered)
			{
				Index = AddObject(C, X, Y, ShotNumber::Plain[Slot], Maker);
				break;
			}
			if (const int32 First = AddObject(C, X, Y, Thing::PoweredIce, Maker); First > 0)
			{
				FObject& Shot = C.Object(First);
				Shot.Own[2] = 0;
				Shot.Direction = P.Direction;
				Shot.SpeedX = P.Direction * Shot.SpeedX + P.SpeedX;
				Shot.AccelerationX *= P.Direction;
			}
			Index = AddObject(C, X, Y, Thing::PoweredIce, Maker);
			if (Index > 0)
			{
				C.Object(Index).Own[2] = 0x200;
			}
			break;
		case 4:
		{
			// Unpowered there are two, the powered volley has one more between them.
			const int32 Number = P.PowerUp[Slot] == 1 ? Thing::PoweredRocket : Thing::Rocket;
			AddRocket(C, X, Y, Player, Number, -Pixel);
			if (Number == Thing::PoweredRocket)
			{
				AddRocket(C, X, Y, Player, Number, 0);
			}
			AddRocket(C, X, Y, Player, Number, Pixel);
			break;
		}
		case 5:
			Y -= P.Aim == AimsUp ? 0x80000 : 0;
			Index = AddObject(C, X, Y, ShotNumber::Plain[Slot] + (bPowered ? ShotNumber::PoweredBy : 0), Maker);
			if (Index > 0)
			{
				C.Object(Index).SpeedX = (99 - P.FireDelay) * 0x800;
			}
			break;
		case 6:
			Index = AddObject(C, P.X, P.Y, Thing::Tnt, Maker);
			if (bPowered && Index > 0)
			{
				C.Object(Index).Own[2] = -0x4000;
			}
			break;
		case 7:
			Index = AddPeppers(C, X, Y, Player);
			break;
		case 10:
			if (Y > C.S.WaterLevel)
			{
				Index = AddObject(C, X, Y, ShotNumber::Shield[0], Maker);
				if (Index > 0)
				{
					FObject& Bubble = C.Object(Index);
					Bubble.Animation = C.AnimationOf(AnimationSet::Bubbles, 1);
					Bubble.Behaviour = EBehaviour::AirBubble;
					Bubble.Traits = 1;
					Bubble.LightType = 0;
					Bubble.Class = ObjectClass::Target;
					Bubble.AnimationStep = static_cast<int8>((C.Random() & 0xff) % 3);
				}
				break;
			}
			[[fallthrough]];
		case 11:
		case 12:
		case 13:
			Index = AddObject(C, X, Y, ShotNumber::Shield[Slot - FirstShieldShot], Maker);
			break;
		case 0:
		case 1:
		case 3:
		case 8:
			Index = AddObject(C, X, Y, ShotNumber::Plain[Slot] + (bPowered ? ShotNumber::PoweredBy : 0), Maker);
			break;
		default:
			break;
		}
		SendOff(C, P, Index);
		PlayShotSound(C, P, X, Y);
		return Index;
	}

	void FirePlayer(FStepContext& C, int32 Index)
	{
		const FPlayer& P = C.Player(Index);
		const FLoadedFrame& Frame = C.Frame(P.Frame);
		const bool bShield = P.Weapon == 0 && P.ShieldTime > 0;
		int32 X = P.X;
		int32 Y = P.Y;
		if (P.Aim == AimsUp)
		{
			X += (P.Direction < 0 ? Frame.Gun.X - Frame.Hot.X : Frame.Hot.X - Frame.Gun.X) * Pixel;
			Y -= 0x80000;
		}
		else
		{
			Y += (Frame.Hot.Y - Frame.Gun.Y) * Pixel;
		}
		if (P.Riding < 0)
		{
			Y += Sine(C.S.Steps * 0x0c) * 8 - 0x80000;
		}
		if (FiresFirstWeapon(C.World, P))
		{
			FireFirstWeapon(C, Index, X & ~0xffff, Y & ~0xffff);
			return;
		}
		AddShot(C, X & ~0xffff, Y & ~0xffff, Index, bShield ? P.Shield + FirstShieldShot - 1 : P.Weapon,
			!bShield && P.PowerUp[static_cast<std::size_t>(P.Weapon)] != 0);
	}

	void PlayHurtSound(FStepContext& C, const FPlayer& P)
	{
		const int32 Cry = static_cast<int32>(C.Random() & 3);
		if (P.Character != Character::Spaz)
		{
			C.PlaySoundAt(P.X, P.Y, 0xab + Cry);
			if (P.Character == Character::Lori)
			{
				C.PlaySoundAt(P.X, P.Y, 0x133);
			}
			return;
		}
		constexpr std::array<int32, 3> Words{0x1b8, 0x1b6, 0x1b2};
		C.PlaySoundAt(P.X, P.Y, 0xa7 + Cry);
		if (const uint32 Word = C.Random() & 3; Word < Words.size())
		{
			C.PlaySoundAt(P.X, P.Y, Words[Word]);
		}
	}
}
