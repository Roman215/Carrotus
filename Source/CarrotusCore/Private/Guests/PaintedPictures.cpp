#include "PaintedPictures.h"

#include <algorithm>
#include <span>

namespace Carrotus::Guests
{
	FPainted Trimmed(const FPainted& Painted)
	{
		const int32 Across = Painted.Box.Width;
		const auto IsPainted = [&](int32 X, int32 Y) { return Painted.Pixels[static_cast<std::size_t>(Y * Across + X)] != Clear; };
		int32 Left = Across, Right = 0, Top = Painted.Box.Height, Bottom = 0;
		for (int32 Y = 0; Y < Painted.Box.Height; ++Y)
		{
			for (int32 X = 0; X < Across; ++X)
			{
				if (IsPainted(X, Y))
				{
					Left = std::min(Left, X);
					Right = std::max(Right, X + 1);
					Top = std::min(Top, Y);
					Bottom = std::max(Bottom, Y + 1);
				}
			}
		}
		FPainted Cut;
		if (Right <= Left)
		{
			return Cut;
		}
		Cut.Box = {Painted.Box.X + Left, Painted.Box.Y + Top, Right - Left, Bottom - Top};
		for (int32 Y = Top; Y < Bottom; ++Y)
		{
			const auto Row = Painted.Pixels.begin() + Y * Across;
			Cut.Pixels.insert(Cut.Pixels.end(), Row + Left, Row + Right);
		}
		return Cut;
	}

	FPainted OnTop(const FPainted& Below, const FPainted& Above)
	{
		const int32 Left = std::min(Below.Box.X, Above.Box.X);
		const int32 Top = std::min(Below.Box.Y, Above.Box.Y);
		FPainted Both;
		Both.Box = {Left, Top, std::max(Below.Box.X + Below.Box.Width, Above.Box.X + Above.Box.Width) - Left,
			std::max(Below.Box.Y + Below.Box.Height, Above.Box.Y + Above.Box.Height) - Top};
		Both.Pixels.assign(static_cast<std::size_t>(Both.Box.Width) * static_cast<std::size_t>(Both.Box.Height), static_cast<int16>(Clear));
		for (const FPainted* const Each : {&Below, &Above})
		{
			for (int32 Place = 0; Place < Each->Box.Width * Each->Box.Height; ++Place)
			{
				if (const int16 Number = Each->Pixels[static_cast<std::size_t>(Place)]; Number != Clear)
				{
					const int32 X = Each->Box.X - Left + Place % Each->Box.Width;
					const int32 Y = Each->Box.Y - Top + Place / Each->Box.Width;
					Both.Pixels[static_cast<std::size_t>(Y * Both.Box.Width + X)] = Number;
				}
			}
		}
		return Both;
	}

	FPainted Doubled(const FPainted& Painted)
	{
		FPainted Large;
		Large.Box = {Painted.Box.X * 2, Painted.Box.Y * 2, Painted.Box.Width * 2, Painted.Box.Height * 2};
		for (int32 Place = 0; Place < Large.Box.Width * Large.Box.Height; ++Place)
		{
			Large.Pixels.push_back(Painted.Pixels[static_cast<std::size_t>(Place / Large.Box.Width / 2 * Painted.Box.Width + Place % Large.Box.Width / 2)]);
		}
		return Large;
	}

	Jazz2::FSprite Pack(const FPainted& Painted, std::size_t FirstNumber, Jazz2::FAnimationSet& Set)
	{
		Jazz2::FSprite Sprite;
		Sprite.Width = static_cast<uint16>(Painted.Box.Width);
		Sprite.Height = static_cast<uint16>(Painted.Box.Height);
		Sprite.bTouchable = true;
		Sprite.FirstRow = static_cast<uint32>(Set.Rows.size());
		for (int32 Y = 0; Y < Painted.Box.Height; ++Y)
		{
			Set.Rows.push_back(static_cast<uint32>(Set.Codes.size()));
			const auto Row = std::span(Painted.Pixels).subspan(static_cast<std::size_t>(Y * Painted.Box.Width), Sprite.Width);
			for (std::size_t X = 0; X < Row.size();)
			{
				const bool bGap = Row[X] == Clear;
				std::size_t End = X;
				while (End < Row.size() && End - X < Jazz2::SpriteCode::CountMask && (Row[End] == Clear) == bGap)
				{
					++End;
				}
				Set.Codes.push_back(static_cast<uint8>((End - X) | (bGap ? 0 : Jazz2::SpriteCode::EndOfRow)));
				for (std::size_t Place = X; !bGap && Place < End; ++Place)
				{
					Set.Codes.push_back(static_cast<uint8>(FirstNumber + static_cast<std::size_t>(Row[Place])));
				}
				X = End;
			}
			Set.Codes.push_back(Jazz2::SpriteCode::EndOfRow);
		}
		return Sprite;
	}

	FPainted TurnedUp(const FPainted& Painted)
	{
		const FBox& Before = Painted.Box;
		FPainted Turned;
		Turned.Box = {Before.Y, -Before.X - Before.Width, Before.Height, Before.Width};
		for (int32 Y = 0; Y < Turned.Box.Height; ++Y)
		{
			for (int32 X = 0; X < Turned.Box.Width; ++X)
			{
				Turned.Pixels.push_back(Painted.Pixels[static_cast<std::size_t>(X * Before.Width + Before.Width - 1 - Y)]);
			}
		}
		return Turned;
	}
}
