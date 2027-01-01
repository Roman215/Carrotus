#include "Mods/Png.h"

#include "Foundation/Crc32.h"
#include "Foundation/Deflate.h"
#include "Foundation/Inflate.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <optional>
#include <string_view>

namespace Carrotus::Mods
{
	namespace
	{
		constexpr std::array<uint8, 8> Signature{0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n'};
		constexpr uint32 LargestSide = 16384;
		/** More would be no picture of either game. */
		constexpr uint64 MostPixels = 64 * 1024 * 1024;

		/** How a PNG's pixels hold their colours. */
		enum EKind : uint8
		{
			Grey = 0,
			Coloured = 2,
			Numbered = 3,
			GreyAndAlpha = 4,
			ColouredAndAlpha = 6,
		};

		uint32 LongAt(std::span<const uint8> Bytes, std::size_t At)
		{
			return static_cast<uint32>(Bytes[At]) << 24 | static_cast<uint32>(Bytes[At + 1]) << 16 | static_cast<uint32>(Bytes[At + 2]) << 8 | Bytes[At + 3];
		}

		void PutLong(std::vector<uint8>& Bytes, uint32 Value)
		{
			for (const int32 Shift : {24, 16, 8, 0})
			{
				Bytes.push_back(static_cast<uint8>(Value >> Shift));
			}
		}

		void PutChunk(std::vector<uint8>& File, std::string_view Kind, std::span<const uint8> Data)
		{
			PutLong(File, static_cast<uint32>(Data.size()));
			const std::size_t Start = File.size();
			File.insert(File.end(), Kind.begin(), Kind.end());
			File.insert(File.end(), Data.begin(), Data.end());
			PutLong(File, Crc32(std::span<const uint8>(File).subspan(Start)));
		}

		std::vector<uint8> StartOf(int32 Width, int32 Height, EKind Kind)
		{
			constexpr uint8 Bits = 8;
			std::vector<uint8> Header;
			PutLong(Header, static_cast<uint32>(Width));
			PutLong(Header, static_cast<uint32>(Height));
			Header.insert(Header.end(), {Bits, uint8{Kind}, 0, 0, 0});
			std::vector<uint8> File(Signature.begin(), Signature.end());
			PutChunk(File, "IHDR", Header);
			return File;
		}

		/** What a PNG's chunks say of it. */
		struct FParts
		{
			uint32 Width = 0;
			uint32 Height = 0;
			int32 Bits = 0;
			uint8 Kind = 0;
			std::vector<FPngColour> Palette;
			/** The one colour that is clear, where the pixels hold their colours themselves. */
			std::vector<uint16> Clear;
			std::vector<uint8> Data;

			std::size_t Channels() const { return Kind == Coloured ? 3u : Kind == GreyAndAlpha ? 2u : Kind == ColouredAndAlpha ? 4u : 1u; }
			std::size_t RowBytes() const { return (std::size_t{Width} * Channels() * static_cast<std::size_t>(Bits) + 7) / 8; }
		};

		bool IsKindKnown(uint8 Kind, int32 Bits)
		{
			switch (Kind)
			{
			case Grey:
				return Bits == 1 || Bits == 2 || Bits == 4 || Bits == 8 || Bits == 16;
			case Numbered:
				return Bits == 1 || Bits == 2 || Bits == 4 || Bits == 8;
			case Coloured:
			case GreyAndAlpha:
			case ColouredAndAlpha:
				return Bits == 8 || Bits == 16;
			default:
				return false;
			}
		}

		std::optional<FError> ReadHeader(std::span<const uint8> Data, FParts& Parts)
		{
			constexpr std::size_t HeaderSize = 13;
			if (Data.size() < HeaderSize)
			{
				return MakeError("its header is cut short");
			}
			Parts.Width = LongAt(Data, 0);
			Parts.Height = LongAt(Data, 4);
			Parts.Bits = Data[8];
			Parts.Kind = Data[9];
			if (Parts.Width == 0 || Parts.Height == 0 || Parts.Width > LargestSide || Parts.Height > LargestSide
				|| uint64{Parts.Width} * Parts.Height > MostPixels || !IsKindKnown(Parts.Kind, Parts.Bits))
			{
				return MakeError("its size or kind is none that can be read here");
			}
			if (Data[12] != 0)
			{
				return MakeError("it is interlaced; save it without interlacing");
			}
			return std::nullopt;
		}

		void ReadClear(std::span<const uint8> Data, FParts& Parts)
		{
			if (Parts.Kind == Numbered)
			{
				for (std::size_t Entry = 0; Entry < std::min(Data.size(), Parts.Palette.size()); ++Entry)
				{
					Parts.Palette[Entry].Alpha = Data[Entry];
				}
				return;
			}
			for (std::size_t At = 0; At + 1 < Data.size(); At += 2)
			{
				Parts.Clear.push_back(static_cast<uint16>(Data[At] << 8 | Data[At + 1]));
			}
		}

		std::optional<FError> ReadChunks(std::span<const uint8> File, FParts& Parts)
		{
			constexpr std::size_t Around = 12;
			if (File.size() < Signature.size() || !std::equal(Signature.begin(), Signature.end(), File.begin()))
			{
				return MakeError("it is not a PNG");
			}
			for (std::size_t At = Signature.size(); At + Around <= File.size();)
			{
				const std::size_t Length = LongAt(File, At);
				if (Length > File.size() - At - Around)
				{
					return MakeError("it is cut short");
				}
				const std::string_view Kind(reinterpret_cast<const char*>(File.data()) + At + 4, 4);
				const std::span<const uint8> Data = File.subspan(At + 8, Length);
				At += Length + Around;
				if (Kind == "IHDR")
				{
					if (std::optional<FError> Failed = ReadHeader(Data, Parts))
					{
						return Failed;
					}
				}
				else if (Kind == "PLTE")
				{
					for (std::size_t Entry = 0; Entry + 2 < Data.size(); Entry += 3)
					{
						Parts.Palette.push_back({{Data[Entry], Data[Entry + 1], Data[Entry + 2]}});
					}
				}
				else if (Kind == "tRNS")
				{
					ReadClear(Data, Parts);
				}
				else if (Kind == "IDAT")
				{
					Parts.Data.insert(Parts.Data.end(), Data.begin(), Data.end());
				}
				else if (Kind == "IEND")
				{
					break;
				}
			}
			return Parts.Width == 0 || Parts.Data.empty() ? std::optional<FError>(MakeError("it holds no picture")) : std::nullopt;
		}

		uint8 Predicted(uint8 Left, uint8 Above, uint8 Corner)
		{
			const int32 Guess = Left + Above - Corner;
			const int32 FromLeft = std::abs(Guess - Left);
			const int32 FromAbove = std::abs(Guess - Above);
			const int32 FromCorner = std::abs(Guess - Corner);
			return FromLeft <= FromAbove && FromLeft <= FromCorner ? Left : FromAbove <= FromCorner ? Above : Corner;
		}

		/** Takes the rows' filters back in place; false where one is none there is. */
		bool Unfilter(std::vector<uint8>& Rows, std::size_t RowBytes, std::size_t PixelBytes)
		{
			enum EFilter : uint8
			{
				Sub = 1,
				Up = 2,
				Average = 3,
				Paeth = 4,
			};
			for (std::size_t Start = 0; Start < Rows.size(); Start += RowBytes + 1)
			{
				uint8* const Own = Rows.data() + Start + 1;
				const uint8* const Above = Start == 0 ? nullptr : Own - (RowBytes + 1);
				const uint8 Filter = Rows[Start];
				if (Filter > Paeth)
				{
					return false;
				}
				for (std::size_t Byte = 0; Byte < RowBytes; ++Byte)
				{
					const uint8 AtLeft = Byte >= PixelBytes ? Own[Byte - PixelBytes] : uint8{0};
					const uint8 AtTop = Above != nullptr ? Above[Byte] : uint8{0};
					const uint8 AtCorner = Above != nullptr && Byte >= PixelBytes ? Above[Byte - PixelBytes] : uint8{0};
					const uint8 Guess = Filter == Sub ? AtLeft
						: Filter == Up				  ? AtTop
						: Filter == Average			  ? static_cast<uint8>((AtLeft + AtTop) / 2)
						: Filter == Paeth			  ? Predicted(AtLeft, AtTop, AtCorner)
													  : uint8{0};
					Own[Byte] = static_cast<uint8>(Own[Byte] + Guess);
				}
			}
			return true;
		}

		/** One of a row's numbers, whatever bits it has, the first at the left. */
		uint16 SampleOf(const uint8* Row, std::size_t Sample, int32 Bits)
		{
			if (Bits == 16)
			{
				return static_cast<uint16>(Row[Sample * 2] << 8 | Row[Sample * 2 + 1]);
			}
			const std::size_t Bit = Sample * static_cast<std::size_t>(Bits);
			return static_cast<uint16>(Row[Bit / 8] >> (8 - Bits - static_cast<int32>(Bit % 8)) & ((1 << Bits) - 1));
		}

		FPngColour ColourOf(const FParts& Parts, const uint8* Row, std::size_t X)
		{
			const std::size_t Channels = Parts.Channels();
			std::array<uint16, 4> Samples{};
			for (std::size_t Channel = 0; Channel < Channels; ++Channel)
			{
				Samples[Channel] = SampleOf(Row, X * Channels + Channel, Parts.Bits);
			}
			if (Parts.Kind == Numbered)
			{
				return Samples[0] < Parts.Palette.size() ? Parts.Palette[Samples[0]] : FPngColour{};
			}
			const auto InEight = [&Parts](uint16 Sample) { return static_cast<uint8>(Parts.Bits == 16 ? Sample >> 8 : Sample * 255 / ((1 << Parts.Bits) - 1)); };
			const bool bHasAlpha = Parts.Kind == GreyAndAlpha || Parts.Kind == ColouredAndAlpha;
			const std::size_t Solid = bHasAlpha ? Channels - 1 : Channels;
			const bool bClear = Parts.Clear.size() == Solid && std::equal(Parts.Clear.begin(), Parts.Clear.end(), Samples.begin());
			return {{InEight(Samples[0]), InEight(Samples[Solid == 3 ? 1 : 0]), InEight(Samples[Solid == 3 ? 2 : 0])},
				bHasAlpha ? InEight(Samples[Solid]) : bClear ? uint8{0} : uint8{255}};
		}
	}

