#include "Jazz2/Play/BirdFriends.h"

namespace Carrotus::Jazz2
{
	namespace
	{
		void Chirp(FStepContext& C, const FObject& O)
		{
			constexpr int32 Volume = 0x28;
			C.PlaySoundAt(O, (C.Random() & 1) != 0 ? 0x46 : 0x47, Volume);
		}

		/** A bird that was set free flies with the player, shoots or pecks at enemies, and rests when the player does. */
		struct FBird
		{
			static constexpr uint8 IsHit = 0x0e;
			static constexpr uint8 Dives = 0x16;
			static constexpr uint8 Leaves = 0x1a;
			static constexpr uint8 Perches = 0x1c;
			static constexpr int32 WingBeat = 6;

			FStepContext& C;
			int32 Index;
			FObject& O;

			int32& Friend() const { return O.Own[2]; }
			/** What it dives at, or what it does while it sits. */
			int32& Aim() const { return O.Own[4]; }
			int32& Idle() const { return O.Own[6]; }
			const FPlayer& Player() const { return C.Player(Friend() - ObjectMaker::FirstPlayer); }

			void Change(int32 Part) const { O.Animation = C.AnimationOf(O.SecondAnimation, Part); }
			void ReturnToPlayer() const
			{
				O.State = ObjectState::Flies;
				O.Counter = 0;
				Change(Flies);
			}
			void Move() const
			{
				O.X += O.SpeedX;
				O.Y += O.SpeedY;
				StayDry(C, O);
			}

			/** Chuck dives at what is right below him; the other bird shoots at what is ahead. */
			void Attack() const
			{
				constexpr int32 ShootsAgain = 0x69;
				for (int32 Each = 1; Each < C.S.ObjectEnd; ++Each)
				{
					const FObject& Other = C.Object(Each);
					if (Other.Behaviour == EBehaviour::None || (Other.Class & ObjectClass::Sought) == 0)
					{
						continue;
					}
					const int32 X = Other.X - O.X;
					const int32 Y = Other.Y - O.Y;
					if (O.SecondAnimation == AnimationSet::Chuck)
					{
						if (Y <= 2 * Pixel || Y >= 150 * Pixel)
						{
							continue;
						}
						if (const int32 Slope = std::abs(X) / (Y / Pixel); Slope > 40000 && Slope < 80000)
						{
							O.SpeedX = X / 32;
							O.SpeedY = Y / 32;
							O.Direction = O.SpeedX < 0 ? -1 : 1;
							O.Counter = 0;
							O.State = Dives;
							Aim() = Each;
							break;
						}
					}
					else if (Y > -16 * Pixel && Y < 64 * Pixel && ((O.Direction > 0 && X > 0) || (O.Direction < 0 && X < 0)))
					{
						if (const int32 Shot = AddAtGun(C, Index, Thing::Blaster); Shot > 0)
						{
							C.Object(Shot).Maker = Friend();
						}
						if (const int32 Shot = AddAtGun(C, Index, Thing::Blaster); Shot > 0)
						{
							C.Object(Shot).Maker = Friend();
							C.Object(Shot).SpeedY = 0x18000;
						}
						O.Counter = ShootsAgain;
					}
				}
			}

			void FlyAlong() const
			{
				constexpr int32 RestsAfter = 0x118;
				constexpr int32 AttacksAfter = 0x8c;
				const FPlayer& P = Player();
				O.SpeedX = (P.X - P.Direction * 32 * Pixel - O.X) / 32;
				const int32 Above = (P.bRoomAbove ? 55 * Pixel : 0) - (P.CrouchTime != 0 ? 40 * Pixel : 0);
				O.SpeedY = (P.Y - Above - Sine((C.S.Steps & 0x3f) * 0x10) * 4 - O.Y) / 32;
				Idle() = P.IdleTime < 1 ? 0 : Idle() + 1;
				if (Idle() < RestsAfter)
				{
					O.Direction = P.Direction;
					Move();
				}
				else
				{
					O.State = Perches;
					Aim() = 0;
				}
				++O.Counter;
				if (O.Counter > AttacksAfter && (O.Counter & 7) == 0)
				{
					Attack();
				}
				Change(Flies);
				if ((C.S.Steps & 7) == 0)
				{
					C.Animate(O);
					C.ShowStep(O);
					if (O.AnimationStep == WingBeat)
					{
						Chirp(C, O);
					}
				}
				C.Show(Index);
			}

