#include "Jazz1/Play/Effects.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint8 NumberMask = 0x7f;

		bool HasMark(const FPlayContext& C, uint8 Animation)
		{
			return C.IsBrought(Animation) ? C.Animation(Animation).bShatters : (Animation & Shatters) != 0;
		}

		void ShowPiece(FPlayContext& C, const FPiece& Piece)
		{
			C.ShowAnimation(FPicture::InFront, 0, Piece.Frame, Piece.Y, Piece.X, Piece.Animation);
		}

		/** What moves takes its step; true while it is still in the picture. */
		bool Fall(const FPlayContext& C, FPiece& Piece)
		{
			Piece.X = static_cast<int16>(Piece.X + Piece.SpeedX);
			Piece.Y = static_cast<int16>(Piece.Y + Piece.SpeedY);
			const bool bOddStep = C.S.bOddStep;
			const int32 Gain = C.S.bFourthStep ? 1 : 0;
			switch (Piece.Kind)
			{
			case EPiece::Animation:
				Piece.SpeedY = static_cast<int8>(Piece.SpeedY + (Piece.SpeedY < 6 ? Gain : 0));
				break;
			case EPiece::Playing:
				Piece.SpeedY = static_cast<int8>(Piece.SpeedY + (bOddStep && Piece.SpeedY < 4 ? Gain : 0));
				break;
			default:
				Piece.SpeedY = static_cast<int8>(Piece.SpeedY + (Piece.SpeedY < 6 ? 1 : 0));
				break;
			}
			return C.IsInAnyView([&](int32, int32, int32 Bottom) { return Piece.Y <= Bottom; });
		}

		bool Rise(const FPlayContext& C, FPiece& Piece)
		{
			Piece.Y = static_cast<int16>(Piece.Y - Piece.SpeedY);
			if (Piece.SpeedY < 6 && C.S.bFourthStep)
			{
				++Piece.SpeedY;
			}
			return C.IsInAnyView([&](int32, int32 Top, int32) { return Piece.Y + 10 >= Top; });
		}

		void StepPiece(FPlayContext& C, FPiece& Piece)
		{
			const bool bOddStep = C.S.bOddStep;
			// One kind stands still, unseen, on every even step.
			if (Piece.Kind == EPiece::Still && !bOddStep)
			{
				return;
			}
			if (!(Piece.Kind == EPiece::Rising ? Rise(C, Piece) : Fall(C, Piece)))
			{
				Piece.Animation = 0;
				return;
			}
			switch (Piece.Kind)
			{
			case EPiece::Sprite:
				C.ShowSprite(bOddStep ? 0 : FPicture::InFront, 0, Piece.Animation, Piece.Y, Piece.X);
				break;
			case EPiece::Still:
				ShowPiece(C, Piece);
				break;
			case EPiece::Animation:
				ShowPiece(C, Piece);
				if (bOddStep && ++Piece.Frame >= C.Animation(Piece.Animation).FrameCount)
				{
					Piece.Animation = 0;
				}
				break;
			case EPiece::Rising:
				ShowPiece(C, Piece);
				Piece.Frame = static_cast<uint8>(Piece.Frame + (bOddStep ? 1 : 0));
				break;
			case EPiece::Playing:
				ShowPiece(C, Piece);
				++Piece.Frame;
				break;
			}
		}
	}

	uint8 WithoutMark(const FPlayContext& C, uint8 Animation) { return C.IsBrought(Animation) ? Animation : Animation & NumberMask; }

	void AddPiece(FPlayContext& C, EPiece Kind, uint16 Animation, int32 SpeedX, int32 SpeedY, int32 Y, int32 Column)
	{
		for (FPiece& Piece : C.Room(C.S.Pieces, OriginalRoom::Pieces))
		{
			if (Piece.Animation != 0)
			{
				continue;
			}
			const bool bWholeNumber = Kind == EPiece::Rising || Kind == EPiece::Sprite;
			// What rises keeps the sideways speed of the piece that had the place before it, and never uses it.
			const int32 KeptSpeedX = Kind == EPiece::Rising ? Piece.SpeedX : SpeedX;
			Piece = {static_cast<int16>(Column), static_cast<int16>(Y), static_cast<int8>(KeptSpeedX), static_cast<int8>(SpeedY),
				static_cast<uint16>(bWholeNumber ? Animation : WithoutMark(C, static_cast<uint8>(Animation))), 0, Kind};
			return;
		}
	}

	void AddEffect(FPlayContext& C, uint8 Mode, uint8 Animation, int32 Y, int32 Column)
	{
		constexpr int32 PiecesOfOne = 6;

		if (HasMark(C, Animation))
		{
			for (int32 Piece = 0; Piece < PiecesOfOne; ++Piece)
			{
				AddPiece(C, EPiece::Animation, Animation, 1 - Piece % 3, 3 - C.Random(6), Y, Column);
			}
			return;
		}
		for (FEffect& Effect : C.Room(C.S.Effects, OriginalRoom::Effects))
		{
			if (Effect.Animation == 0)
			{
				Effect = {static_cast<int16>(Column), static_cast<int16>(Y), Animation, static_cast<uint8>(Mode & FEffect::InFront)};
				return;
			}
		}
	}

	void StepEffects(FPlayContext& C)
	{
		for (std::size_t Index = 0; Index < C.S.Effects.size(); ++Index)
		{
			FEffect& Effect = C.S.Effects[Index];
			const uint8 Front = Effect.Frame & FEffect::InFront;
			// Those in front flicker: they show on odd steps alone.
			if (Effect.Animation == 0 || (!C.S.bOddStep && Front != 0))
			{
				continue;
			}
			C.ShowsNow(ShownBy::FirstEffect + static_cast<int32>(Index));
			C.ShowAnimation(Front, 0, Effect.Frame - Front, Effect.Y, Effect.X, Effect.Animation);
			if (C.S.bOddStep && ++Effect.Frame - Front >= C.Animation(Effect.Animation).FrameCount)
			{
				Effect.Animation = 0;
			}
		}
	}

	void StepPieces(FPlayContext& C)
	{
		for (std::size_t Index = 0; Index < C.S.Pieces.size(); ++Index)
		{
			FPiece& Piece = C.S.Pieces[Index];
			if (Piece.Animation != 0)
			{
				C.ShowsNow(ShownBy::FirstPiece + static_cast<int32>(Index));
				StepPiece(C, Piece);
			}
		}
	}
}
