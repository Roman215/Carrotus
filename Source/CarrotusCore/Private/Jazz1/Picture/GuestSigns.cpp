#include "Jazz1/Picture/GuestSigns.h"

#include "Jazz1/Picture/SmallPortrait.h"
#include "Jazz1/Play/Objects.h"

#include <algorithm>
#include <cstdlib>
#include <limits>
#include <set>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int32 BlockSize = FBlocks::Size;

		/** Pixels of a picture row by row, to paint into. */
		struct FCanvas
		{
			int32 Width = 0;
			std::vector<uint8> Pixels;

			uint8& At(int32 X, int32 Y) { return Pixels[static_cast<std::size_t>(Y * Width + X)]; }

			void Fill(const FBox& Box, uint8 Number)
			{
				for (int32 Y = Box.Y; Y < Box.Y + Box.Height; ++Y)
				{
					std::fill_n(&At(Box.X, Y), Box.Width, Number);
				}
			}

			/** Whether a fifth of a box or more is of one number. */
			bool HasMuchOf(uint8 Number, const FBox& Box)
			{
				int32 Count = 0;
				for (int32 Y = Box.Y; Y < Box.Y + Box.Height; ++Y)
				{
					const uint8* const Row = &At(Box.X, Y);
					Count += static_cast<int32>(std::count(Row, Row + Box.Width, Number));
				}
				return Count * 5 >= Box.Width * Box.Height;
			}
		};

		/** Those that the events of a kind show. */
		std::set<std::size_t> SpritesOf(const FLevel& Level, uint8 Kind)
		{
			std::set<std::size_t> Sprites;
			for (const FEvent& Event : Level.Events)
			{
				if (Event.Kind == Kind)
				{
					const FAnimation& Shown = Level.Animations[Event.AnimationLeft];
					Sprites.insert(Shown.Sprites.begin(), Shown.Sprites.begin() + std::min<int32>(Shown.FrameCount, FAnimation::MaxFrames));
				}
			}
			return Sprites;
		}

		/** Whose face it is, and which of a frame's sets of colours it is painted by. */
		struct FFace
		{
			const FGuestPortrait& Portrait;
			const FColourSet& Colours;
			uint8 Set = 0;
		};

		/** Paints a face into the pictures of a level. */
		class FSignPainter
		{
		public:
			FSignPainter(const FPlayWorld& InWorld, const FFace& InWhose, FImageSheet& InSheet, FLevelImages& InLooks)
				: World(InWorld), Whose(InWhose), Sheet(InSheet), Looks(InLooks) {}

			void PaintBoards()
			{
				constexpr uint8 White = 0;
				// All that Jazz's face takes of the board: what is within its frame, and the row above where he has an ear.
				constexpr FBox Board{3, 5, 22, 17};
				constexpr FBox EarTip{8, 4, 12, 1};
				constexpr int32 MiddleOfBoard = 14;
				// All within the frame, the tips of the ears too.
				constexpr int32 Rows = 18;
				constexpr int32 Top = 4;
				for (const std::size_t Number : BlocksOfSigns())
				{
					FCanvas Sign{BlockSize, Sheet.Copy(Looks.Blocks[Number])};
					// Some stand in front of something else.
					if (Sign.HasMuchOf(White, Board))
					{
						Sign.Fill(Board, White);
						Sign.Fill(EarTip, White);
						Looks.Blocks[Number] = Sheet.Add(BlockSize, BlockSize, Sign.Pixels);
						Looks.Boards[Number] = true;
					}
				}
				const FGuestPortrait Face = Small(Rows);
				Looks.Face = {Sheet.Add(Face.Width, Face.Height, Face.Pixels), Face.Clear, Whose.Set};
				Looks.FacePlace = {MiddleOfBoard - Face.Width / 2, Top, Face.Width, Face.Height};
			}

			void PaintLives()
			{
				for (const std::size_t Number : SpritesOf(World.Level, ObjectKind::Life))
				{
					if (const FSprite& Jazz = World.Sprites.Sprites[Number]; !Jazz.Pixels.empty())
					{
						Looks.Sprites[Number] = AddSprite(Sheet, PaintLife(Jazz));
						Looks.Sprites[Number].Colours = Whose.Set;
					}
				}
			}

			/** It hangs in the first world alone and is two blocks high, with the picture across both of them. */
			void PaintPoster()
			{
				constexpr int32 WorldWithPosters = 0;
				constexpr std::array<std::size_t, 2> Halves{0x2b, 0x35};
				constexpr uint8 Paper = 1;
				constexpr FBox Picture{3, 25, 27, 22};
				if (World.World != WorldWithPosters)
				{
					return;
				}
				FCanvas Poster{BlockSize, Sheet.Copy(Looks.Blocks[Halves[0]])};
				const std::vector<uint8> Lower = Sheet.Copy(Looks.Blocks[Halves[1]]);
				Poster.Pixels.insert(Poster.Pixels.end(), Lower.begin(), Lower.end());
				if (!Poster.HasMuchOf(Paper, Picture))
				{
					return;
				}
				Poster.Fill(Picture, Paper);
				const FGuestPortrait Face = Small(Picture.Height - 1);
				const int32 Left = Picture.X + (Picture.Width - Face.Width) / 2;
				ForEachPixel(Face, [&](int32 X, int32 Y, uint8 Number) { Poster.At(Left + X, Picture.Y + 1 + Y) = InPrint(Number); });
				for (std::size_t Half = 0; Half < Halves.size(); ++Half)
				{
					Looks.Blocks[Halves[Half]] = Sheet.Add(BlockSize, BlockSize, std::span(Poster.Pixels).subspan(Half * Lower.size(), Lower.size()));
				}
			}

		private:
			FGuestPortrait Small(int32 Rows) const { return MakeSmaller(Whose.Portrait, Whose.Colours, Rows); }

			template <typename TDo>
			static void ForEachPixel(const FGuestPortrait& Face, TDo Do)
			{
				for (int32 Y = 0; Y < Face.Height; ++Y)
				{
					for (int32 X = 0; X < Face.Width; ++X)
					{
						if (const uint8 Number = Face.At(X, Y); Number != Face.Clear)
						{
							Do(X, Y, Number);
						}
					}
				}
			}

			/** Those that checkpoints and a level's end stand in front of. */
			std::set<std::size_t> BlocksOfSigns() const
			{
				std::set<std::size_t> Blocks;
				for (const uint16 Word : World.Level.Grid)
				{
					const uint8 Kind = World.Level.Events[static_cast<std::size_t>((Word & Tile::EventMask) >> 8)].Kind;
					const std::size_t Block = Word & Tile::BlockMask;
					if ((Kind == ObjectKind::Checkpoint || Kind == ObjectKind::EndSign) && Block < Looks.Blocks.size())
					{
						Blocks.insert(Block);
					}
				}
				return Blocks;
			}

			/** As large as Jazz's, with light around it as every thing to take has it: hardly any at its left, and much at its right. */
			FSprite PaintLife(const FSprite& Jazz) const
			{
				constexpr int32 Darkest = 14;
				constexpr int32 Brightest = 52;
				const int32 Width = Jazz.Columns * PixelsPerColumn;
				const FGuestPortrait Face = Small(Jazz.Rows - 2);
				const int32 Left = (Width - Face.Width) / 2;
				FSprite Life = Jazz;
				Life.Larger = nullptr;
				std::ranges::fill(Life.Pixels, FSprite::Clear);
				const auto Put = [&](int32 X, int32 Y, uint8 Number)
				{
					if (Left + X >= 0 && Left + X < Width)
					{
						Life.Pixels[static_cast<std::size_t>((Y + 1) * Width + Left + X)] = Number;
					}
				};
				ForEachPixel(Face,
					[&](int32 X, int32 Y, uint8)
					{
						for (const auto& [Aside, Down] : {std::array{-1, 0}, std::array{1, 0}, std::array{0, -1}, std::array{0, 1}})
						{
							Put(X + Aside, Y + Down, GreyOf(Darkest + (Brightest - Darkest) * (X + Aside + 1) / (Face.Width + 1)));
						}
					});
				ForEachPixel(Face, Put);
				return Life;
			}

			/** Among the numbers that figures are painted in: the others the first game has a use for. */
			uint8 GreyOf(int32 Shade) const
			{
				constexpr std::size_t FirstOfFigures = 0x10;
				constexpr std::size_t EndOfFigures = 0x60;
				int32 Least = std::numeric_limits<int32>::max();
				std::size_t Found = FirstOfFigures;
				for (std::size_t Number = FirstOfFigures; Number < EndOfFigures; ++Number)
				{
					const FColour& Colour = Whose.Colours[Number];
					const int32 Off = std::abs(Colour[0] - Shade) + std::abs(Colour[1] - Shade) + std::abs(Colour[2] - Shade);
					if (Off < Least)
					{
						Least = Off;
						Found = Number;
					}
				}
				return static_cast<uint8>(Found);
			}

			/** One of the level's greys, which go from white, 0, to nearly black, 15. */
			uint8 InPrint(uint8 Number) const
			{
				constexpr int32 Lightest = 2;
				constexpr int32 Darkest = 15;
				constexpr int32 Shades = 63;
				const FColour& Colour = Whose.Colours[Number];
				const int32 Light = (Colour[0] * 30 + Colour[1] * 59 + Colour[2] * 11) / 100;
				// Red would be all but black in it.
				const int32 Seen = (Light + std::ranges::max(Colour)) / 2;
				return static_cast<uint8>(Lightest + (Shades - Seen) * (Darkest - Lightest) / Shades);
			}

			const FPlayWorld& World;
			const FFace Whose;
			FImageSheet& Sheet;
			FLevelImages& Looks;
		};

		/** What is painted of a sprite, without the rim of light that all things to take have. */
		FGuestPortrait WithoutRim(const FSprite& Sprite)
		{
			/** Up to here are the greys that rims are painted in. */
			constexpr int16 LastOfRim = 15;
			constexpr uint8 Clear = 0xff;
			const FBox Box = Sprite.ShownBox();
			const std::vector<int16>& Pixels = Sprite.ShownPixels();
			const auto At = [&](int32 X, int32 Y) { return X >= 0 && X < Box.Width && Y >= 0 && Y < Box.Height ? Pixels[static_cast<std::size_t>(Y * Box.Width + X)] : FSprite::Clear; };
			const auto IsOfFace = [&](int32 X, int32 Y)
			{
				const bool bIsAtEdge = At(X - 1, Y) == FSprite::Clear || At(X + 1, Y) == FSprite::Clear || At(X, Y - 1) == FSprite::Clear || At(X, Y + 1) == FSprite::Clear;
				return At(X, Y) != FSprite::Clear && (At(X, Y) > LastOfRim || !bIsAtEdge);
			};
			int32 Left = Box.Width;
			int32 Top = Box.Height;
			int32 Right = 0;
			int32 Bottom = 0;
			for (int32 Place = 0; Place < Box.Width * Box.Height; ++Place)
			{
				if (const int32 X = Place % Box.Width, Y = Place / Box.Width; IsOfFace(X, Y))
				{
					Left = std::min(Left, X);
					Top = std::min(Top, Y);
					Right = std::max(Right, X + 1);
					Bottom = std::max(Bottom, Y + 1);
				}
			}
			FGuestPortrait Face{std::max(Right - Left, 0), std::max(Bottom - Top, 0), {}, Clear};
			for (int32 Place = 0; Place < Face.Width * Face.Height; ++Place)
			{
				const int32 X = Left + Place % Face.Width;
				const int32 Y = Top + Place / Face.Width;
				Face.Pixels.push_back(IsOfFace(X, Y) ? static_cast<uint8>(At(X, Y)) : Clear);
			}
			return Face;
		}
	}

	FLevelImages ShowGuestOnSigns(const FPlayWorld& World, const IGuest& Guest, FPlayImages& Images)
	{
		FLevelImages Looks = Images.Level;
		if (Guest.Portrait().IsThere())
		{
			FSignPainter Painter(World, {Guest.Portrait(), Guest.Colours(), IGuest::OwnColours}, Images.Sheet, Looks);
			Painter.PaintBoards();
			Painter.PaintLives();
			Painter.PaintPoster();
		}
		return Looks;
	}

	FLevelImages ShowHeroOnSigns(const FPlayWorld& World, const FHeroLook& Hero, const FColourSet& Colours, FPlayImages& Images)
	{
		/** Another life: every world has it, though not every level does. */
		constexpr std::size_t LifeSprite = 102;
		FLevelImages Looks = Images.Level;
		for (const uint8 Kind : {ObjectKind::Life, ObjectKind::Checkpoint, ObjectKind::EndSign})
		{
			for (const std::size_t Number : SpritesOf(World.Level, Kind))
			{
				if (const auto Own = Hero.Sprites.find(Number); Own != Hero.Sprites.end())
				{
					Looks.Sprites[Number] = AddSprite(Images.Sheet, Own->second);
					Looks.Sprites[Number].Colours = IGuest::HeroColours;
				}
			}
		}
		const auto Life = Hero.Sprites.find(LifeSprite);
		const FGuestPortrait Portrait = Life != Hero.Sprites.end() ? WithoutRim(Life->second) : FGuestPortrait{};
		if (Portrait.IsThere())
		{
			const FColourSet InLevel = Hero.Colours.In(Colours);
			FSignPainter Painter(World, {Portrait, InLevel, IGuest::HeroColours}, Images.Sheet, Looks);
			Painter.PaintBoards();
			Painter.PaintPoster();
		}
		return Looks;
	}
}
