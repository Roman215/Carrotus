#include "Jazz2/Play/Bosses.h"

#include <cmath>

namespace Carrotus::Jazz2
{
	namespace
	{
		namespace Part
		{
			constexpr int32 Rocket = 0;
			constexpr int32 Link = 1;
			constexpr int32 Gun = 2;
			constexpr int32 Face = 3;
			constexpr int32 Smoke = 4;
			constexpr int32 Mine = 5;
			constexpr int32 Barrel = 6;
			constexpr int32 Sight = 7;
		}

		EDrawMode ModeOf(const FObject& O)
		{
			return O.Frozen == 0 ? EDrawMode::Plain : EDrawMode::Frozen;
		}
		int32 FrameNow(const FStepContext& C, int32 Number)
		{
			const int32 Animation = C.AnimationOf(AnimationSet::Bolly, Number);
			return C.FrameAt(Animation, C.S.Steps / 5 % std::max(C.FrameCount(Animation), 1));
		}
		/** Who a part belongs to; nullptr when it is nobody's. */
		FObject* OwnerOf(FStepContext& C, const FObject& O)
		{
			return O.Maker >= 1 && O.Maker < C.ObjectLimit() ? &C.Object(O.Maker) : nullptr;
		}
	}

	void StepBollyRocket(FStepContext& C, int32 Index)
	{
		constexpr int32 OwnSize = 0x40;
		FObject& O = C.Object(Index);
		const int32 Angle = O.Own[2];
		int32& Turned = O.Own[3];
		if (O.State == ObjectState::Bursts)
		{
			O.Frozen = 0;
			Vanish(C, Index);
			return;
		}
		if (O.State != ObjectState::Starts && O.State != ObjectState::Flies)
		{
			DeleteObject(C, Index);
			return;
		}
		O.State = ObjectState::Flies;
		O.X += O.SpeedX;
		O.SpeedX += O.AccelerationX;
		O.Y += O.SpeedY;
		O.SpeedY += O.AccelerationY;
		if (C.TestPoint(O.X, O.Y) == 1)
		{
			C.PlaySoundAt(O, 0x61, 100);
			O.State = ObjectState::Bursts;
			O.AnimationStep = 0;
			O.Counter = 0;
			O.LightType = 0;
		}
		if ((++O.Counter & 7) == 0)
		{
			AddEffect(C, O.X, O.Y, C.AnimationOf(AnimationSet::Bolly, Part::Smoke));
		}
		Turned = -Angle >> 2 & 0xff;
		C.ShowStep(O);
		C.ShowTurned(Index, O.X, O.Y, 3, Turned, OwnSize, O.Frame, 0);
	}

	/** A mine at the end of a link of his chain. */
	void StepBollyPart(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		FObject* const Bolly = OwnerOf(C, O);
		if (Bolly == nullptr || Bolly->State == BossState::IsOver)
		{
			DeleteObject(C, Index);
			return;
		}
		switch (O.State)
		{
		case ObjectState::Starts:
		case ObjectState::Flies:
		case ObjectState::Frozen:
			C.ShowFrame(O.X, O.Y, 3, 1, ModeOf(O), 0, O.Frame, static_cast<uint32>(Index));
			break;
		case ObjectState::Defeated:
			DeleteObject(C, Index);
			--Bolly->Own[2];
			break;
		default:
			DeleteObject(C, Index);
			break;
		}
	}

