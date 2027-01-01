#include "Jazz2/Play/Enemies.h"
#include "Jazz2/Play/Players.h"

namespace Carrotus::Jazz2
{
	namespace
	{
		/** A team's base with its flag, which others take home to theirs. */
		struct FFlagBase
		{
			static constexpr uint8 AtHome = ObjectState::Walks;
			static constexpr uint8 Taken = ObjectState::Flies;
			static constexpr int32 AboveHome = 15 * Pixel;

			FStepContext& C;
			int32 Index;
			FObject& O;

			int32& Holder() const { return O.Own[2]; }
			int32& Team() const { return O.Own[3]; }
			int32& Turned() const { return O.Own[4]; }
			int32& Cheers() const { return O.Own[6]; }

			void Begin() const
			{
				const auto Parameter = [this](int32 Shift) { return C.EventParameter(TileOf(O.HomeX), TileOf(O.HomeY), Shift, 1); };
				Team() = Parameter(0);
				Turned() = Parameter(1);
				O.State = AtHome;
				O.Own[8] = Holder();
				O.Own[9] = AtHome;
				Cheers() = 0;
			}

			/** Another team's flag has been brought here. */
			void Score(FObject& Brought) const
			{
				constexpr int32 FirstScoreText = 324;
				Brought.State = AtHome;
				Brought.X = Brought.HomeX;
				Brought.Y = Brought.HomeY + AboveHome;
				int32& Points = C.S.TeamScores[static_cast<std::size_t>(Team())];
				++Points;
				C.Out.News.push_back(FirstScoreText + Team());
				C.S.CamerasHurry = 2;
				if (Points < C.World.GemsToWin)
				{
					return;
				}
				for (FPlayer& P : C.S.Players)
				{
					if (P.bPlays && P.Finished == 0)
					{
						P.Finished = 1;
					}
				}
			}

			int32 FindTaker() const
			{
				int32 Taker = -1;
				int32 Best = 0x400;
				for (int32 Each = 0; Each < MostPlayers; ++Each)
				{
					const FPlayer& P = C.Player(Each);
					const int32 X = (P.X - O.X) / Pixel;
					const int32 Y = (P.Y - O.Y) / Pixel;
					const bool bCanHold = P.Health > 0 || !C.World.Fixes.bFlagDrops;
					if (P.bPlays && bCanHold && P.Team != Team() && std::abs(X) < 0x20 && std::abs(Y) < 0x20 && X * X + Y * Y < Best)
					{
						Taker = Each;
						Best = X * X + Y * Y;
					}
				}
				return Taker;
			}

			void Wait() const
			{
				constexpr int32 Reach = 0x900;
				O.X = O.HomeX;
				O.Y = O.HomeY + AboveHome;
				if (const int32 Brought = FindObject(C, O.X, O.Y, Reach, Thing::FlagBase, Taken); Brought > 0)
				{
					Score(C.Object(Brought));
				}
				if (const int32 Taker = FindTaker(); Taker >= 0)
				{
					O.State = Taken;
					Holder() = MakerOf(Taker);
					for (FPlayer& P : C.S.Players)
					{
						P.TakenFlag = P.TakenFlag == Index ? 0 : P.TakenFlag;
					}
					C.Player(Taker).TakenFlag = Index;
				}
			}

			FPlayer* HeldBy() const
			{
				const int32 Player = Holder() - ObjectMaker::FirstPlayer;
				return Player >= 0 && Player < MostPlayers && C.Player(Player).bPlays ? &C.Player(Player) : nullptr;
			}