			void LoseFeathers() const
			{
				constexpr int32 Feathers = 8;
				if (O.Animation != C.AnimationOf(O.SecondAnimation, LosesFeathers))
				{
					O.Counter = 0;
					Change(LosesFeathers);
					for (int32 Each = 0; Each < Feathers; ++Each)
					{
						if (const int32 Added = AddObject(C, O.X, O.Y, Thing::Splinter, 0); Added > 0)
						{
							C.Object(Added).Behaviour = EBehaviour::FlagPiece;
							C.Object(Added).Animation = C.AnimationOf(O.SecondAnimation, FirstFeather + static_cast<int32>(std::min(C.Random() & 3, 2u)));
						}
					}
				}
				if (AnimateAfter(C, O, 3))
				{
					O.State = Leaves;
					O.AnimationStep = 0;
					Change(Flies);
				}
				C.ShowStep(O);
				C.Show(Index);
			}

			void Dive() const
			{
				constexpr int32 GivesUpAfter = 0x1f;
				constexpr int32 MeetsWith = 8;
				Move();
				++O.Counter;
				const FObject& Other = C.Object(Aim());
				if (O.Counter >= GivesUpAfter && Other.Behaviour == EBehaviour::None)
				{
					ReturnToPlayer();
				}
				else if (CountSharedPixels(C.World.Bank, Other, O) >= MeetsWith)
				{
					HitObject(C, Aim(), {.Maker = Friend(), .Strength = 4});
					ReturnToPlayer();
				}
				if ((O.Counter & 7) == 0)
				{
					C.Animate(O);
					C.ShowStep(O);
				}
				C.Show(Index);
			}

			void Leave() const
			{
				O.X += O.Direction * 2 * Pixel;
				O.Y -= Pixel;
				if (!IsNearPlayers(C, O.X, O.Y))
				{
					DeleteObject(C, Index);
					return;
				}
				Change(Flies);
				AnimateSlowly(C, O);
				if ((C.S.Steps & 7) == 0 && O.AnimationStep == WingBeat)
				{
					Chirp(C, O);
				}
				C.Show(Index);
			}

			/** Tiles where it could sit: something solid with nothing above it, though not where the player is. */
			bool FindPerch(int32& TileX, int32& TileY) const
			{
				const auto IsSolid = [this](uint16 Tile)
				{
					for (int32 Row = 0; Row < TileSize; ++Row)
					{
						if (C.SolidRow(Tile, Row) != 0)
						{
							return true;
						}
					}
					return false;
				};
				TileX = 0;
				TileY = 0;
				const FPlayer& P = Player();
				const int32 FirstX = std::max(TileOf(O.X) - 4, 0);
				const int32 FirstY = std::max(TileOf(O.Y) - 3, 0);
				for (int32 Y = FirstY; Y <= std::min(TileOf(O.Y) + 4, C.World.TileRows() - 2); ++Y)
				{
					for (int32 X = FirstX; X <= std::min(TileOf(O.X) + 1, C.World.TileColumns() - 1); ++X)
					{
						// The original compares the tile's number with the player's place in pixels.
						const bool bPlayerIsThere = std::abs(X - P.X / Pixel) + std::abs(Y - P.Y / Pixel) <= 2;
						if (!bPlayerIsThere && !IsSolid(C.TileAt(X, Y)) && IsSolid(C.TileAt(X, Y + 1)))
						{
							TileX = X;
							TileY = Y;
							break;
						}
					}
				}
				return TileX != 0 || TileY != 0;
			}

			enum ESitting : int32
			{
				Seeks = 0,
				FliesThere = 1,
				LooksAround = 2,
				JustSits = 3,
				FallsAsleepNow = 4,
				IsAsleep = 5,
				Awakes = 6,
				BeginsToPreen = 7,
				IsPreening = 8,
				EndsToPreen = 9,
			};

			void Sit(ESitting How, int32 Part) const
			{
				Aim() = How;
				Change(Part);
			}

