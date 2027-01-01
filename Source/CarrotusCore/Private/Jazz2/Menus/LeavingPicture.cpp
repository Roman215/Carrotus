#include "LeavingPicture.h"

#include "Foundation/FixedSine.h"
#include "Jazz2/Formats/ByteReader.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 TilesOfPage = 300;
		/** The pages before this one told how to order the game, and are never shown any more. */
		constexpr int32 FirstTile = 10 * TilesOfPage;
		constexpr int32 FirstDisc = 23 * TilesOfPage;
		constexpr int32 DiscCount = 24;
		constexpr int32 PointsAcross = FLeavingPicture::Width / 2;
		constexpr uint8 GroundColours = 0xc0;
		constexpr int32 GroundColourCount = 0x20;

		/** The names: what they are drawn in, and the ground they stand on. */
		constexpr uint8 NameColours = 0x90;
		constexpr uint8 NameGround = 0x63;

		template <typename T>
		bool Take(TResult<T> From, T& To)
		{
			const bool bRead = static_cast<bool>(From);
			if (bRead)
			{
				To = std::move(From.Value());
			}
			return bRead;
		}
	}

	TResult<FLeavingPicture> FLeavingPicture::Read(const FDataLibrary& Data, const FProgramTables& Tables)
	{
		constexpr std::size_t MixedSize = 0x1000;
		constexpr int32 SilkWidth = 256;
		constexpr int32 SilkHeight = 128;
		constexpr int32 NamesWidth = 320;
		constexpr int32 LeastNames = 600;
		FLeavingPicture Made;
		std::vector<uint8> PlaceBytes;
		std::vector<uint8> ColourBytes;
		const bool bRead = Take(Data.Read("Tiles.Offset"), PlaceBytes) && Take(Data.Read("Tiles.Order"), Made.Tiles) && Take(Data.Read("Order.ShadeLUT"), Made.Mixed)
			&& Take(Data.Read("Order.Colors"), ColourBytes) && Take(ReadPicture(Data, "Picture.OrderTexture128x128"), Made.Silk)
			&& Take(ReadPicture(Data, "Picture.CreditsEaster"), Made.Names) && Take(ReadColours(Data, "Credits.Palette"), Made.Picture.Colours);
		Made.Places.resize(PlaceBytes.size() / sizeof(int32));
		FByteReader PlaceReader(PlaceBytes);
		std::ranges::generate(Made.Places, [&] { return PlaceReader.S32(); });
		FByteReader ColourReader(ColourBytes);
		for (FColour& Colour : Made.OfGround)
		{
			std::ranges::generate(Colour, [&] { return ColourReader.U8(); });
		}
		if (!bRead || !ColourReader.Ok() || Made.Places.size() < FirstDisc + DiscCount || Made.Mixed.size() < MixedSize || Made.Silk.Width * Made.Silk.Height < SilkWidth * SilkHeight
			|| Made.Names.Width != NamesWidth || Made.Names.Height < LeastNames)
		{
			return MakeError("the picture at the program's end is not as it should be");
		}
		Made.Fade = Tables.CreditsFade;
		Made.Ground.resize(static_cast<std::size_t>(Width / 2 * (Height / 2)));
		Made.Picture.Width = Width;
		Made.Picture.Height = Height;
		Made.Picture.Pixels.resize(static_cast<std::size_t>(Width * Height));
		constexpr int32 NameColourCount = 0x40;
		for (int32 Index = 0; Index < NameColourCount; ++Index)
		{
			constexpr FColour Green{0, 199, 87};
			constexpr int32 DarkAt = 47;
			const auto Darker = [Index](uint8 Part) { return static_cast<uint8>(Part * (DarkAt - Index) / DarkAt); };
			Made.Picture.Colours[static_cast<std::size_t>(NameColours + Index)] = {0, Darker(Green[1]), Darker(Green[2])};
		}
		return Made;
	}

	const FScreenPicture& FLeavingPicture::Show(int32 Shown, int32 Left)
	{
		constexpr int32 MillisecondsPerLine = 50;
		constexpr int32 LinesBefore = 190;
		constexpr int32 MillisecondsPerDisc = 50;
		constexpr int32 NamesLeft = 160;
		constexpr int32 NamesTop = 256;
		constexpr int32 NamesRight = 480;
		constexpr int32 NamesBottom = 448;
		StepGround(Shown / MillisecondsPerLine);
		MixColours(Left);
		FTile Tile;
		for (int32 Index = 0; Index < TilesOfPage; ++Index)
		{
			const int32 X = Index * TileSide % Width;
			const int32 Y = Index * TileSide / Width * TileSide;
			if (X >= NamesLeft && X < NamesRight && Y >= NamesTop && Y < NamesBottom)
			{
				FillWithNames(Tile, X - NamesLeft, Y - NamesTop, Shown / MillisecondsPerLine - LinesBefore);
			}
			else
			{
				FillWithGround(Tile, X, Y);
				Put(Tile, FirstTile + Index);
			}
			if (Left > 0)
			{
				Put(Tile, FirstDisc + std::clamp((Left - X - Y) / MillisecondsPerDisc, 0, DiscCount - 1));
			}
			for (int32 Row = 0; Row < TileSide; ++Row)
			{
				std::copy_n(Tile.begin() + Row * TileSide, TileSide, Picture.Pixels.begin() + (Y + Row) * Width + X);
			}
		}
		return Picture;
	}

	/** It turns slowly this way and that and comes nearer and goes, and each point goes a 16th of the way to what is there now. */
	void FLeavingPicture::StepGround(int32 Time)
	{
		constexpr int32 Far = 8000;
		constexpr int32 KeptOfSixteen = 15;
		const int32 Distance = Sine(Time * 2) / 32 + Far;
		const int32 Down = (Sine(Time) << 13) / Distance;
		const int32 Across = (Cosine(Time) << 13) / Distance;
		const int32 MiddleX = Sine(Time * 3) / 1024 + Width / 2;
		const int32 MiddleY = Cosine(Time * 3) / 1024 + Height / 2;
		const int32 FirstX = MiddleY * Across - MiddleX * Down;
		const int32 FirstY = -(MiddleX * Across + MiddleY * Down);
		for (int32 Row = 0; Row < Height; Row += 2)
		{
			for (int32 Column = 0; Column < Width; Column += TileSide)
			{
				// Within a tile it goes on from a quarter of the silk's pixels.
				constexpr int32 Quarters = ~0x3fff;
				constexpr int32 Mask = 0x7f;
				int32 X = (FirstX + Column * Down - Row * Across) & Quarters;
				int32 Y = (FirstY + Column * Across + Row * Down) & Quarters;
				uint8* Point = Ground.data() + Row / 2 * PointsAcross + Column / 2;
				for (int32 Each = 0; Each < TileSide / 2; ++Each, ++Point)
				{
					const uint8 There = Silk.Pixels[static_cast<std::size_t>((Y >> 16 & Mask) * 0x100 + (X >> 16 & Mask))];
					*Point = static_cast<uint8>((*Point * KeptOfSixteen + There) >> 4);
					X += Down * 2;
					Y += Across * 2;
				}
			}
		}
	}

	void FLeavingPicture::MixColours(int32 Left)
	{
		constexpr int32 DarkAfter = 1024;
		const int32 Light = DarkAfter - std::clamp(Left, 0, DarkAfter);
		for (int32 Index = 0; Index < GroundColourCount; ++Index)
		{
			FColour& Colour = Picture.Colours[static_cast<std::size_t>(GroundColours + Index)];
			for (std::size_t Part = 0; Part < Colour.size(); ++Part)
			{
				const int32 Dark = OfGround[1][Part] * Light / DarkAfter;
				const int32 Bright = OfGround[0][Part] * Light / DarkAfter;
				Colour[Part] = static_cast<uint8>((Dark * GroundColourCount + (Bright - Dark) * Index) / GroundColourCount);
			}
		}
	}

	void FLeavingPicture::FillWithGround(FTile& Tile, int32 X, int32 Y) const
	{
		for (int32 Row = 0; Row < TileSide; ++Row)
		{
			for (int32 Column = 0; Column < TileSide; ++Column)
			{
				const int32 Point = Ground[static_cast<std::size_t>((Y + Row) / 2 * PointsAcross + (X + Column) / 2)];
				const bool bIsOdd = Row % 2 != 0;
				const int32 Raised = bIsOdd ? (Column & 2) == 0 : (Column & 1) == 0;
				Tile[static_cast<std::size_t>(Row * TileSide + Column)] = static_cast<uint8>((bIsOdd ? Point >> 4 : Point >> 3) + GroundColours + Raised);
			}
		}
	}

	void FLeavingPicture::FillWithNames(FTile& Tile, int32 X, int32 Y, int32 Lines) const
	{
		constexpr int32 LinesLeftOut = 265;
		const int32 LinesAround = Names.Height;
		const int32 LineCount = LinesAround - LinesLeftOut;
		constexpr int32 WindowHeight = 192;
		constexpr int32 WholeLight = 32;
		for (int32 Row = 0; Row < TileSide; ++Row)
		{
			const int32 FromEdge = std::min(Y + Row, WindowHeight - 1 - Y - Row);
			const int32 Light = Fade[static_cast<std::size_t>(std::min<int32>(FromEdge, WholeLight))];
			const int32 Line = (Y + Row + 2 * LinesAround + Lines) % LinesAround;
			for (int32 Column = 0; Column < TileSide; ++Column)
			{
				const std::size_t Place = static_cast<std::size_t>(Line * Names.Width + X + Column);
				uint8 Number = Line < LineCount && Place < Names.Pixels.size() ? Names.Pixels[Place] : NameGround;
				if (Line < LineCount && Light < WholeLight)
				{
					const int32 Darker = std::max(Number - NameColours, 0) * Light / WholeLight;
					Number = static_cast<uint8>(Darker == 0 ? NameGround : NameColours + Darker);
				}
				Tile[static_cast<std::size_t>(Row * TileSide + Column)] = Number;
			}
		}
	}

	void FLeavingPicture::Put(FTile& Tile, int32 Number) const
	{
		constexpr int32 None = -1;
		const int32 Start = Places[static_cast<std::size_t>(Number)];
		if (Start == None)
		{
			return;
		}
		FByteReader Reader(Tiles, static_cast<std::size_t>(Start) + sizeof(uint32));
		std::span<uint8> Rest(Tile);
		int32 Tint = 0;
		const auto TintPixels = [&Tint](std::span<uint8> Pixels)
		{
			for (uint8& Pixel : Pixels)
			{
				Pixel = Tint != 0 ? static_cast<uint8>(Tint * 0x10 + 0xf - (Pixel >> 1 & 0xf)) : Pixel;
			}
		};
		while (Reader.Ok() && !Rest.empty())
		{
			enum class EKind : uint8
			{
				ShineThrough,
				Copy,
				Repeat,
				Skip,
			};
			constexpr std::size_t TintCount = 8;
			const uint8 Code = Reader.U8();
			const EKind Kind = static_cast<EKind>(Code >> 6);
			const std::size_t Count = Code & 0x3f;
			if (Kind == EKind::Repeat && Count <= TintCount)
			{
				Tint = static_cast<int32>(Count);
				continue;
			}
			if (Kind == EKind::ShineThrough && Count == 0)
			{
				return;
			}
			const std::span<uint8> Run = Rest.first(std::min(Count, Rest.size()));
			switch (Kind)
			{
			case EKind::ShineThrough:
				for (uint8& Pixel : Run)
				{
					const std::size_t Place = static_cast<std::size_t>(Reader.U8() * 0x100 + Pixel);
					Pixel = Place < Mixed.size() ? Mixed[Place] : Pixel;
				}
				TintPixels(Run);
				break;
			case EKind::Copy:
				std::ranges::generate(Run, [&] { return Reader.U8(); });
				break;
			case EKind::Repeat:
				std::ranges::fill(Run, Reader.U8());
				break;
			case EKind::Skip:
				TintPixels(Run);
				break;
			}
			Rest = Rest.subspan(Run.size());
		}
	}
}
