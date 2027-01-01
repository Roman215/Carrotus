#include "FirstJazzPictures.h"
#include "PaintedPictures.h"

#include <algorithm>

namespace Carrotus::Guests
{
	namespace
	{
		FPainted PictureOf(const Jazz1::FPlayWorld& Level, uint16 Sprite, int32 X, int32 Y)
		{
			const Jazz1::FSprite& Shown = Level.Sprites.Sprites[Sprite];
			const FBox Box = Shown.ShownBox();
			return Trimmed({{X + Box.X, Y + Box.Y, Box.Width, Box.Height}, Shown.ShownPixels()});
		}

		FPainted InItsMiddle(FPainted Painted)
		{
			Painted.Box.X = -Painted.Box.Width / 2;
			Painted.Box.Y = -Painted.Box.Height / 2;
			return Painted;
		}

		class FArmsPainter
		{
		public:
			FArmsPainter(std::size_t InFirstColour, Jazz2::FAnimationSet& InSet) : FirstColour(InFirstColour), Set(InSet) {}

			void Begin()
			{
				constexpr int32 PicturesASecond = 10;
				Set.Animations.push_back({static_cast<uint16>(Set.Sprites.size()), 0, PicturesASecond});
			}

			void Add(const FPainted& Painted)
			{
				Jazz2::FSprite Sprite = Pack(Painted, FirstColour, Set);
				Sprite.Hot = {static_cast<int16>(Painted.Box.X), static_cast<int16>(Painted.Box.Y)};
				Set.Sprites.push_back(Sprite);
				++Set.Animations.back().Count;
			}

		private:
			std::size_t FirstColour;
			Jazz2::FAnimationSet& Set;
		};
	}

	void PaintArms(const Jazz1::FPlayWorld& Level, uint8 BlastAnimation, std::size_t FirstColour, Jazz2::FFirstJazz& Jazz)
	{
		FArmsPainter Painter(FirstColour, Jazz.Set);
		for (std::size_t Number = 0; Number < Jazz.Weapons.size(); ++Number)
		{
			const Jazz1::FShotKind& Kind = Level.Level.ShotKinds[Number];
			// Each has the same shots once for either side.
			const auto ToRight = std::ranges::find_if(Kind.SpeedsX, [](int8 Speed) { return Speed > 0; });
			const auto Barrel = static_cast<std::size_t>(ToRight - Kind.SpeedsX.begin()) % Kind.Sprites.size();
			const FPainted Shot = InItsMiddle(PictureOf(Level, Kind.Sprites[Barrel], 0, 0));
			Painter.Begin();
			Painter.Add(Shot);
			Painter.Begin();
			Painter.Add(InItsMiddle(TurnedUp(Shot)));
		}
		for (const uint8 Effect : {Level.Level.ShotKinds[0].HitAnimation, BlastAnimation})
		{
			const Jazz1::FAnimation& Looks = Level.Level.Animations[Effect];
			Painter.Begin();
			for (std::size_t Frame = 0; Frame < Looks.FrameCount; ++Frame)
			{
				Painter.Add(PictureOf(Level, Looks.Sprites[Frame], Looks.Columns[Frame] * Jazz1::PixelsPerColumn, Looks.Rows[Frame]));
			}
		}
	}
}