			/** The base with its light and its sign, and the flag wherever it is. */
			void Show() const
			{
				enum EPart : int32
				{
					Base = 1,
					Light = 2,
					BlueFlag = 3,
					Sign = 5,
					SignCheers = 6,
					RedFlag = 7,
				};
				const int32 Direction = Turned() != 0 ? 1 : -1;
				const auto Put = [&](int32 X, int32 Y, int32 Way, int32 Part)
				{
					C.ShowFrame(X, Y, 3, Way, EDrawMode::Plain, 0, O.Frame, PartKey(Index, Part));
				};
				O.Frame = C.FrameAt(C.AnimationOf(AnimationSet::Flag, Base), Team());
				Put(O.HomeX + Direction * 5 * Pixel, O.HomeY + 17 * Pixel, Direction, 1);
				O.Animation = C.AnimationOf(AnimationSet::Flag, Light);
				ShowAtTime(C, O, C.S.Steps / 6);
				Put(O.HomeX + Direction * 23 * Pixel, O.HomeY - 36 * Pixel, Direction, 2);
				if (Cheers() == 0)
				{
					O.Animation = C.AnimationOf(AnimationSet::Flag, Sign);
					ShowAtTime(C, O, C.S.Steps / 6);
				}
				else
				{
					O.Animation = C.AnimationOf(AnimationSet::Flag, SignCheers);
					O.AnimationStep = static_cast<int8>(++O.Counter / 4);
					if (O.AnimationStep >= C.FrameCount(O.Animation))
					{
						Cheers() = 0;
						O.AnimationStep = static_cast<int8>(C.FrameCount(O.Animation) - 1);
					}
					C.ShowStep(O);
				}
				Put(O.HomeX - Direction * 64 * Pixel, O.HomeY - 4 * Pixel, -Direction, 3);
				O.Frozen = 0;
				O.Animation = C.AnimationOf(AnimationSet::Flag, Team() == 0 ? BlueFlag : RedFlag);
				ShowAtTime(C, O, C.S.Steps / 6);
				Put(O.X, O.Y + 6 * Pixel, O.Direction, 0);
			}
		};
	}

	void StepFlagBase(FStepContext& C, int32 Index)
	{
		const FFlagBase It{C, Index, C.Object(Index)};
		FObject& O = It.O;
		switch (O.State)
		{
		case ObjectState::Starts:
			It.Begin();
			break;
		case FFlagBase::AtHome:
			It.Wait();
			break;
		case FFlagBase::Taken:
			if (const FPlayer* const P = It.HeldBy())
			{
				O.Direction = static_cast<int8>(-P->Direction);
				O.X = P->X;
				O.Y = P->Y;
			}
			break;
		case ObjectState::Frozen:
			O.State = O.StateBefore;
			break;
		default:
			It.Holder() = 0;
			O.State = FFlagBase::AtHome;
			break;
		}
		if (It.HeldBy() == nullptr)
		{
			O.State = FFlagBase::AtHome;
		}
		if (O.State == FFlagBase::AtHome)
		{
			It.Holder() = 0;
		}
		O.Own[8] = It.Holder();
		O.Own[9] = O.State;
		const auto Team = static_cast<std::size_t>(It.Team());
		C.S.FlagHolders[Team] = It.Holder();
		C.S.FlagBases[Team] = Index;
		It.Show();
	}

	void DropFlag(FStepContext& C, int32 Player)
	{
		for (int32 Index = 1; Index < C.S.ObjectEnd; ++Index)
		{
			const FFlagBase It{C, Index, C.Object(Index)};
			if (It.O.Behaviour == EBehaviour::FlagBase && It.O.State == FFlagBase::Taken && It.Holder() == MakerOf(Player))
			{
				It.O.State = FFlagBase::AtHome;
				It.Holder() = 0;
			}
		}
	}

	/** Feathers and other light things float away. */
	void StepFlagPiece(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		if (O.State == ObjectState::Defeated || O.State == ObjectState::FallsAsleep)
		{
			DeleteObject(C, Index);
			return;
		}
		if (O.State == ObjectState::Starts)
		{
			const auto Chance = [&C] { return static_cast<int32>(C.Random() & 0x7fff); };
			O.X += Chance() - 0x3fff;
			O.Y -= 0x4000 + Chance();
			O.SpeedX = (Chance() - 0x3fff) * 0x10;
			O.SpeedY = (Chance() - 0x4000) * 0x10;
			if (O.Y > C.S.WaterLevel)
			{
				O.SpeedX /= 4;
				O.SpeedY /= 4;
			}
			if (O.SpeedX < 0)
			{
				O.Direction = -1;
			}
			O.State = ObjectState::Settles;
			O.AnimationStep = static_cast<int8>(static_cast<int32>(C.Random() & 0x3fff) % std::max(C.FrameCount(O.Animation), 1));
		}
		if (O.State != ObjectState::Settles)
		{
			return;
		}
		O.X += O.SpeedX;
		O.Y += O.SpeedY;
		O.SpeedY += GravityAt(C, O.Y);
		if ((C.S.Steps & 3) == 0)
		{
			C.Animate(O);
		}
		if (!IsNearPlayers(C, O.X, O.Y))
		{
			DeleteObject(C, Index);
		}
		C.ShowStep(O);
		C.Show(Index);
	}
}