	void StepBollyGun(FStepContext& C, int32 Index)
	{
		constexpr int32 FlySound = 0x1a6;
		FObject& O = C.Object(Index);
		int32& Aim = O.Own[10];
		const FObject* const Bolly = OwnerOf(C, O);
		if (Bolly == nullptr || Bolly->State == BossState::IsOver)
		{
			DeleteObject(C, Index);
			return;
		}
		O.Health = 100;
		if (O.State == ObjectState::Starts)
		{
			O.Traits = ObjectTrait::StopsShots | ObjectTrait::NeverFreezes;
			O.State = ObjectState::Flies;
		}
		else if (O.State != ObjectState::Flies && O.State != ObjectState::Frozen)
		{
			DeleteObject(C, Index);
			return;
		}
		if (O.State != ObjectState::Frozen)
		{
			C.HoldSound(O, FlySound, Sine(C.S.Steps * 4) / 0x1000 + 0x28);
		}
		O.Animation = C.AnimationOf(AnimationSet::Bolly, Part::Gun);
		ShowAtTime(C, O, C.S.Steps / 5);
		C.ShowFrame(O.X, O.Y, 3, O.Direction, ModeOf(O), 0, O.Frame, static_cast<uint32>(Index));
		const int32 X = O.X - O.Direction * 8 * Pixel;
		const int32 Y = O.Y + 10 * Pixel;
		// Nobody tells the gun whom he is after: it always points at the first player.
		const FPlayer& P = C.Player(O.Own[3]);
		const int32 Angle = (AngleOf(P.X - X, P.Y - Y) - (O.Direction < 0 ? 0x200 : 0)) & 0x3ff;
		const int32 Barrel = C.AnimationOf(AnimationSet::Bolly, Part::Barrel);
		Aim = std::clamp(Angle < 0x200 ? Angle >> 6 : Aim, 0, std::max(C.FrameCount(Barrel) - 1, 0));
		C.ShowFrame(X, Y, 3, O.Direction, ModeOf(O), 0, C.FrameAt(Barrel, Aim), PartKey(Index, 1));
	}

	namespace
	{
		struct FBolly
		{
			static constexpr uint8 Aims = 0x16;
			static constexpr int32 SeesWithin = 0x40000;

			FStepContext& C;
			int32 Index;
			FObject& O;

			int32& Links() const { return O.Own[2]; }
			int32& Victim() const { return O.Own[3]; }
			int32& Swing() const { return O.Own[7]; }
			int32& AimX() const { return O.Own[8]; }
			int32& AimY() const { return O.Own[9]; }
			int32& Blink() const { return O.Own[11]; }
			const FPlayer& Player() const { return C.Player(std::max(Victim(), 0)); }

			void LookTowards(int32 Way) const
			{
				if (Way < -4 * Pixel || Way > 4 * Pixel)
				{
					O.Direction = Way < 0 ? -1 : 1;
				}
			}

			void Fly() const
			{
				constexpr int32 FliesFor = 0xd2;
				constexpr int32 Above = 64 * Pixel;
				if ((++O.Counter & 0x1f) == 0)
				{
					Victim() = std::max(FindPlayer(C, Index, SeesWithin).Index, 0);
				}
				const int32 X = Player().X - O.X;
				const int32 Y = Player().Y - O.Y - Above;
				const int32 Square = Wrapped(int64{X / Pixel} * (X / Pixel) + int64{Y / Pixel} * (Y / Pixel));
				if (const int32 Distance = static_cast<int32>(std::sqrt(static_cast<double>(std::max(Square, 0)))); Distance > 0)
				{
					O.SpeedX = X / Distance;
					O.SpeedY = Y / Distance;
				}
				O.X += O.SpeedX;
				O.Y = std::max(O.Y + O.SpeedY, O.HomeY - 100 * Pixel);
				LookTowards(X);
				if ((O.Counter & 7) == 0)
				{
					AddEffect(C, O.X - O.Direction * 40 * Pixel, O.Y + 8 * Pixel, C.AnimationOf(AnimationSet::Bolly, Part::Smoke));
				}
				if (O.Counter > FliesFor)
				{
					O.Counter = 0;
					O.State = Aims;
					O.Own[4] = 0x1e;
				}
			}

