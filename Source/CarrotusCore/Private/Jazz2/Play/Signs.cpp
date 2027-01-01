#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/Players.h"

namespace Carrotus::Jazz2
{
	void KeepBelongings(FPlayer& P)
	{
		P.CoinsAtStart = P.Coins;
		P.GemsAtStart = P.Gems;
		P.AmmoAtStart = P.Ammo;
		P.PowerUpAtStart = P.PowerUp;
	}

	namespace
	{
		constexpr uint8 Turns = 0x10;
		constexpr uint8 HasTurned = 0x11;
	}

	void StepEndSign(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		switch (O.State)
		{
		case ObjectState::Starts:
			C.ShowStep(O);
			PutOnGround(C, Index);
			O.State = ObjectState::Walks;
			// Whether it leads to a side level.
			O.Own[2] = C.EventParameter(TileOf(O.HomeX), TileOf(O.HomeY), 0, 1);
			break;
		case ObjectState::FallsAsleep:
			PutToSleep(C, Index);
			break;
		case ObjectState::Frozen:
			O.Frozen = 0;
			[[fallthrough]];
		case ObjectState::Walks:
		case ObjectState::Defeated:
		case Turns:
		case HasTurned:
			C.Show(Index);
			break;
		default:
			break;
		}
	}

	namespace
	{
		/** From now on this is where the player comes back to, and with what. */
		void KeepPlace(FStepContext& C, const FObject& Sign, FPlayer& P)
		{
			const FLoadedFrame& Frame = C.FrameOf(Sign);
			P.HomeX = Sign.X + (Frame.Hot.X - Frame.Gun.X) * Pixel;
			P.HomeY = Sign.Y + (Frame.Hot.Y - Frame.Gun.Y) * Pixel;
			KeepBelongings(P);
		}

		void TurnSaveSign(FStepContext& C, FObject& O)
		{
			struct FTurnSound
			{
				int32 Step;
				int32 Sample;
			};
			constexpr FTurnSound Sounds[] = {{4, 0x169}, {6, 0x167}, {9, 0x78}};
			++O.AnimationStep;
			for (const FTurnSound& Sound : Sounds)
			{
				if (O.AnimationStep == Sound.Step)
				{
					C.PlaySoundAt(O, Sound.Sample);
				}
			}
			if (O.AnimationStep < C.FrameCount(O.Animation))
			{
				return;
			}
			O.AnimationStep = static_cast<int8>(C.FrameCount(O.Animation) - 1);
			O.State = HasTurned;
			if (const int32 By = O.Own[1] - ObjectMaker::FirstPlayer; By >= 0)
			{
				for (int32 Each = 0; Each < MostPlayers; ++Each)
				{
					// Who plays alone keeps it for himself, others for all.
					if (C.Player(Each).bPlays && (C.World.Mode != EGameMode::Single || Each == By))
					{
						KeepPlace(C, O, C.Player(Each));
					}
				}
			}
			O.Own[2] = 1;
		}
	}

	void StepSaveSign(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		switch (O.State)
		{
		case ObjectState::Starts:
			PutOnGround(C, Index);
			O.State = ObjectState::Walks;
			O.Own[2] = 0;
			break;
		case ObjectState::Walks:
			O.AnimationStep = 0;
			C.ShowStep(O);
			C.Show(Index);
			break;
		case ObjectState::Defeated:
			Defeat(C, Index);
			break;
		case ObjectState::FallsAsleep:
			O.State = O.Own[2] == 1 ? HasTurned : ObjectState::Walks;
			break;
		case ObjectState::Frozen:
			O.Frozen = 0;
			O.State = Turns;
			[[fallthrough]];
		case Turns:
			if ((C.S.Steps & 7) == 0)
			{
				TurnSaveSign(C, O);
			}
			[[fallthrough]];
		case HasTurned:
			C.ShowStep(O);
			C.Show(Index);
			break;
		default:
			break;
		}
	}

	void StepBonusSign(FStepContext& C, int32 Index)
	{
		constexpr int32 PictureTime = 8;
		FObject& O = C.Object(Index);
		switch (O.State)
		{
		case ObjectState::Starts:
			PutOnGround(C, Index);
			O.State = ObjectState::Walks;
			O.Own[2] = 0;
			break;
		case ObjectState::Walks:
			O.AnimationStep = 0;
			C.ShowStep(O);
			C.Show(Index);
			break;
		case ObjectState::Defeated:
			Defeat(C, Index);
			break;
		case ObjectState::FallsAsleep:
			O.State = O.Own[2] == 1 ? Turns : ObjectState::Walks;
			break;
		case ObjectState::Frozen:
			O.Frozen = 0;
			[[fallthrough]];
		case HasTurned:
			O.State = Turns;
			[[fallthrough]];
		case Turns:
			O.Animation = C.AnimationOf(AnimationSet::BonusSign, 0);
			O.Own[2] = 1;
			// Nothing counts the time up, so its picture stands still.
			if (O.Counter >= PictureTime)
			{
				O.Counter = 0;
				C.Animate(O);
			}
			C.ShowStep(O);
			C.Show(Index);
			break;
		default:
			break;
		}
	}
}
