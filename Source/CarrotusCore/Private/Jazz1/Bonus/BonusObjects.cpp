#include "Jazz1/Bonus/BonusContext.h"
#include "Jazz1/Bonus/BonusView.h"

#include <algorithm>
#include <cstdlib>

namespace Carrotus::Jazz1
{
	namespace
	{
		/** The tiles around the player that are looked at: from so many before their own to so many after. */
		constexpr int32 TilesBefore = 4;
		constexpr int32 TilesAround = 8;

		/** The player as they are seen while they turn, an eighth of a circle after the other. */
		constexpr std::array<uint8, 8> TurningSprites{0x13, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1c};

		void Take(FBonusContext& C, const FBonusKind& Kind)
		{
			constexpr int16 MostSeconds = 599;
			constexpr int16 Minute = 60;
			constexpr int16 MostSpeed = 0x1e;
			FBonusState& S = C.S;
			if (Kind.Effect == EBonusEffect::None)
			{
				return;
			}
			C.PlaySound(Kind.Sound);
			switch (Kind.Effect)
			{
			case EBonusEffect::Time:
				S.SecondsLeft = std::min<int16>(static_cast<int16>(S.SecondsLeft + Minute), MostSeconds);
				break;
			case EBonusEffect::Gem:
				++S.Gems;
				break;
			case EBonusEffect::Exit:
				C.Leave(EBonusEnd::TookExit, EBonusFade::ToBlack);
				break;
			case EBonusEffect::Bouncer:
				S.Speed = S.Speed < 0 ? std::min<int16>(static_cast<int16>(5 - S.Speed), MostSpeed)
									  : std::max<int16>(static_cast<int16>(-5 - S.Speed), -MostSpeed);
				break;
			default:
				break;
			}
		}

		bool IsTouched(const FBonusState& S, const FBonusKind& Kind, const FBonusPlace& Place)
		{
			return Place.Depth < 0xb4 && (S.Height > FBonusContext::LowHeight || Kind.Stack > 1) && Place.X > 0x60 && Place.X < 0xcc
				&& Place.Y > 0x96 && Place.Y < 0xbe;
		}

		void StepObject(FBonusContext& C, std::size_t Tile, uint8 Number)
		{
			FBonusState& S = C.S;
			const FBonusKind& Kind = C.World.Map.Kinds[Number % FBonusMap::KindCount];
			if (Kind.Difficulty > static_cast<uint8>(S.Difficulty))
			{
				return;
			}
			const FBonusAnimation& Animation = C.World.Map.Animations[Kind.Animation];
			uint8& Frame = S.Frames[Number % FBonusMap::KindCount];
			// Every object of a kind moves the picture all of them share, so that crowds are livelier.
			Frame = static_cast<uint8>(Frame + (S.bOddStep ? 1 : 0));
			if (Frame >= Animation.FrameCount)
			{
				Frame = 0;
			}
			const auto Column = static_cast<uint8>(Tile);
			const auto Row = static_cast<uint8>(Tile / BonusMapSize);
			const std::optional<FBonusPlace> Place = PlaceInOriginal({S.X, S.Y, S.Angle, S.Height}, Column, Row);
			if (!Place)
			{
				return;
			}
			C.Out.Objects[static_cast<std::size_t>(C.Out.ObjectCount++)] = {Column, Row, Animation.Sprites[Frame], Kind.Stack,
				static_cast<int16>(Place->X), static_cast<int16>(Place->Y), static_cast<int16>(Place->Depth)};
			if (IsTouched(S, Kind, *Place))
			{
				if (Kind.Effect != EBonusEffect::Bouncer)
				{
					S.Objects[Tile] = 0;
				}
				Take(C, Kind);
			}
		}

		uint8 JumpingSprite(const FBonusState& S)
		{
			if (S.RiseSpeed < -3)
			{
				return 0x0a;
			}
			if (S.RiseSpeed < 0)
			{
				return 0x0b;
			}
			if (S.RiseSpeed < 2)
			{
				return 0x0c;
			}
			return S.RiseSpeed < 4 ? 0x0d : 0x13;
		}

		uint8 IdleSprite(FBonusState& S)
		{
			constexpr int16 Patience = 0xc9;
			if (S.Idle < Patience)
			{
				return S.Turn < -3 ? 0x1c : S.Turn < 4 ? 0x13 : 0x15;
			}
			const auto Phase = static_cast<int16>(S.Step % 6);
			if (S.Idle == Patience)
			{
				S.IdlePhase = Phase;
				S.IdlePicture = 0;
			}
			else if (Phase == S.IdlePhase)
			{
				++S.IdlePicture;
			}
			S.Idle = 400;
			constexpr std::array<uint8, 14> Yawn{0x1d, 0x1e, 0x1f, 0x20, 0x21, 0x1e, 0x1f, 0x20, 0x21, 0x1e, 0x1f, 0x20, 0x21, 0x1d};
			if (static_cast<std::size_t>(S.IdlePicture) < Yawn.size())
			{
				return Yawn[static_cast<std::size_t>(S.IdlePicture)];
			}
			S.Idle = 0;
			return S.PlayerSprite;
		}

