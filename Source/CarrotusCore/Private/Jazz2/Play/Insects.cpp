#include "Jazz2/Play/Enemies.h"
#include "Jazz2/Play/Players.h"

namespace Carrotus::Jazz2
{
	using namespace EnemyState;

	void StepMoth(FStepContext& C, int32 Index)
	{
		constexpr std::array<int32, 4> Colours{3, 1, 0, 2};
		constexpr int32 FluttersWithin = 0x4000;
		constexpr int32 FearsWithin = 0x1000;
		constexpr int32 WingSound = 100;
		constexpr int32 WingVolume = 10;
		FObject& O = C.Object(Index);
		int32& Ground = O.Own[2];
		const auto Flutter = [&]
		{
			ShowAtTime(C, O, ++O.Counter / 6);
			C.Show(Index);
		};
		const auto LookWhereItGlides = [&O] { O.Direction = O.Own[4] < 0 ? -1 : 1; };
		const auto GoDown = [&]
		{
			O.State = GoesHome;
			O.Counter = 0;
			FGlide::Begin(O, O.HomeX, Ground);
		};
		switch (O.State)
		{
		case ObjectState::Starts:
			PutOnGround(C, Index);
			O.Animation = C.AnimationOf(AnimationSet::Moth, Colours[static_cast<std::size_t>(C.EventParameter(TileOf(O.HomeX), TileOf(O.HomeY), 0, 3) & 3)]);
			O.State = Rests;
			Ground = O.Y;
			O.Counter = static_cast<int32>(C.Random() & 0x3ff);
			break;
		case ObjectState::Flies:
			LookWhereItGlides();
			if (FGlide::Step(O))
			{
				O.State = ObjectState::Hovers;
			}
			Flutter();
			break;
		case ObjectState::Hovers:
		{
			O.Counter += static_cast<int32>(C.Random() & 3) + 1;
			O.X = (Sine(O.Counter * 4) - 0x1fff + static_cast<int32>(C.Random() & 0x3fff)) * 0x20 + O.HomeX;
			const int8 Direction = (O.Counter & 0xff) < 0x80 ? -1 : 1;
			if (O.Direction == -Direction)
			{
				C.PlaySoundAt(O, WingSound, WingVolume, static_cast<int32>(C.Random() & 0x7ff) + (Direction < 0 ? 30000 : 30300));
			}
			O.Direction = Direction;
			O.Y = O.HomeY + (Cosine(O.Counter * 2) - 0x1fff + static_cast<int32>(C.Random() & 0x3fff)) * 0x18;
			ShowAtTime(C, O, O.Counter / 6);
			C.Show(Index);
			if (FindPlayer(C, Index, FluttersWithin).Index < 0)
			{
				GoDown();
			}
			break;
		}
		case ObjectState::Frozen:
			if (O.Frozen != 0)
			{
				--O.Frozen;
			}
			if (O.Frozen == 0)
			{
				GoDown();
			}
			ShowInIce(C, Index);
			break;
		case Rests:
			++O.Counter;
			O.AnimationStep = 0;
			C.ShowStep(O);
			C.Show(Index);
			if (FindPlayer(C, Index, FearsWithin).Index >= 0)
			{
				O.State = ObjectState::Flies;
				FGlide::Begin(O, Cosine(O.Counter * 4) * 0x20 + O.HomeX, O.HomeY + Sine(O.Counter * 2 + 0x180) * 0x18);
			}
			break;
		case GoesHome:
			LookWhereItGlides();
			if (FGlide::Step(O))
			{
				O.State = Rests;
			}
			Flutter();
			break;
		default:
			StepAsUsual(C, Index);
			break;
		}
	}

	namespace
	{
		struct FDragonFly
		{
			static constexpr int32 Beside = 96 * Pixel;
			static constexpr int32 Above = 64 * Pixel;

			FStepContext& C;
			int32 Index;
			FObject& O;

			int32& Victim() const { return O.Own[2]; }
			/** While it stands in the air: whether it stays behind the player, and until when. */
			int32& StaysBehind() const { return O.Own[4]; }
			int32& ThinksAgain() const { return O.Own[5]; }

			int32 Waver() const { return Sine(((C.S.Steps - O.Counter) & 0x1f) * 0x20) * 4; }
			void ShowFast() const
			{
				ShowAtTime(C, O, C.S.Steps >> 1);
			}