			void Shoot() const
			{
				constexpr int32 Flash = 0x50;
				const FLoadedFrame& Gun = C.Frame(C.FrameAt(C.AnimationOf(AnimationSet::Bolly, Part::Gun), 0));
				const int32 Muzzle = (Gun.Gun.X - Gun.Hot.X) * (O.Direction < 0 ? Pixel : -Pixel);
				const FLoadedFrame& Shown = C.FrameOf(O);
				const int32 Angle = AngleOf(AimX() - (Muzzle + O.X), (Shown.Gun.Y - Shown.Hot.Y) * Pixel + AimY() - O.Y) & 0x3ff;
				O.Frame = FrameNow(C, Part::Gun);
				if (FObject* const Rocket = AddEnemyShot(C, Index, EBehaviour::BollyRocket, C.AnimationOf(AnimationSet::Bolly, Part::Rocket)))
				{
					Rocket->SpeedX = Cosine(Angle);
					Rocket->SpeedY = Sine(Angle);
					Rocket->AccelerationX = Cosine(Angle) / 8;
					Rocket->AccelerationY = Sine(Angle) / 8;
					Rocket->Own[2] = Angle;
					Rocket->LightType = 2;
					Rocket->LastAnimation = C.AnimationOf(AnimationSet::Ammo, Flash);
					Rocket->State = ObjectState::Flies;
					C.PlaySoundAt(O, 0x1a4);
				}
			}

			/** The sight blinks slowly while it follows the player, then faster where it has stopped. */
			void Aim() const
			{
				constexpr int32 FollowsFor = 0x8c;
				constexpr int32 ShootsFrom = 0xd2;
				constexpr int32 ShootsUntil = 0x118;
				constexpr int32 SightSound = 0x1a7;
				bool bShown = true;
				++O.Counter;
				if (O.Counter < FollowsFor)
				{
					AimX() = Player().X;
					AimY() = Player().Y;
					bShown = (O.Counter & 0x1f) >= 0xf;
					if ((O.Counter & 0x1f) == 0xf)
					{
						C.PlaySoundAt(O, SightSound);
					}
				}
				else
				{
					bShown = (O.Counter & 0xf) >= 7;
				}
				LookTowards(AimX() - O.X);
				if (O.Counter >= ShootsFrom && (O.Counter & 0xf) == 0)
				{
					Shoot();
					if (O.Counter > ShootsUntil)
					{
						O.Counter = 0;
						O.State = ObjectState::Flies;
					}
				}
				if (bShown)
				{
					C.ShowFrame(AimX(), AimY(), 2, 1, EDrawMode::Plain, 0, C.FrameAt(C.AnimationOf(AnimationSet::Bolly, Part::Sight), 0), PartKey(Index, 1));
				}
			}

			void CarryGun() const
			{
				const auto Found = std::ranges::find(C.S.Objects, EBehaviour::BollyGun, &FObject::Behaviour);
				if (Found != C.S.Objects.end())
				{
					Found->X = O.X;
					Found->Y = O.Y;
					Found->Frozen = O.Frozen;
					Found->Direction = O.Direction;
					return;
				}
				if (const int32 Added = AddObject(C, O.X, O.Y, Thing::Bare, Index); Added > 0)
				{
					FObject& Gun = C.Object(Added);
					Gun.Behaviour = EBehaviour::BollyGun;
					Gun.Class = ObjectClass::Enemy;
					Gun.Number = Thing::BollyBoss;
				}
				else
				{
					C.ShowFrame(O.X, O.Y, 3, 1, ModeOf(O), 0, FrameNow(C, Part::Gun), PartKey(Index, 2));
				}
			}

			/** The next mine after an object, or a new one. */
			int32 NextMine(int32& After, int32 X, int32 Y) const
			{
				while (After <= C.S.ObjectEnd)
				{
					++After;
					if (After < C.ObjectLimit() && C.Object(After).Behaviour == EBehaviour::BollyPart)
					{
						if (After <= C.S.ObjectEnd)
						{
							return After;
						}
						break;
					}
				}
				const int32 Added = AddObject(C, X, Y, Thing::Bare, Index);
				if (Added > 0)
				{
					FObject& Mine = C.Object(Added);
					Mine.Behaviour = EBehaviour::BollyPart;
					Mine.Class = ObjectClass::SetsOffTnt;
					Mine.Animation = C.AnimationOf(AnimationSet::Bolly, Part::Mine);
					Mine.Direction = 1;
					Mine.Health = 3;
					Mine.State = ObjectState::Flies;
				}
				return Added;
			}