		uint8 BrakingSprite(int16 Speed)
		{
			if (Speed >= 10 && Speed <= 0x41)
			{
				return 0x0f;
			}
			if (Speed == 9 || Speed == 6 || Speed == 3 || Speed == 0)
			{
				return 0x12;
			}
			return Speed == 8 || Speed == 5 || Speed == 2 ? 0x10 : 0x11;
		}

		uint8 RunningSprite(FBonusState& S)
		{
			constexpr int16 LastPicture = 9;
			const int32 Speed = std::abs(int32{S.Speed});
			const bool bBack = S.Speed < 0;
			bool bNext = false;
			if (bBack)
			{
				bNext = Speed > 11 ? (S.Step & 1) == 0 : S.Step % (Speed > 7 ? 3 : 6) == 0;
			}
			else
			{
				bNext = Speed >= 10 ? S.Step % 3 == 0 : Speed >= 6 ? S.Step % 6 == 0 : (S.Step & 0x0f) == 0;
			}
			if (bNext)
			{
				S.RunPicture = static_cast<int16>(S.RunPicture + (bBack ? -1 : 1));
			}
			if (S.RunPicture < 0 && bBack)
			{
				S.RunPicture = LastPicture;
			}
			if (S.RunPicture > LastPicture)
			{
				S.RunPicture = 0;
			}
			return static_cast<uint8>(S.RunPicture);
		}

		uint8 WalkingSprite(FBonusState& S)
		{
			if (S.Dash >= 1)
			{
				if ((S.Step & 3) == 0)
				{
					++S.RunPicture;
				}
				if (S.RunPicture > 3)
				{
					S.RunPicture = 0;
				}
				return static_cast<uint8>(S.RunPicture + 0x22);
			}
			if (S.Height < FBonusState::GroundHeight)
			{
				return JumpingSprite(S);
			}
			if (S.Speed == 0)
			{
				return IdleSprite(S);
			}
			S.Speed = std::clamp<int16>(S.Speed, -0x40, 0x40);
			return S.bBrakes ? BrakingSprite(S.Speed) : RunningSprite(S);
		}

		/** Someone who ran into a wall sits up again after a while. */
		void StepFall(FBonusState& S)
		{
			constexpr std::array<uint8, 6> Falling{0x27, 0x28, 0x29, 0x2a, 0x2b, 0x2c};
			if ((S.Step & 3) == S.FallPhase)
			{
				++S.Fall;
			}
			if (S.Fall < 3)
			{
				S.PlayerSprite = 0x26;
			}
			else if (S.Fall < 9)
			{
				S.PlayerSprite = Falling[static_cast<std::size_t>(S.Fall - 3)];
			}
			else if (S.Fall <= 0x14)
			{
				S.Speed = 0;
				S.PlayerSprite = 0x2d;
			}
			else
			{
				S.Fall = 0;
			}
		}

		void FindPlayerSprite(FBonusState& S)
		{
			constexpr int32 Eighth = FBonusState::AngleCount / 8;
			const auto Turning = [&](int32 From) {
				return TurningSprites[static_cast<std::size_t>((From - S.Angle & (FBonusState::AngleCount - 1)) / Eighth)];
			};
			if (S.Arriving != 0)
			{
				S.PlayerSprite = Turning(0x280);
			}
			else if (S.Leaving != 0)
			{
				S.PlayerSprite = Turning(0x200);
			}
			else
			{
				S.PlayerSprite = WalkingSprite(S);
			}
			if (S.Fall != 0)
			{
				StepFall(S);
			}
		}
	}

	void StepObjects(FBonusContext& C, int32 Column, int32 Row)
	{
		struct FFound
		{
			std::size_t Tile = 0;
			uint8 Number = 0;
		};
		FBonusState& S = C.S;
		std::array<FFound, std::size_t{TilesAround} * TilesAround> Found{};
		std::size_t Count = 0;
		for (int32 Index = 0; Index < TilesAround * TilesAround; ++Index)
		{
			const int32 Place = (Row - TilesBefore + Index / TilesAround) * BonusMapSize + Column - TilesBefore + Index % TilesAround;
			const std::size_t Tile = static_cast<uint16>(Place);
			if (S.Objects[Tile] != 0)
			{
				Found[Count++] = {Tile, S.Objects[Tile]};
			}
		}
		for (std::size_t Index = 0; Index < Count; ++Index)
		{
			StepObject(C, Found[Index].Tile, Found[Index].Number);
		}
		FindPlayerSprite(S);
		if (S.Leaving == 0 && S.Gems >= C.World.Map.Gems)
		{
			C.Leave(EBonusEnd::Won, EBonusFade::ToWhite);
		}
	}
}
