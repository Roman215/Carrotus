#include "Jazz2/Picture/LetterPictures.h"
#include "Jazz2/Picture/ViewContext.h"
#include "Jazz2/Play/StepContext.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr uint32 FirstKey = 0x60000000;
		/** A number has one for each digit. */
		constexpr uint32 KeysEach = 16;

		/** Puts what a particle shows where it is, on its way from where it was. */
		class FParticleItems
		{
		public:
			FParticleItems(const FViewContext& InC, const FParticle& InParticle, uint32 InKey)
				: C(InC)
				, Particle(InParticle)
				, Key(InKey)
			{
			}

			void Place(FFrameItem& Item, int32 Across, int32 Down)
			{
				Item.X = Particle.X;
				Item.Y = Particle.Y;
				Item.OffsetX = Across;
				Item.OffsetY = Down;
				Item.bFromCorner = true;
				Item.Key = Key;
			}

			void Fill(FInk Ink, int32 Across, int32 Down, int32 Width, int32 Height = 1) { Place(C.AddFill(ViewLayer::Things, Ink, Width, Height), Across, Down); }

			/** The blots that embers and smoke are: from a single pixel to one of five by three without its corners. */
			void Blot(FInk Ink, uint8 Size)
			{
				switch (Size & 3)
				{
				case 0:
					Fill(Ink, 0, 0, 1);
					break;
				case 1:
					Fill(Ink, 0, 0, 2);
					break;
				case 2:
					Fill(Ink, 0, 0, 2, 2);
					break;
				default:
					Fill(Ink, 0, 0, 3);
					Fill(Ink, -1, 1, 5);
					Fill(Ink, 0, 2, 3);
					break;
				}
			}

			/** One pixel, or a square of two or three whose number 0 is clear but for the first. */
			void Splinter()
			{
				const int32 Side = std::min<int32>(Particle.Shape, 2) + 1;
				if (Side == 1)
				{
					Fill(FInk::Solid(Particle.Data[0]), 0, 0, 1);
					return;
				}
				if (Particle.Data[0] == 0)
				{
					Fill(FInk::Solid(0), 0, 0, 1);
				}
				const FSheetPicture Picture = C.Images.AddOfStep(Side, Side, std::span(Particle.Data).first(static_cast<std::size_t>(Side * Side)), 0);
				if (Picture.Image != FFrameItem::None)
				{
					Place(C.Add(ViewLayer::Things, Picture), 0, 0);
				}
			}

			/** A dot and the next ones on the way it has come. */
			void Spark()
			{
				constexpr int32 Dots = 4;
				constexpr int32 Apart = 2;
				FInk Ink = FInk::Solid(Particle.Data[0]);
				Ink.Own = 3;
				Ink.Below = 1;
				for (int32 Dot = 0; Dot < Dots; ++Dot)
				{
					Fill(Ink, 0, 0, 1);
					FFrameItem& Item = C.Frame.Items.back();
					Item.X -= Particle.SpeedX * Apart * Dot;
					Item.Y -= Particle.SpeedY * Apart * Dot;
					Item.Key += static_cast<uint32>(Dot) << 16;
				}
			}

			void Snowflake()
			{
				constexpr int32 SnowSet = 0x55;
				const int32 Number = C.Bank.Animation(C.Bank.First(SnowSet)).FirstFrame + Particle.Data[0];
				const FLoadedFrame& Frame = C.Bank.Drawn(Number);
				Place(C.Add(ViewLayer::Things, C.Images.Sprite(Number)), Frame.Hot.X, Frame.Hot.Y);
			}

			void Points()
			{
				const std::string_view Digits(reinterpret_cast<const char*>(Particle.Data.data()), Particle.Data.size());
				FLetters(C, EFont::Small, Key).WriteAt(Particle.X, Particle.Y, Digits.substr(0, Digits.find('\0')));
			}

			/** A quarter of a tile. */
			void TilePiece()
			{
				constexpr int32 Half = TileSize / 2;
				const bool bFlipped = (Particle.Tile & TileWord::Flipped) != 0;
				const bool bRight = (Particle.Data[0] & 1) != 0;
				FFrameItem& Item = C.Add(ViewLayer::Things, C.Images.Tile(Particle.Tile & TileWord::NumberMask));
				Item.bMirrored = bFlipped;
				Item.Source = {bRight != bFlipped ? Half : 0, (Particle.Data[0] & 2) != 0 ? Half : 0, Half, Half};
				Place(Item, 0, 0);
			}

		private:
			const FViewContext& C;
			const FParticle& Particle;
			uint32 Key;
		};

		FInk HalfOf(uint8 Number)
		{
			FInk Ink = FInk::Solid(Number);
			Ink.Own = 2;
			Ink.Below = 2;
			return Ink;
		}
	}

	void AddParticles(const FViewContext& C)
	{
		const FPlayer& P = C.Player();
		const FBox Seen = C.Seen();
		for (std::size_t Index = 0; Index < C.State.Particles.size(); ++Index)
		{
			const FParticle& Particle = C.State.Particles[Index];
			// Pieces of tiles reach furthest from their places.
			const int32 X = (Particle.X - P.CameraX) / Pixel;
			const int32 Y = (Particle.Y - P.CameraY) / Pixel;
			if (Particle.Kind == 0 || X < -TileSize || Y < -TileSize || X > Seen.Width + TileSize || Y > Seen.Height + TileSize)
			{
				continue;
			}
			FParticleItems Items(C, Particle, FirstKey + (uint32{Particle.Kind} << 20) + static_cast<uint32>(Index) * KeysEach);
			switch (Particle.Kind)
			{
			case ParticleKind::Splinter:
				Items.Splinter();
				break;
			case ParticleKind::Ember:
				Items.Blot(FInk::Solid(Particle.Data[0]), Particle.Shape);
				break;
			case ParticleKind::Smoke:
			{
				FInk Ink = HalfOf(Particle.Data[0]);
				Ink.Colours = C.Colours.Find(EColours::Smoke);
				// Its size goes by its colour, whatever its shape says.
				Items.Blot(Ink, Particle.Data[0]);
				break;
			}
			case ParticleKind::Drip:
				Items.Fill(HalfOf(Particle.Data[0]), 0, 0, 1);
				// Only what is seen takes numbers from those that all pictures share.
				if (X >= 0 && Y >= 0 && X < Seen.Width - 4 && Y < Seen.Height - 3)
				{
					const auto Aside = static_cast<int32>(C.Luck.Next() & 1);
					const int32 Down = (C.Luck.Next() & 1) == 0 ? 1 : 0;
					Items.Fill(HalfOf(Particle.Data[0]), Aside, Down, 1);
				}
				break;
			case ParticleKind::Spark:
				Items.Spark();
				break;
			case ParticleKind::Points:
				Items.Points();
				break;
			case ParticleKind::Snowflake:
				Items.Snowflake();
				break;
			default:
				if (Particle.Kind >= ParticleKind::FirstTilePiece)
				{
					Items.TilePiece();
				}
				break;
			}
		}
	}
}