			/** His mines hang from one another; only the last of them can be shot off. */
			void SwingChain() const
			{
				constexpr int32 LinkSound = 0x1a5;
				constexpr int32 PerMine = 8;
				if (O.Frozen == 0)
				{
					++Swing();
					if (Links() > 0 && (Swing() & 0x3f) == 0)
					{
						C.PlaySoundAt(O, LinkSound);
					}
				}
				const int32 Link = C.FrameAt(C.AnimationOf(AnimationSet::Bolly, Part::Link), 0);
				const int32 Mines = C.AnimationOf(AnimationSet::Bolly, Part::Mine);
				const int32 Step = Swing() / 5 % std::max(C.FrameCount(Mines), 1);
				int32 X = O.X;
				int32 Y = O.Y;
				int32 After = 0;
				int32 Key = 3;
				const int32 Count = Links();
				for (int32 Each = 1; Each <= Count; ++Each)
				{
					const int32 Angle = Sine(((Swing() - Each * PerMine) & 0x7f) * 8) / 300;
					const int32 DownX = Sine(Angle + 0x200);
					const int32 DownY = Sine(Angle + 0x100);
					X += DownX * (Each == 1 ? 0x20 : 0x10);
					Y += DownY * (Each == 1 ? 0x20 : 0x10);
					for (int32 Half = 0; Half < 2; ++Half)
					{
						C.ShowFrame(X, Y, 3, 1, ModeOf(O), 0, Link, PartKey(Index, Key++));
						X += DownX * 8;
						Y += DownY * 8;
					}
					X += DownX * 8;
					Y += DownY * 8;
					if (const int32 Number = NextMine(After, X, Y); Number > 0)
					{
						FObject& Mine = C.Object(Number);
						const bool bLast = Each == Count;
						Mine.X = X;
						Mine.Y = Y;
						Mine.Frozen = O.Frozen;
						Mine.AnimationStep = static_cast<int8>(Step);
						Mine.Frame = C.FrameAt(Mines, Step);
						Mine.Traits = bLast ? 0 : ObjectTrait::HasOwnHits | ObjectTrait::NeverFreezes;
						Mine.Health = bLast ? Mine.Health : 3;
					}
				}
			}

			void ShowFace() const
			{
				O.Animation = C.AnimationOf(AnimationSet::Bolly, Part::Face);
				// He was to blink now and then, but the pictures of it are never chosen: he only stares.
				const bool bBlinks = Blink() >= 0;
				++Blink();
				if (bBlinks && Blink() / 5 >= C.FrameCount(O.Animation))
				{
					Blink() = -0x10 - static_cast<int32>(C.Random() & 0x1f);
				}
				if (!bBlinks || Blink() < 0)
				{
					O.AnimationStep = 0;
				}
				C.ShowStep(O);
				C.Show(Index);
			}
		};
	}

	void StepBollyBoss(FStepContext& C, int32 Index)
	{
		constexpr int32 LinksAtFirst = 5;
		const FBolly It{C, Index, C.Object(Index)};
		FObject& O = It.O;
		switch (O.State)
		{
		case ObjectState::Starts:
			O.Frame = C.FrameAt(O.Animation, 0);
			if (IsBossCalled(C))
			{
				O.State = BossState::Comes;
			}
			return;
		case ObjectState::Defeated:
			Defeat(C, Index);
			break;
		case ObjectState::FallsAsleep:
			PutToSleep(C, Index);
			break;
		case ObjectState::Flies:
			It.Fly();
			break;
		case BossState::IsOver:
			StepLastWords(C, O, BossEnd::CanBeCutSoon);
			break;
		case FBolly::Aims:
			It.Aim();
			break;
		case ObjectState::Frozen:
			Thaw(O);
			break;
		case BossState::Comes:
			It.Links() = LinksAtFirst;
			O.State = ObjectState::Flies;
			It.Victim() = FindPlayer(C, Index, FBolly::SeesWithin).Index;
			O.Own[10] = 0;
			break;
		default:
			break;
		}
		if (O.State != ObjectState::Starts)
		{
			It.CarryGun();
		}
		if (O.State != BossState::IsOver)
		{
			It.SwingChain();
			It.ShowFace();
		}
		TellStrength(C, Index);
	}
}
