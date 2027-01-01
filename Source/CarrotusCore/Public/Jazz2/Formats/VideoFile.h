#pragma once

#include "Foundation/Colour.h"
#include "Foundation/Inflate.h"
#include "Foundation/Result.h"
#include "Foundation/Types.h"

#include <array>
#include <span>
#include <vector>

namespace Carrotus::Jazz2
{
	/** A video of 256 colours, picture by picture. Most of a picture is made of pieces of the one before. */
	class FVideo
	{
	public:
		CARROTUSCORE_API static TResult<FVideo> Open(std::span<const uint8> Bytes);
		FVideo(FVideo&&) = default;
		FVideo& operator=(FVideo&&) = default;

		int32 Width() const { return Columns; }
		int32 Height() const { return Rows; }
		int32 PictureCount() const { return Count; }
		int32 MillisecondsPerPicture() const { return Milliseconds; }

		/** Unpacks the next picture; false after the last, or where the file is damaged. */
		CARROTUSCORE_API bool Next();
		/** How many there have been. */
		int32 PicturesShown() const { return Shown; }
		std::span<const uint8> Pixels() const { return Picture; }
		const FColourSet& Colours() const { return Set; }

	private:
		/** What pictures are made of comes in streams of their own, whose pieces take turns in the file. */
		enum EStream
		{
			Codes,
			FromColumn,
			FromRow,
			Plain,
			StreamCount,
		};

		struct FStream
		{
			explicit FStream(std::vector<uint8> InPacked) : Packed(std::move(InPacked)), Inflater(Packed) {}

			std::vector<uint8> Packed;
			FInflater Inflater;
		};

		FVideo() = default;

		bool Read(EStream Stream, std::span<uint8> Out) { return Streams[Stream].Inflater.Read(Out); }
		/** One value of one or two bytes; 0 where the stream has ended, which bDamaged tells. */
		int32 ReadNumber(EStream Stream, int32 ByteCount);
		void ReadColours();
		/** False where it goes past the row's end or outside the picture before. */
		bool ReadRow(int32 Row);

		int32 Columns = 0;
		int32 Rows = 0;
		int32 Count = 0;
		int32 Milliseconds = 0;
		int32 Shown = 0;
		bool bDamaged = false;
		std::vector<FStream> Streams;
		std::vector<uint8> Picture;
		std::vector<uint8> Before;
		FColourSet Set{};
	};
}