	std::vector<uint8> WritePng(const FNumberedPicture& Picture)
	{
		std::vector<uint8> Palette;
		std::vector<uint8> Alphas;
		for (const FPngColour& Each : Picture.Colours)
		{
			Palette.insert(Palette.end(), Each.Colour.begin(), Each.Colour.end());
			Alphas.push_back(Each.Alpha);
		}
		const auto Width = static_cast<std::size_t>(Picture.Width);
		std::vector<uint8> Rows;
		Rows.reserve(Picture.Pixels.size() + static_cast<std::size_t>(Picture.Height));
		for (std::size_t Start = 0; Start < Picture.Pixels.size(); Start += Width)
		{
			Rows.push_back(0);
			Rows.insert(Rows.end(), Picture.Pixels.begin() + static_cast<std::ptrdiff_t>(Start), Picture.Pixels.begin() + static_cast<std::ptrdiff_t>(Start + Width));
		}
		std::vector<uint8> File = StartOf(Picture.Width, Picture.Height, Numbered);
		PutChunk(File, "PLTE", Palette);
		PutChunk(File, "tRNS", Alphas);
		PutChunk(File, "IDAT", Deflate(Rows));
		PutChunk(File, "IEND", {});
		return File;
	}

	std::vector<uint8> WritePng(const FPng& Picture)
	{
		std::vector<uint8> Rows;
		Rows.reserve(Picture.Pixels.size() * 4 + static_cast<std::size_t>(Picture.Height));
		for (std::size_t At = 0; At < Picture.Pixels.size(); ++At)
		{
			if (At % static_cast<std::size_t>(Picture.Width) == 0)
			{
				Rows.push_back(0);
			}
			const FPngColour& Each = Picture.Pixels[At];
			Rows.insert(Rows.end(), {Each.Colour[0], Each.Colour[1], Each.Colour[2], Each.Alpha});
		}
		std::vector<uint8> File = StartOf(Picture.Width, Picture.Height, ColouredAndAlpha);
		PutChunk(File, "IDAT", Deflate(Rows));
		PutChunk(File, "IEND", {});
		return File;
	}