			void StandInAir() const
			{
				constexpr int32 ChaseTime = 0x8c;
				constexpr int32 HardDifficulty = 2;
				if (--ThinksAgain() < 0)
				{
					ThinksAgain() = static_cast<int32>(C.Random() & 0x3f) + 0x10;
					StaysBehind() = static_cast<int32>(C.Random() & 1);
				}
				if (--O.Counter < 1)
				{
					O.State = Chases;
					O.Counter = ChaseTime;
				}
				else
				{
					const FPlayer& P = C.Player(Victim());
					const int32 Direction = C.World.Difficulty < HardDifficulty || StaysBehind() == 0 ? O.Direction : P.Direction;
					const int32 Most = (C.World.Difficulty + 2) * Pixel;
					O.X += std::clamp(P.X - Direction * Beside - O.X, -Most, Most);
					O.Y += std::clamp(P.Y - Above + Waver() - O.Y, -Most, Most);
					LookAt(O, P.X);
				}
				ShowFast();
				O.Y += Sine(C.S.Steps * 4);
				StayDry(C, O);
				C.Show(Index);
			}

			void Rest() const
			{
				constexpr int32 SeesWithin = 0x4000;
				ShowAtTime(C, O, C.S.Steps / 6);
				O.Y += Sine((C.S.Steps & 0x3f) * 0x10) / 2;
				StayDry(C, O);
				C.Show(Index);
				if (const int32 Seen = FindPlayer(C, Index, SeesWithin).Index; Seen >= 0)
				{
					const FPlayer& P = C.Player(Seen);
					LookAt(O, P.X);
					O.State = ObjectState::Flies;
					Victim() = Seen;
					FGlide::Begin(O, P.X + O.Direction * Beside, P.Y - Above + Waver());
					O.Counter = 0;
				}
			}

			void ReturnHome() const
			{
				constexpr int32 TurnsFrom = 8000;
				FlyHome(C, O, TurnsFrom);
				StayDry(C, O);
				ShowAtTime(C, O, C.S.Steps / 6);
				C.Show(Index);
				if (IsAtHome(O))
				{
					O.State = Rests;
					O.Counter = 0;
				}
			}
		};
	}

	void StepDragonFly(FStepContext& C, int32 Index)
	{
		constexpr int32 WingSound = 199;
		constexpr int32 WingVolume = 0x2b;
		constexpr int32 WingRate = 22050;
		constexpr int32 StandingTime = 0x230;
		const FDragonFly It{C, Index, C.Object(Index)};
		FObject& O = It.O;
		if (O.State != ObjectState::Frozen)
		{
			C.HoldSound(O, WingSound, WingVolume, WingRate);
		}
		switch (O.State)
		{
		case ObjectState::Starts:
			O.State = Rests;
			O.Counter = static_cast<int32>(C.Random() & 0xff);
			break;
		case ObjectState::Flies:
		{
			O.Direction = O.Own[4] < 0 ? -1 : 1;
			const bool bIsThere = FGlide::Step(O);
			StayDry(C, O);
			if (bIsThere)
			{
				O.State = ObjectState::Hovers;
				O.Counter = StandingTime;
				It.StaysBehind() = static_cast<int32>(C.Random() & 1);
				It.ThinksAgain() = static_cast<int32>(C.Random() & 0x3f) + 0x10;
			}
			It.ShowFast();
			C.Show(Index);
			break;
		}
		case ObjectState::Hovers:
			It.StandInAir();
			break;
		case Chases:
			FlyAfter(C, O, C.Player(It.Victim()).X, C.Player(It.Victim()).Y, (C.World.Difficulty + 1) * 0x400);
			O.X += O.SpeedX;
			O.Y += O.SpeedY;
			StayDry(C, O);
			LookAlong(O);
			It.ShowFast();
			C.Show(Index);
			if (--O.Counter < 0)
			{
				O.State = GoesHome;
				O.Counter = 0;
			}
			break;
		case ObjectState::Frozen:
			MeltDry(C, Index);
			break;
		case Rests:
			It.Rest();
			break;
		case GoesHome:
			It.ReturnHome();
			break;
		default:
			StepAsUsual(C, Index);
			break;
		}
	}

	/** The original leaves it where it woke, unseen, until it is put to sleep again. */
	void StepButterfly(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		if (O.State == ObjectState::Starts)
		{
			O.State = ObjectState::Flies;
		}
		else if (O.State == ObjectState::Frozen)
		{
			Thaw(O);
			C.Show(Index);
		}
		else if (O.State != ObjectState::HemmedIn)
		{
			StepAsUsual(C, Index);
		}
	}
}
