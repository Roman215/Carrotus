#include "Jazz2/Formats/VideoFile.h"

#include "ByteReader.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr std::string_view Sign = "CineFeed";
		constexpr int32 LongestSide = 1024;

		/** Whether anything follows for a row; what does is the row as it was in the picture before. */
		constexpr int32 RowEnds = 0x80;
		constexpr int32 LongPiece = 0x81;
		constexpr int32 CopyBit = 0x80;
		constexpr int32 LongPlain = 0;
		/** Copying less than this would not have been worth its place. */
		constexpr int32 ShortestCopy = 22;
		/** Pieces come from up to so many rows above. */
		constexpr int32 RowsAbove = 127;
	}

	TResult<FVideo> FVideo::Open(std::span<const uint8> Bytes)
	{
		FByteReader Reader(Bytes);
		const std::string Found = Reader.Text(Sign.size());
		const uint32 FileSize = Reader.U32();
		// A checksum of the file's name.
		Reader.U32();
		FVideo Video;
		Video.Columns = Reader.S32();
		Video.Rows = Reader.S32();
		const uint16 BitsPerPixel = Reader.U16();
		Video.Milliseconds = Reader.U16();
		Video.Count = Reader.S32();
		// How large the streams' pieces become, and how large the largest is.
		Reader.Skip((StreamCount + 1) * sizeof(uint32));
		if (!Reader.Ok() || Found != Sign || FileSize != Bytes.size() || BitsPerPixel != 8)
		{
			return MakeError("this is no video");
		}
		if (Video.Columns <= 0 || Video.Columns > LongestSide || Video.Rows <= 0 || Video.Rows > LongestSide || Video.Milliseconds == 0)
		{
			return MakeError("a video of an unlikely size");
		}
		std::array<std::vector<uint8>, StreamCount> Packed;
		while (Reader.Ok() && !Reader.Rest().empty())
		{
			for (std::vector<uint8>& Stream : Packed)
			{
				const std::span<const uint8> Piece = Reader.Take(Reader.U32());
				Stream.insert(Stream.end(), Piece.begin(), Piece.end());
			}
		}
		if (!Reader.Ok())
		{
			return MakeError("the video ends too soon");
		}
		for (std::vector<uint8>& Stream : Packed)
		{
			Video.Streams.emplace_back(std::move(Stream));
		}
		Video.Picture.resize(static_cast<std::size_t>(Video.Columns) * static_cast<std::size_t>(Video.Rows));
		Video.Before = Video.Picture;
		return Video;
	}

	int32 FVideo::ReadNumber(EStream Stream, int32 ByteCount)
	{
		std::array<uint8, 2> Bytes{};
		if (!Read(Stream, std::span(Bytes).first(static_cast<std::size_t>(ByteCount))))
		{
			bDamaged = true;
			return 0;
		}
		return Bytes[0] | Bytes[1] << 8;
	}

	void FVideo::ReadColours()
	{
		std::array<uint8, 4 * std::tuple_size_v<FColourSet>> Bytes{};
		bDamaged = !Read(Plain, Bytes) || bDamaged;
		for (std::size_t Number = 0; Number < Set.size(); ++Number)
		{
			std::copy_n(Bytes.begin() + static_cast<std::ptrdiff_t>(4 * Number), Set[Number].size(), Set[Number].begin());
		}
	}

	bool FVideo::ReadRow(int32 Row)
	{
		const std::span<uint8> Line = std::span(Picture).subspan(static_cast<std::size_t>(Row * Columns), static_cast<std::size_t>(Columns));
		int32 Column = 0;
		for (int32 Code = ReadNumber(Codes, 1); !bDamaged; Code = ReadNumber(Codes, 1))
		{
			if (Code == RowEnds)
			{
				if (Column == 0)
				{
					std::copy_n(Before.begin() + Row * Columns, Columns, Line.begin());
				}
				return true;
			}
			const bool bCopies = (Code & CopyBit) != 0;
			const bool bIsLong = Code == LongPiece || Code == LongPlain;
			const int32 Length = bIsLong ? ReadNumber(Codes, 2) : bCopies ? (Code & ~CopyBit) + ShortestCopy : Code;
			if (Length > Columns - Column)
			{
				return false;
			}
			const std::span<uint8> Piece = Line.subspan(static_cast<std::size_t>(Column), static_cast<std::size_t>(Length));
			if (bCopies)
			{
				const int32 FromX = ReadNumber(FromColumn, 2);
				const int32 FromY = ReadNumber(FromRow, 1) - RowsAbove + Row;
				const int32 From = FromY * Columns + FromX;
				if (From < 0 || From > static_cast<int32>(Before.size()) - Length)
				{
					return false;
				}
				std::copy_n(Before.begin() + From, Length, Piece.begin());
			}
			else if (!Read(Plain, Piece))
			{
				return false;
			}
			Column += Length;
		}
		return false;
	}

	bool FVideo::Next()
	{
		constexpr int32 NewColours = 1;
		if (bDamaged || Shown >= Count)
		{
			return false;
		}
		std::swap(Picture, Before);
		if (ReadNumber(Codes, 1) == NewColours)
		{
			ReadColours();
		}
		for (int32 Row = 0; Row < Rows && !bDamaged; ++Row)
		{
			bDamaged = !ReadRow(Row) || bDamaged;
		}
		Shown += bDamaged ? 0 : 1;
		return !bDamaged;
	}
}