	TResult<FPng> ReadPng(std::span<const uint8> File)
	{
		FParts Parts;
		if (const std::optional<FError> Failed = ReadChunks(File, Parts))
		{
			return *Failed;
		}
		const std::size_t RowBytes = Parts.RowBytes();
		TResult<std::vector<uint8>> Rows = Inflate(Parts.Data, (RowBytes + 1) * Parts.Height);
		const std::size_t PixelBytes = std::max<std::size_t>(Parts.Channels() * static_cast<std::size_t>(Parts.Bits) / 8, 1);
		if (!Rows || !Unfilter(Rows.Value(), RowBytes, PixelBytes))
		{
			return MakeError("its rows are damaged");
		}
		FPng Picture{static_cast<int32>(Parts.Width), static_cast<int32>(Parts.Height), {}, {}};
		Picture.Pixels.reserve(std::size_t{Parts.Width} * Parts.Height);
		for (std::size_t Y = 0; Y < Parts.Height; ++Y)
		{
			const uint8* const Row = Rows.Value().data() + Y * (RowBytes + 1) + 1;
			for (std::size_t X = 0; X < Parts.Width; ++X)
			{
				Picture.Pixels.push_back(ColourOf(Parts, Row, X));
				if (Parts.Kind == Numbered)
				{
					Picture.Numbers.push_back(static_cast<uint8>(SampleOf(Row, X, Parts.Bits)));
				}
			}
		}
		return Picture;
	}
}
