#include "Jazz2/Play/Objects.h"

namespace Carrotus::Jazz2
{
	namespace
	{
		/** Tiles that break, crumble or are switched: an object stands where each is and turns the tile's animation on. */
		struct FScenery
		{
			FStepContext& C;
			int32 Index;
			FObject& O;

			/** The tile as the level has it. */
			int32& Whole() const { return O.Own[2]; }
			/** The last step of its animation before it is broken. */
			int32& LastStep() const { return O.Own[3]; }
			int32& Delay() const { return O.Own[5]; }
			int32& Changes() const { return O.Own[6]; }

			int32 TileX() const { return TileOf(O.HomeX); }
			int32 TileY() const { return TileOf(O.HomeY); }
			uint16 Piece() const { return C.TileStep(static_cast<uint16>(Whole()), LastStep() + 1); }
			void SetTile(int32 Tile) const { C.TileCell(TileX(), TileY()) = static_cast<uint16>(Tile); }
			/** The collapsing kind's speed, or whether the destroyed kind is only for special moves. */
			int32 Kind() const { return C.EventParameter(TileX(), TileY(), 10, 5); }
		};

		constexpr uint8 Changed = 0x0e;
		constexpr uint8 Gone = 0x11;
		constexpr uint8 Collapses = 0x13;
		constexpr uint8 BeginsToCollapse = 0x1d;
		constexpr uint8 GoneTraits = ObjectTrait::HasOwnHits | ObjectTrait::NeverFreezes;
		/** Where several play, broken scenery comes back after so many steps. */
		constexpr int32 ComesBackAfter = 2100;

		void MakeGone(const FScenery& It)
		{
			FObject& O = It.O;
			O.Traits = GoneTraits;
			O.Frozen = 0;
			O.State = Gone;
			O.Counter = ComesBackAfter;
			O.Frame = 0;
		}

		void MakeWhole(const FScenery& It)
		{
			FObject& O = It.O;
			O.Health = static_cast<int8>(It.LastStep());
			O.AnimationStep = 0;
			O.Traits = ObjectTrait::HasOwnHits;
			O.Frame = It.C.FrameAt(O.Animation, 0);
			O.State = ObjectState::Walks;
		}

		void StartScenery(const FScenery& It)
		{
			constexpr int32 ForAll = 1;
			constexpr int32 ForSomeWeapons = 2;
			constexpr int32 ForStomps = 3;
			FStepContext& C = It.C;
			FObject& O = It.O;
			const uint16 Tile = C.TileCell(It.TileX(), It.TileY());
			It.Whole() = Tile;
			It.LastStep() = C.LastTileStep(Tile) - 1;
			O.Own[4] = C.TileStep(Tile, 0);
			It.SetTile(O.Own[4]);
			MakeWhole(It);
			O.X += Pixel;
			if (O.Number == Thing::CollapsingScenery)
			{
				O.Y -= 8 * Pixel;
				It.Delay() = C.EventParameter(It.TileX(), It.TileY(), 0, 10) * 70 / 4;
				return;
			}
			if (O.Number == Thing::StompScenery)
			{
				O.Animation = C.AnimationOf(AnimationSet::Scenery, ForStomps);
				O.Frame = C.FrameAt(O.Animation, 0);
				return;
			}
			O.Animation = C.AnimationOf(AnimationSet::Scenery, It.Kind() == 0 ? ForSomeWeapons : ForAll);
			O.Frame = C.FrameAt(O.Animation, 0);
			O.Y += Pixel;
			O.X -= Pixel;
		}

		void BreakAtOnce(const FScenery& It)
		{
			constexpr int32 BreakingSound = 0x52;
			constexpr int32 Loud = 0x80;
			It.C.AddTilePieces(It.TileX(), It.TileY(), It.Piece(), EPieces::FlyApart);
			It.C.PlaySoundAt(It.O, BreakingSound, Loud);
			It.SetTile(It.C.TileStep(static_cast<uint16>(It.Whole()), It.LastStep()));
			MakeGone(It);
			++It.Changes();
			It.O.Light = 0;
		}