			/** False when there is no place to sit. */
			bool FlyToPerch() const
			{
				int32 TileX = 0;
				int32 TileY = 0;
				if (!FindPerch(TileX, TileY))
				{
					Idle() = 0;
					ReturnToPlayer();
					return false;
				}
				const int32 X = O.X;
				const int32 Y = O.Y;
				O.X = TileX * TileUnits + 15 * Pixel;
				O.Y = TileY * TileUnits + 2 * Pixel;
				O.HomeX = O.X;
				O.Maker = 0;
				Change(Sits);
				O.Frame = C.FrameAt(O.Animation, 0);
				PutOnGround(C, Index);
				O.HomeY = O.Y;
				O.X = X;
				O.Y = Y;
				O.SpeedX = (O.HomeX - X) / 32;
				O.SpeedY = (O.HomeY - Y) / 32;
				O.Direction = O.SpeedX < 0 ? -1 : 1;
				O.Counter = 0;
				O.AnimationStep = 0;
				Sit(FliesThere, Flies);
				return true;
			}

			void ChooseNext() const
			{
				switch (Aim())
				{
				case LooksAround:
				case Awakes:
				case EndsToPreen:
					Sit(JustSits, Sits);
					break;
				case JustSits:
					if (C.TestPoint(O.X, O.Y + 20 * Pixel) != 0 && (C.Random() & 7) == 4)
					{
						Sit(LooksAround, LooksRound);
					}
					else if ((C.Random() & 3) == 0)
					{
						if ((C.Random() & 1) == 0)
						{
							Sit(BeginsToPreen, Preens);
						}
						else
						{
							Sit(FallsAsleepNow, SleepsIn);
						}
					}
					break;
				case FallsAsleepNow:
					Sit(IsAsleep, Sleeps);
					break;
				case IsAsleep:
					if ((C.Random() & 3) == 0)
					{
						Sit(Awakes, WakesUp);
					}
					break;
				case BeginsToPreen:
					Sit(IsPreening, PreensOn);
					break;
				case IsPreening:
					if ((C.Random() & 3) == 0)
					{
						Sit(EndsToPreen, PreensOver);
					}
					break;
				default:
					break;
				}
			}

			void Perch() const
			{
				if (Player().IdleTime == 0)
				{
					O.State = ObjectState::Flies;
					Idle() = 0;
					Change(Flies);
				}
				else
				{
					if (Aim() == FliesThere)
					{
						FlyOnToPerch();
					}
					else if (Aim() == Seeks && !FlyToPerch())
					{
						C.Show(Index);
						return;
					}
					if ((++O.Counter & 7) == 0)
					{
						++O.AnimationStep;
					}
					if (O.AnimationStep >= C.FrameCount(O.Animation))
					{
						O.AnimationStep = 0;
						ChooseNext();
					}
				}
				C.ShowStep(O);
				C.Show(Index);
			}

			void FlyOnToPerch() const
			{
				constexpr int32 WayThere = 0x20;
				O.X += O.SpeedX;
				O.Y += O.SpeedY;
				if (O.Counter >= WayThere)
				{
					O.Direction = Player().Direction;
					O.AnimationStep = 0;
					Sit(JustSits, Sits);
				}
				if (O.AnimationStep == WingBeat && (O.Counter & 7) == 7)
				{
					Chirp(C, O);
				}
			}
		};
	}

	void FlyAlong(FStepContext& C, int32 Index)
	{
		FBird{C, Index, C.Object(Index)}.FlyAlong();
	}

	void StepBirdCompanion(FStepContext& C, int32 Index)
	{
		const FBird It{C, Index, C.Object(Index)};
		FObject& O = It.O;
		if (It.Friend() < ObjectMaker::FirstPlayer)
		{
			DeleteObject(C, Index);
			return;
		}
		const bool bHasBird = It.Player().bHasBird;
		if (!bHasBird)
		{
			O.State = FBird::Leaves;
		}
		switch (O.State)
		{
		case ObjectState::Frozen:
			O.Frozen = 0;
			[[fallthrough]];
		case ObjectState::Starts:
			O.State = ObjectState::Flies;
			It.Change(Flies);
			break;
		case ObjectState::Defeated:
			Defeat(C, Index);
			break;
		case ObjectState::FallsAsleep:
			O.State = ObjectState::Flies;
			It.FlyAlong();
			break;
		case ObjectState::Flies:
			It.FlyAlong();
			break;
		case FBird::IsHit:
			It.LoseFeathers();
			break;
		case FBird::Dives:
			It.Dive();
			break;
		case FBird::Leaves:
			It.Leave();
			break;
		case FBird::Perches:
			It.Perch();
			break;
		default:
			break;
		}
	}
}
