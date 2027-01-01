#include "Jazz2/Play/StepContext.h"

#include <algorithm>
#include <charconv>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr uint8 FirstEmberColour = 0x28;
		constexpr uint8 FirstSmokeColour = 0x47;
		constexpr uint8 LastSmokeColour = 0x40;
		constexpr uint8 FirstDripColour = 0x20;

		/** What falls in one step: a part of gravity in the air, a smaller one under water. */
		int32 Fall(const FStepContext& C, const FParticle& Particle, int32 InAir, int32 InWater)
		{
			return C.S.Gravity / (Particle.Y > C.S.WaterLevel ? InWater : InAir);
		}

		/** The next free particle, marked as new; nullptr when all are taken. What the last one there left behind stays in it. */
		FParticle* TakeParticle(FStepContext& C, uint8 Kind)
		{
			for (int32 Index = C.S.FirstFreeParticle; Index < FPlayState::MostParticles; ++Index)
			{
				FParticle& Particle = C.S.Particles[static_cast<std::size_t>(Index)];
				if (Particle.Kind == 0)
				{
					C.S.FirstFreeParticle = Index + 1;
					Particle.Kind = Kind;
					Particle.bWasSeen = true;
					return &Particle;
				}
			}
			C.S.FirstFreeParticle = 0;
			return nullptr;
		}

		void Free(FStepContext& C, int32 Index)
		{
			C.S.FirstFreeParticle = std::min(C.S.FirstFreeParticle, Index);
			C.S.Particles[static_cast<std::size_t>(Index)].Kind = 0;
		}

		void AddSmoke(FStepContext& C, int32 X, int32 Y)
		{
			if (FParticle* Smoke = TakeParticle(C, ParticleKind::Smoke))
			{
				Smoke->X = X;
				Smoke->Y = Y;
				Smoke->Data[0] = FirstSmokeColour;
			}
		}

		/** The next six take a step; false when the particle is no more. */
		bool StepSplinter(FStepContext& C, FParticle& P)
		{
			constexpr int32 Drag = 0x100;
			constexpr int32 LeastBounce = 0x4000;
			P.SpeedX = P.SpeedX > Drag ? P.SpeedX - Drag : P.SpeedX < -Drag ? P.SpeedX + Drag : 0;
			P.X += P.SpeedX;
			if (C.TestPoint(P.X, P.Y) != 0)
			{
				P.X -= P.SpeedX;
				P.SpeedX = P.SpeedX * -7 / 8;
			}
			P.Y += P.SpeedY;
			P.SpeedY += Fall(C, P, 2, 8);
			if (C.TestPoint(P.X, P.Y) != 0)
			{
				P.SpeedY = -(P.SpeedY / 2);
				if (std::abs(P.SpeedY) < LeastBounce)
				{
					return false;
				}
				P.Y += P.SpeedY;
			}
			return true;
		}

		bool StepEmber(FStepContext& C, FParticle& P)
		{
			constexpr uint8 LastColour = 0x2f;
			if ((C.Random() & 7) == 0)
			{
				++P.Data[0];
				if ((C.Random() & 7) == 0)
				{
					AddSmoke(C, P.X, P.Y - Pixel);
				}
			}
			if (P.Data[0] > LastColour)
			{
				return false;
			}
			P.SpeedY += Fall(C, P, 8, 32);
			P.Y += P.SpeedY;
			if (C.TestPoint(P.X, P.Y) != 0)
			{
				P.Y -= P.SpeedY;
				P.SpeedY = -(P.SpeedY / 2);
			}
			return true;
		}

		bool StepSmoke(FStepContext& C, FParticle& P)
		{
			P.Y -= static_cast<int32>(C.Random() & 0x7fff) * 2;
			P.X += Sine(static_cast<int32>(C.Random() & 0x3ff));
			if ((C.Random() & 0xf) == 0)
			{
				--P.Data[0];
			}
			return P.Data[0] >= LastSmokeColour;
		}

		bool StepDrip(FStepContext& C, FParticle& P)
		{
			constexpr uint8 LastColour = 0x27;
			if ((C.Random() & 7) == 0)
			{
				++P.Data[0];
			}
			if (P.Data[0] > LastColour)
			{
				return false;
			}
			P.SpeedY += Fall(C, P, 4, 16);
			P.Y += P.SpeedY;
			return true;
		}

		bool StepSpark(FStepContext& C, FParticle& P)
		{
			constexpr uint8 LastColour = 0x2d;
			if ((C.Random() & 3) == 0)
			{
				++P.Data[0];
			}
			if (P.Data[0] > LastColour)
			{
				return false;
			}
			P.SpeedY += Fall(C, P, 8, 32);
			P.Y += P.SpeedY;
			P.X += P.SpeedX;
			return true;
		}

		bool StepSnowflake(FStepContext& C, FParticle& P, int32 Index)
		{
			constexpr uint8 LastPicture = 7;
			constexpr uint8 LongestOnGround = 0x46;
			uint8& Picture = P.Data[0];
			uint8& OnGround = P.Data[1];
			uint8& Unstoppable = P.Data[2];
			if (OnGround != 0)
			{
				++OnGround;
				if ((OnGround & 7) == 0 && Picture < LastPicture)
				{
					++Picture;
				}
				return OnGround <= LongestOnGround;
			}
			P.X += P.SpeedX;
			P.Y += P.SpeedY;
			P.SpeedX += static_cast<int32>(C.Random() & 0x3ff) - 0x1ff + Sine(Index * 0x40 + C.S.Steps) / 128;
			P.SpeedY += static_cast<int32>(C.Random() & 0x3ff);
			if (Unstoppable != 0)
			{
				--Unstoppable;
			}
			else if (C.TestPoint(P.X, P.Y) != 0)
			{
				OnGround = 1;
				P.SpeedX = 0;
				P.SpeedY = 0;
			}
			return true;
		}

		bool StepParticle(FStepContext& C, FParticle& P, int32 Index)
		{
			switch (P.Kind)
			{
			case ParticleKind::Splinter:
				return StepSplinter(C, P);
			case ParticleKind::Ember:
				return StepEmber(C, P);
			case ParticleKind::Smoke:
				return StepSmoke(C, P);
			case ParticleKind::Drip:
				return StepDrip(C, P);
			case ParticleKind::Spark:
				return StepSpark(C, P);
			case ParticleKind::Points:
				P.X += P.SpeedX;
				P.Y += P.SpeedY;
				P.SpeedY += P.SpeedY / 16;
				P.SpeedX += P.SpeedX / 16;
				return true;
			case ParticleKind::Snowflake:
				return StepSnowflake(C, P, Index);
			default:
				if (P.Kind >= ParticleKind::FirstTilePiece)
				{
					P.X += P.SpeedX;
					P.Y += P.SpeedY;
					P.SpeedY += Fall(C, P, 2, 8);
				}
				return true;
			}
		}

		bool IsInSight(const FStepContext& C, const FParticle& P, const FPlayer& Player)
		{
			const int32 Width = C.World.ViewWidth;
			const int32 Height = C.World.ViewHeight + C.World.ViewBelow;
			const int32 X = (P.X - Player.CameraX) / Pixel;
			const int32 Y = (P.Y - Player.CameraY) / Pixel;
			if (P.Kind >= ParticleKind::FirstTilePiece)
			{
				return X >= -0x40 && Y >= -0x80 && X < Width + 0x30 && Y < Height + 0x30;
			}
			if (P.Kind == ParticleKind::Points)
			{
				return Y >= 0 && X >= -0x40 && X <= Width;
			}
			return P.Kind == ParticleKind::Spark || (X >= 0 && Y >= 0 && X < Width - 4 && Y < Height - 3);
		}
	}

	void AddParticle(FStepContext& C, int32 X, int32 Y, uint8 Kind)
	{
		FParticle* Particle = TakeParticle(C, Kind);
		if (Particle == nullptr)
		{
			return;
		}
		Particle->X = X;
		Particle->Y = Y;
		if (Kind == ParticleKind::Smoke)
		{
			Particle->Data[0] = FirstSmokeColour;
		}
		else if (Kind == ParticleKind::Drip)
		{
			Particle->Data[0] = FirstDripColour;
			Particle->SpeedY = -static_cast<int32>(C.Random() & 0x7fff);
		}
	}

	void AddSpark(FStepContext& C, int32 X, int32 Y, int32 Direction)
	{
		if (Direction == 0)
		{
			return;
		}
		if (FParticle* Spark = TakeParticle(C, ParticleKind::Spark))
		{
			Spark->X = X;
			Spark->Y = Y;
			Spark->Shape = 0;
			Spark->Data[0] = FirstEmberColour;
			Spark->SpeedY = 0x2000 - static_cast<int32>(C.Random() & 0x7fff);
			Spark->SpeedX = (static_cast<int32>(C.Random() & 0x3fff) + 0x8000) * Direction * 2;
		}
	}

	void AddSparkWithSpeed(FStepContext& C, int32 X, int32 Y, int32 SpeedX, int32 SpeedY)
	{
		if (FParticle* Spark = TakeParticle(C, ParticleKind::Spark))
		{
			Spark->X = X;
			Spark->Y = Y;
			Spark->SpeedX = SpeedX;
			Spark->SpeedY = SpeedY;
			Spark->Shape = 0;
			Spark->Data[0] = FirstEmberColour;
		}
	}

	void AddPoints(FStepContext& C, int32 X, int32 Y, int32 Points)
	{
		if (FParticle* Number = TakeParticle(C, ParticleKind::Points))
		{
			Number->X = X;
			Number->Y = Y;
			Number->SpeedX = -0x8000 - static_cast<int32>(C.Random() & 0x3fff);
			Number->SpeedY = -0x10000 - static_cast<int32>(C.Random() & 0x7fff);
			Number->Shape = 0;
			std::array<char, sizeof(Number->Data)> Digits{};
			const char* const End = std::to_chars(Digits.data(), Digits.data() + Digits.size() - 1, Points).ptr;
			// What lies behind the closing 0 stays, and a splinter may show it later.
			std::copy_n(Digits.data(), End + 1 - Digits.data(), Number->Data.data());
		}
	}

	void AddSnowflake(FStepContext& C, int32 X, int32 Y)
	{
		if (FParticle* Flake = TakeParticle(C, ParticleKind::Snowflake))
		{
			Flake->X = X;
			Flake->Y = Y;
			Flake->SpeedX = -0x8000 - static_cast<int32>(C.Random() & 0x3fff);
			Flake->SpeedY = static_cast<int32>(C.Random() & 0x7fff) * 4;
			Flake->Shape = 0;
			Flake->Data[0] = C.Random() & 7;
			Flake->Data[1] = 0;
			Flake->Data[2] = 0x23;
		}
	}

	void FStepContext::AddTilePieces(int32 TileX, int32 TileY, uint16 Tile, EPieces How)
	{
		constexpr int32 Half = TileUnits / 2;
		for (int32 Quarter = 0; Quarter < 4; ++Quarter)
		{
			const bool bRight = (Quarter & 1) != 0;
			const bool bLower = Quarter >= 2;
			FParticle* Piece = TakeParticle(*this, ParticleKind::FirstTilePiece + static_cast<uint8>(How));
			if (Piece == nullptr)
			{
				return;
			}
			Piece->X = TileX * TileUnits + (bRight ? Half : 0);
			Piece->Y = TileY * TileUnits + (bLower ? Half : 0);
			Piece->Data[0] = static_cast<uint8>(Quarter);
			Piece->Tile = Tile;
			if (How == EPieces::FlyApart)
			{
				const int32 Aside = static_cast<int32>(Random() & 0x7fff) * 2;
				Piece->SpeedX = bRight ? Aside : -Aside;
			}
			else
			{
				Piece->SpeedX = static_cast<int32>(Random() & 0x1fff);
			}
			Piece->SpeedY = bLower ? static_cast<int32>(Random() & 0x7fff) * 2 : 0;
		}
	}

	namespace
	{
		/** Unpacks a frame's picture, 0 where nothing is. */
		void UnpackPicture(const FStepContext& C, const FLoadedFrame& Frame, std::vector<uint8>& Pixels)
		{
			const FAnimationSet& Set = C.World.Bank.SetOf(Frame);
			const FSprite& Sprite = Set.Sprites[Frame.Sprite];
			// A splinter takes pixels from the two rows below its own as well.
			Pixels.assign(static_cast<std::size_t>(Frame.Width) * (Frame.Height + 3u) + 3, 0);
			for (int32 Row = 0; Row < Frame.Height; ++Row)
			{
				Set.EachRun(Sprite, Row, [&](int32 Start, std::span<const uint8> Run)
				{
					std::copy(Run.begin(), Run.end(), Pixels.begin() + Row * Frame.Width + Start);
				});
			}
		}

		/** Where another picture is shown for one, its pixels have the colours that this has there. */
		void PaintAsDrawn(const FAnimationBank& Bank, const FLoadedFrame& Frame, const FLoadedFrame& Drawn, std::vector<uint8>& Pixels)
		{
			const FAnimationSet& Set = Bank.SetOf(Drawn);
			const int32 Aside = Drawn.Hot.X - Frame.Hot.X;
			const int32 Below = Drawn.Hot.Y - Frame.Hot.Y;
			for (int32 Row = std::max(-Below, 0); Row < std::min<int32>(Drawn.Height, Frame.Height - Below); ++Row)
			{
				Set.EachRun(Set.Sprites[Drawn.Sprite], Row, [&](int32 Start, std::span<const uint8> Run)
				{
					for (int32 X = std::max(Start + Aside, 0); X < std::min(Start + Aside + static_cast<int32>(Run.size()), int32{Frame.Width}); ++X)
					{
						uint8& Own = Pixels[static_cast<std::size_t>((Row + Below) * Frame.Width + X)];
						const uint8 Shown = Run[static_cast<std::size_t>(X - Start - Aside)];
						Own = Own != 0 && Shown != 0 ? Shown : Own;
					}
				});
			}
		}

		/** Gives a splinter up to nine pixels of the picture around the one it comes from. */
		void CutSplinter(FStepContext& C, FParticle& Splinter, uint8 Colour, const uint8* From, std::size_t Width)
		{
			const uint8 Size = C.Random() & 3;
			Splinter.Shape = Size;
			Splinter.Data[0] = Colour;
			if (Size == 0)
			{
				return;
			}
			if (Size == 1)
			{
				Splinter.Data[1] = From[1];
				Splinter.Data[2] = From[Width];
				Splinter.Data[3] = From[Width + 1];
				return;
			}
			const uint32 Chosen = C.Random();
			for (std::size_t Index = 1; Index < Splinter.Data.size(); ++Index)
			{
				if ((Chosen >> Index & 1) != 0)
				{
					Splinter.Data[Index] = From[Index / 3 * Width + Index % 3];
				}
			}
		}
	}

	void BreakToSplinters(FStepContext& C, int32 Index, ESplinters How)
	{
		constexpr int32 PixelsPerSplinter = 16;
		constexpr int32 MostTries = 16;
		const FObject& O = C.Object(Index);
		const FLoadedFrame& Frame = C.FrameOf(O);
		const int32 Size = Frame.Width * Frame.Height;
		if (O.Frame <= 0 || Size == 0)
		{
			return;
		}
		std::vector<uint8>& Pixels = C.Out.Scratch;
		UnpackPicture(C, Frame, Pixels);
		if (const FLoadedFrame& Drawn = C.World.Bank.Drawn(O.Frame); Drawn.LoadedSet != Frame.LoadedSet)
		{
			PaintAsDrawn(C.World.Bank, Frame, Drawn, Pixels);
		}
		const int32 Left = O.Direction < 1 ? O.X - (Frame.Hot.X + Frame.Width) * Pixel : O.X + Frame.Hot.X * Pixel;
		for (int32 Splinters = std::max(Size / PixelsPerSplinter, 1); Splinters > 0; --Splinters)
		{
			FParticle* Splinter = TakeParticle(C, 0);
			if (Splinter == nullptr)
			{
				return;
			}
			int32 Place = 0;
			uint8 Colour = 0;
			for (int32 Try = 1; Colour == 0; ++Try)
			{
				Place = ThrowLibraryDice(C.S.SplinterDice) % Size;
				Colour = Pixels[static_cast<std::size_t>(Place)];
				if (Try > MostTries)
				{
					return;
				}
			}
			uint8* const From = Pixels.data() + Place;
			*From = 0;
			const int32 Column = Place % Frame.Width;
			Splinter->X = (O.Direction < 0 ? Frame.Width - Column : Column) * Pixel + Left;
			Splinter->Y = (Place / Frame.Width + Frame.Hot.Y) * Pixel + O.Y;
			if (How == ESplinters::Burn)
			{
				Splinter->SpeedY = static_cast<int32>(C.Random() & 0x7fff);
				Splinter->Kind = ParticleKind::Ember;
				Splinter->Shape = C.Random() & 3;
				Splinter->Data[0] = FirstEmberColour;
				if ((C.Random() & 7) == 1)
				{
					AddSmoke(C, Splinter->X, Splinter->Y - Pixel);
				}
			}
			else
			{
				const int32 Force = How == ESplinters::Fall ? 4 : 8;
				Splinter->SpeedX = (static_cast<int32>(C.Random() & 0x7fff) - 0x3fff) * Force;
				Splinter->SpeedY = (-0x4000 - static_cast<int32>(C.Random() & 0x7fff)) * Force;
				Splinter->Kind = ParticleKind::Splinter;
				if (How == ESplinters::FlyFar)
				{
					Splinter->Shape = C.Random() & 3;
				}
				CutSplinter(C, *Splinter, Colour, From, Frame.Width);
			}
		}
	}

	void StepParticles(FStepContext& C)
	{
		for (int32 Index = 0; Index < FPlayState::MostParticles; ++Index)
		{
			FParticle& Particle = C.S.Particles[static_cast<std::size_t>(Index)];
			const bool bUnseen = C.S.bParticlesShown && !Particle.bWasSeen;
			if (Particle.Kind != 0 && (bUnseen || !StepParticle(C, Particle, Index)))
			{
				Free(C, Index);
			}
			Particle.bWasSeen = false;
		}
		C.S.bParticlesShown = false;
	}

	void SeeParticles(FStepContext& C, const FPlayer& P)
	{
		C.S.bParticlesShown = true;
		for (FParticle& Particle : C.S.Particles)
		{
			// Smoke that came up during the steps, in a place already passed, still counts as new.
			Particle.bWasSeen |= Particle.Kind != 0 && IsInSight(C, Particle, P);
		}
	}
}
