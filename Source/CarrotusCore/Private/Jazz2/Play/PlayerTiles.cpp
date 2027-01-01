#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/Players.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 TileMiddle = 0xf0000;

		/** The tile a player is in, and what its event says. */
		struct FHere
		{
			int32 TileX = 0;
			int32 TileY = 0;
			int32 Number = 0;
			/** One number for the place. */
			int32 Tile = 0;

			int32 MiddleX() const { return TileX * TileUnits + TileMiddle; }
			int32 MiddleY() const { return TileY * TileUnits + TileMiddle; }
		};

		int32 ParameterOf(const FStepContext& C, const FHere& Here, int32 Shift, int32 Bits)
		{
			return C.EventParameter(Here.TileX, Here.TileY, Shift, Bits);
		}

		void HoldPole(FPlayer& P, const FHere& Here)
		{
			P.X = Here.MiddleX();
			P.Y = Here.MiddleY();
			P.Stomp = FPlayer::NoStomp;
			P.LastTile = Here.Tile;
			P.Special = 0;
		}

		void MeetHPole(FPlayer& P, const FHere& Here)
		{
			if (P.Riding != FPlayer::RidesNothing || (Here.Tile == P.LastTile && P.HPoleTime >= -5))
			{
				return;
			}
			P.PoleSpeed = P.SpeedX < 1 ? std::max(P.SpeedX - 0x80000, -0x140000) : std::min(P.SpeedX + 0x80000, 0x140000);
			P.AccelerationX = P.PoleSpeed;
			P.Spring = 0;
			P.HPoleTime = 0x46;
			P.VPoleTime = 0;
			HoldPole(P, Here);
		}

		void MeetVPole(FPlayer& P, const FHere& Here)
		{
			if (P.Riding != FPlayer::RidesNothing || (Here.Tile == P.LastTile && P.VPoleTime >= -5))
			{
				return;
			}
			P.PoleSpeed = P.SpeedY + (P.SpeedY < 1 ? -0x100000 : 0x100000);
			P.VPoleTime = 0x46;
			P.HPoleTime = 0;
			HoldPole(P, Here);
		}

		/** Takes an airboard, a bird's shape and all else that flies. */
		int32 EndFlight(FStepContext& C, FPlayer& P)
		{
			constexpr int32 BoardAnimation = 0x24;
			int32 Added = Event::FlyOff;
			if (P.Riding == FPlayer::RidesAirboard)
			{
				Added = AddObject(C, P.X, P.Y, Thing::LandingPiece, 0);
				if (Added > 0)
				{
					FObject& Board = C.Object(Added);
					Board.Animation = C.AnimationOf(AnimationSet::Pickups, BoardAnimation);
					Board.Behaviour = EBehaviour::SinkingPiece;
					Board.SpeedX = P.SpeedX;
				}
			}
			P.Riding = FPlayer::RidesNothing;
			if (P.Character == Character::Bird)
			{
				ChangeCharacter(P, P.OwnCharacter);
			}
			return Added;
		}

		int32 MeetLevelEnd(FStepContext& C, FPlayer& P, const FHere& Here)
		{
			if (C.World.Mode == EGameMode::TreasureHunt)
			{
				if (P.Gems[0] < C.World.GemsToWin)
				{
					return Here.Number;
				}
				if (P.LapStart == 0)
				{
					P.LapStart = C.S.Steps;
				}
				if (P.Finished == 0)
				{
					P.Finished = 1;
				}
			}
			if (C.S.LevelEnd != ELevelEnd::NotYet)
			{
				return Here.Number;
			}
			if (Here.Number == Event::LevelEndsByWarp)
			{
				EndLevel(C.S, ELevelEnd::Warped, C.World.bSideLevel ? EDestination::Back : EDestination::Next);
				return Here.Number;
			}
			if (C.World.bSideLevel)
			{
				EndLevel(C.S, ELevelEnd::Finished, EDestination::Back);
				return Here.Number;
			}
			const int32 Secret = ParameterOf(C, Here, 0, 1);
			Secret != 0 ? LeaveForSideLevel(C, ELevelEnd::Finished) : EndLevel(C.S, ELevelEnd::Finished, EDestination::Next);
			return Secret;
		}

		int32 MeetWarpToSideLevel(FStepContext& C, FPlayer& P, const FHere& Here)
		{
			if (C.World.bSideLevel)
			{
				return Here.Number;
			}
			// Every step in the tile takes the coins again, as long as there are enough.
			if (const int32 Price = ParameterOf(C, Here, 0, 10); Price <= P.Coins)
			{
				P.Coins -= Price;
				if (C.S.LevelEnd == ELevelEnd::NotYet)
				{
					LeaveForSideLevel(C, ELevelEnd::Warped);
				}
			}
			int32 Slot = 0;
			MessageOf(P, FMessage::Coins, &Slot) = {FMessage::Coins, 1, 0, 0};
			return Slot;
		}

		void ShootThroughTube(FStepContext& C, FPlayer& P, const FHere& Here)
		{
			P.SpeedX = ParameterOf(C, Here, 0, -7) * Pixel;
			P.SpeedY = ParameterOf(C, Here, 7, -7) * Pixel;
			if (P.SpeedY < 0)
			{
				P.Spring = 1;
				P.SpringStep = C.S.Steps;
			}
			P.TubeTile = Here.Tile;
		}

		int32 MeetTube(FStepContext& C, FPlayer& P, const FHere& Here)
		{
			const int32 Wait = ParameterOf(C, Here, 0x11, 3);
			P.Stomp = FPlayer::NoStomp;
			P.Special = 0;
			if (Wait == 0 || Here.Tile == P.TubeTile)
			{
				ShootThroughTube(C, P, Here);
				P.AccelerationX = 0;
				P.AccelerationY = 0;
				P.X = P.SpeedY != 0 ? Here.MiddleX() : P.X;
				P.Y = P.SpeedX != 0 ? Here.MiddleY() : P.Y;
				P.Helpless = 0x11;
				P.TubeTime = 0x23;
				return ParameterOf(C, Here, 0x0e, 3);
			}
			P.SpeedX = 0;
			P.SpeedY = 0;
			P.X = (Here.MiddleX() + P.X) / 2;
			P.Y = (Here.MiddleY() + P.Y) / 2;
			if (-P.TubeTile != Here.Tile)
			{
				P.TubeTile = -Here.Tile;
				P.TubeTime = Wait * 0x46 / 2;
				return Wait;
			}
			if (P.TubeTime < 1)
			{
				ShootThroughTube(C, P, Here);
				P.TubeTime = 0x11;
				return ParameterOf(C, Here, 0x0e, 3);
			}
			return Wait;
		}

		int32 MeetText(FStepContext& C, FPlayer& P, const FHere& Here)
		{
			constexpr int32 ShownFor = -420;
			const int32 Number = ParameterOf(C, Here, 0, 8);
			int32 Slot = 0;
			FMessage& Message = MessageOf(P, FMessage::Text, &Slot);
			if (Message.Kind != FMessage::Text || Message.Number != Number)
			{
				Message.Kind = FMessage::Text;
				Message.Time = ShownFor;
				Message.Number = Number;
				if (ParameterOf(C, Here, 8, 1) != 0)
				{
					C.SetEvent(Here.TileX, Here.TileY, 0);
				}
			}
			return Slot;
		}

		int32 MeetWaterLevel(FStepContext& C, const FHere& Here)
		{
			const int32 Row = ParameterOf(C, Here, 0, 8);
			C.S.WaterTarget = Row == 0 ? Here.MiddleY() : Row * TileUnits;
			if (ParameterOf(C, Here, 8, 1) != 0)
			{
				C.S.WaterLevel = C.S.WaterTarget;
			}
			return Row;
		}

		/** Chooses among the targets of a number, one after another. */
		void AimWarp(FStepContext& C, FPlayer& P, int32 Number, bool bBySign)
		{
			constexpr int32 MostTargets = 256;
			constexpr int32 InsideX = 0x80000;
			constexpr int32 InsideY = 0x40000;
			int32 Count = 0;
			const auto EachTarget = [&](auto Take)
			{
				Count = 0;
				for (int32 TileY = 0; TileY < C.World.TileRows(); ++TileY)
				{
					for (int32 TileX = 0; TileX < C.World.TileColumns(); ++TileX)
					{
						const uint32 Word = C.S.Events[static_cast<std::size_t>(TileY * C.World.TileColumns() + TileX)];
						if ((Word & EventWord::NumberMask) == static_cast<uint32>(Event::WarpTarget) && static_cast<int32>((Word >> EventWord::ParameterShift) & 0xff) == Number)
						{
							Take(Count, TileX * TileUnits + InsideX, TileY * TileUnits + InsideY);
							if (++Count == MostTargets)
							{
								return;
							}
						}
					}
				}
			};
			EachTarget([](int32, int32, int32) {});
			if (Count == 0)
			{
				return;
			}
			const int32 Chosen = Count == 1 && !bBySign ? 0 : P.NextWarp++ % Count;
			EachTarget([&P, Chosen](int32 Each, int32 X, int32 Y)
			{
				if (Each == Chosen)
				{
					P.WarpX = X;
					P.WarpY = Y;
				}
			});
		}

		int32 MeetWarp(FStepContext& C, FPlayer& P, const FHere& Here)
		{
			const int32 OnlyShown = ParameterOf(C, Here, 0x11, 1);
			if (P.Warping >= 1 || OnlyShown != 0)
			{
				return OnlyShown;
			}
			EnterWarp(C, P, Here.TileX, Here.TileY, false);
			return ParameterOf(C, Here, 8, 8);
		}

		void MeetWaterfall(FStepContext& C, const FPlayer& P, const FHere& Here)
		{
			constexpr int32 SplashAnimation = 3;
			constexpr int32 SplashSound = 0xb2;
			if (P.LastTileEvent != Event::Waterfall)
			{
				const int32 Y = (P.Y & ~(TileUnits - 1)) + ParameterOf(C, Here, 0, -8) * Pixel;
				AddEffect(C, P.X, Y, C.AnimationOf(AnimationSet::Bubbles, SplashAnimation));
				C.PlaySoundAt(P.X, Y, SplashSound);
			}
		}

		void MeetTriggerZone(FStepContext& C, const FPlayer& P, const FHere& Here)
		{
			// The original means to act once in a tile but never notes it: a zone that switches over does so in every step.
			// By the same slip the first trigger is taken for the one of the last tile, and never set.
			const int32 Number = ParameterOf(C, Here, 0, 5);
			if ((Here.Tile & 0xffff) == (P.LastTile & 0xffff) || Number == P.LastTile >> 16)
			{
				return;
			}
			bool& bTrigger = C.S.Triggers[static_cast<std::size_t>(Number)];
			bTrigger = ParameterOf(C, Here, 6, 1) != 0 ? !bTrigger : ParameterOf(C, Here, 5, 1) != 0;
		}

		/** What is kept as the last event is the number itself with most, with some what the original had left in its place. */
		int32 Meet(FStepContext& C, int32 Index, const FHere& Here)
		{
			FPlayer& P = C.Player(Index);
			switch (Here.Number)
			{
			case Event::HPole:
				MeetHPole(P, Here);
				break;
			case Event::VPole:
				MeetVPole(P, Here);
				break;
			case Event::FlyOff:
				return EndFlight(C, P);
			case Event::LevelEnds:
			case Event::LevelEndsByWarp:
				return MeetLevelEnd(C, P, Here);
			case Event::EndsSpell:
				if (P.Character != P.OwnCharacter)
				{
					P.Character = P.OwnCharacter;
					P.Changing = -0x23;
				}
				break;
			case Event::RockRolls:
			{
				const int32 Number = ParameterOf(C, Here, 0, 8);
				RollRocks(C, Number);
				return Number;
			}
			case Event::Light:
				if (Here.Tile != P.LastTile)
				{
					const int32 Percent = ParameterOf(C, Here, 0, 8);
					P.LightTarget = Percent * 0x40 / 100;
					P.LastTile = Here.Tile;
					return Percent;
				}
				break;
			case Event::LeftEnd:
				if (P.LeftEnd != Here.TileX * TileUnits)
				{
					P.LeftEnd = Here.TileX * TileUnits;
					P.CameraLeftEnd = P.CameraX;
				}
				break;
			case Event::UsualLight:
				P.LightTarget = P.LightStart;
				break;
			case Event::WarpToSideLevel:
				return MeetWarpToSideLevel(C, P, Here);
			case Event::Echo:
				C.S.Echo = ParameterOf(C, Here, 0, 8);
				break;
			case Event::BossSong:
				if (P.BossSong == 0)
				{
					C.Out.Music = ParameterOf(C, Here, 0, 1) != 0 ? EMusicOrder::SecondBoss : EMusicOrder::FirstBoss;
					P.BossSong = 1;
					P.SugarRush = std::min(P.SugarRush, 0);
				}
				break;
			case Event::Tube:
				return MeetTube(C, P, Here);
			case Event::Text:
				return MeetText(C, P, Here);
			case Event::WaterLevel:
				return MeetWaterLevel(C, Here);
			case Event::TurnsToFrog:
				if (P.Character != Character::Frog)
				{
					C.PlaySoundAt(P.X, P.Y, 0xdd);
					P.Character = Character::Frog;
					P.FrogTime = 0x8c;
					P.Riding = FPlayer::RidesNothing;
				}
				break;
			case Event::Warp:
				return MeetWarp(C, P, Here);
			case Event::Waterfall:
				MeetWaterfall(C, P, Here);
				break;
			case Event::TriggerZone:
				MeetTriggerZone(C, P, Here);
				break;
			default:
				break;
			}
			return Here.Number;
		}
	}

	void RollRocks(FStepContext& C, int32 Number)
	{
		for (int32 Index = 1; Index < C.S.ObjectEnd; ++Index)
		{
			FObject& O = C.Object(Index);
			if (O.Behaviour == EBehaviour::RotatingRock && O.State == 1 && O.Own[5] == Number)
			{
				O.State = ObjectState::Settles;
			}
		}
	}

	void MeetTile(FStepContext& C, int32 Index)
	{
		FPlayer& P = C.Player(Index);
		FHere Here;
		Here.TileX = TileOf(P.X);
		Here.TileY = TileOf(P.Y);
		// Nothing happens in the last column and row.
		if (Here.TileX < 0 || Here.TileX >= C.World.TileColumns() - 1 || Here.TileY < 0 || Here.TileY >= C.World.TileRows() - 1)
		{
			return;
		}
		Here.Number = C.EventAt(Here.TileX, Here.TileY);
		Here.Tile = C.World.TileColumns() * Here.TileY + Here.TileX;
		P.LastTileEvent = Meet(C, Index, Here);
	}

	void EnterWarp(FStepContext& C, FPlayer& P, int32 TileX, int32 TileY, bool bBySign)
	{
		constexpr int32 TooFewSound = 0x89;
		const auto Parameter = [&](int32 Shift, int32 Bits) { return C.EventParameter(TileX, TileY, Shift, Bits); };
		const int32 Price = Parameter(8, 8);
		// The original has the rule twice: with a sign the line about the coins does not begin anew, and one target counts
		// like several.
		const auto Tell = [bBySign](FMessage& Message, int32 Number)
		{
			Message.Kind = FMessage::Coins;
			Message.Time = bBySign ? Message.Time : 0;
			Message.Number = Number;
		};
		if (P.Coins < Price)
		{
			FMessage& Message = MessageOf(P, FMessage::Coins);
			if (Message.Kind != FMessage::Coins)
			{
				C.PlaySoundAt(P.X, P.Y, TooFewSound);
			}
			Tell(Message, -1);
			Message.Amount = Price - P.Coins;
			return;
		}
		if (Price != 0)
		{
			P.Coins -= Price;
			Tell(MessageOf(P, FMessage::Coins), 0);
			++C.S.WarpsPaid;
		}
		const int32 Target = Parameter(0, 8);
		P.WarpTarget = Target + 1;
		AimWarp(C, P, Target, bBySign);
		P.Warping = 0;
		P.Riding = FPlayer::RidesNothing;
		if (Parameter(0x10, 1) != 0 && C.World.Mode == EGameMode::Race)
		{
			++P.Laps;
			P.LapStart = C.S.Steps;
		}
	}
}