		void SleepScenery(const FScenery& It)
		{
			FStepContext& C = It.C;
			FObject& O = It.O;
			if (It.Whole() != 0)
			{
				if (IsNearPlayers(C, O.X, O.Y))
				{
					O.State = O.Traits == GoneTraits ? Gone : ObjectState::Walks;
				}
				if (It.Changes() != 0 && !C.S.bAllFallAsleep)
				{
					return;
				}
				It.SetTile(It.Whole());
			}
			C.FreeEvent(It.TileX(), It.TileY(), O.Number);
			DeleteObject(C, It.Index);
		}

		void ComeBack(const FScenery& It)
		{
			constexpr int32 TooNear = 0x1000;
			FStepContext& C = It.C;
			FObject& O = It.O;
			if (C.World.PlayerCount == 1 || --O.Counter > 0)
			{
				return;
			}
			if (It.Whole() == 0)
			{
				DeleteObject(C, It.Index);
				C.FreeEvent(It.TileX(), It.TileY(), O.Number);
				return;
			}
			if (FindPlayer(C, It.Index, TooNear).Distance >= TooNear)
			{
				It.SetTile(It.Whole());
				MakeWhole(It);
			}
		}

		void ThawScenery(const FScenery& It)
		{
			constexpr int32 IceAnimation = 4;
			constexpr uint8 SoonThawed = 0x20;
			FStepContext& C = It.C;
			FObject& O = It.O;
			Thaw(O);
			if (O.Frozen > SoonThawed || (O.Frozen != 0 && O.Frozen < SoonThawed && ((C.S.Steps - 1) & 3) < 2))
			{
				C.ShowFrame(O.HomeX, O.HomeY, 3, 0, EDrawMode::Plain, 0, C.FrameAt(C.AnimationOf(AnimationSet::Scenery, IceAnimation), 0), static_cast<uint32>(It.Index));
			}
		}

		void BeginCollapse(const FScenery& It)
		{
			constexpr int32 CrumblingSound = 0x50;
			constexpr int32 UsualDelay = 7;
			const int32 Speed = It.Kind();
			It.O.AnimationStep = 0;
			It.Delay() = Speed == 0 ? UsualDelay : 70 / Speed;
			It.O.Counter = It.Delay();
			It.C.PlaySoundAt(It.O, CrumblingSound);
			It.O.State = Collapses;
		}

		void Collapse(const FScenery& It)
		{
			FObject& O = It.O;
			++O.Counter;
			if (O.Counter > It.Delay())
			{
				O.Counter = 0;
				++O.AnimationStep;
				if (O.AnimationStep >= It.LastStep())
				{
					O.AnimationStep = static_cast<int8>(It.LastStep());
					It.C.AddTilePieces(It.TileX(), It.TileY(), It.Piece(), EPieces::FallDown);
					MakeGone(It);
				}
			}
			It.SetTile(It.C.TileStep(static_cast<uint16>(It.Whole()), O.AnimationStep));
			++It.Changes();
		}
	}

	void StepDestructibleScenery(FStepContext& C, int32 Index)
	{
		const FScenery It{C, Index, C.Object(Index)};
		FObject& O = It.O;
		switch (O.State)
		{
		case ObjectState::Starts:
			StartScenery(It);
			break;
		case ObjectState::Walks:
			// Somebody stands on it: it gives way after a while.
			if (O.Number == Thing::CollapsingScenery && O.Counter != 0 && ++O.Counter > It.Delay())
			{
				O.State = BeginsToCollapse;
			}
			break;
		case ObjectState::Defeated:
			BreakAtOnce(It);
			break;
		case ObjectState::FallsAsleep:
			SleepScenery(It);
			break;
		case Changed:
			O.AnimationStep = static_cast<int8>(It.LastStep() - O.Health);
			It.SetTile(C.TileStep(static_cast<uint16>(It.Whole()), O.AnimationStep));
			O.State = ObjectState::Walks;
			++It.Changes();
			break;
		case Gone:
			ComeBack(It);
			break;
		case ObjectState::Frozen:
			ThawScenery(It);
			break;
		case BeginsToCollapse:
			BeginCollapse(It);
			Collapse(It);
			break;
		case Collapses:
			Collapse(It);
			break;
		default:
			break;
		}
	}
}
