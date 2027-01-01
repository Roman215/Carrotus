#include "BallPictures.h"

#include "Jazz2/Formats/ByteReader.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** The large ball's pixels to a side. */
		constexpr uint32 LargeSide = 64;

		/** Goes over a smaller ball's pixels: Take gets the place in the large one, in 65536ths of its pixels. */
		void ForEachPixel(std::span<const uint8> Rows, auto&& Take)
		{
			const uint32 Side = static_cast<uint32>(Rows.size() / 2);
			const uint32 Step = LargeSide * 0x10000 / Side;
			for (uint32 Row = 0; Row < Side; ++Row)
			{
				const uint32 First = Rows[Row * 2];
				for (uint32 Column = First; Column < First + Rows[Row * 2 + 1]; ++Column)
				{
					Take(Column * Step + Step / 2, Row * Step + Step / 2);
				}
			}
		}
	}

	uint32 FBallPictures::Number(std::size_t Place) const
	{
		return FByteReader(File, Place).U32();
	}

	std::span<const uint8> FBallPictures::Part(int32 Index, std::size_t Size) const
	{
		const std::size_t Place = Number(static_cast<std::size_t>(Index) * sizeof(uint32));
		return Place <= File.size() && Size <= File.size() - Place ? std::span(File).subspan(Place, Size) : std::span<const uint8>();
	}

	bool FBallPictures::IsWhole() const
	{
		constexpr std::size_t LargePixels = std::size_t{LargeSide} * LargeSide;
		bool bWhole = !Part(0, LargePixels * sizeof(uint32)).empty();
		for (int32 Light = 0; Light < LightCount; ++Light)
		{
			bWhole = bWhole && !Part(FirstLight + Light, LargePixels).empty();
		}
		for (int32 Side = 1; bWhole && Side <= LargestSide; ++Side)
		{
			const std::span<const uint8> Each = Rows(Side);
			std::size_t Pixels = 0;
			for (std::size_t Row = 0; Row < Each.size(); Row += 2)
			{
				Pixels += Each[Row + 1];
				bWhole = bWhole && Each[Row] + Each[Row + 1] <= Side;
			}
			bWhole = bWhole && !Each.empty() && Pixels == PixelCount(Side) && Shadow(Side).size() == Pixels;
		}
		return bWhole;
	}

	const std::vector<uint8>& FBallPictures::Relief(int32 Side)
	{
		std::vector<uint8>& Made = Reliefs[static_cast<std::size_t>(Side)];
		if (Made.empty())
		{
			const std::size_t Large = Number(0);
			ForEachPixel(Rows(Side), [&](uint32 X, uint32 Y)
			{
				const auto At = [&](uint32 Right, uint32 Down)
				{
					return static_cast<int32>(Number(Large + (((Y >> 16) + Down) * LargeSide + (X >> 16) + Right) * sizeof(uint32)));
				};
				const auto Between = [](int32 From, int32 To, uint32 Way) { return (To - From) / 0x100 * static_cast<int32>((Way & 0xffff) >> 8) + From; };
				const int32 Out = Between(Between(At(0, 0), At(1, 0), X), Between(At(0, 1), At(1, 1), X), Y);
				Made.push_back(static_cast<uint8>((Out * Side * 2 + 0x8000) >> 16));
			});
		}
		return Made;
	}

	const std::vector<uint8>& FBallPictures::Shades(int32 Side, int32 Light)
	{
		std::vector<uint8>& Made = Lit[static_cast<std::size_t>(Side * LightCount + Light)];
		if (Made.empty())
		{
			constexpr int32 Brightest = 31;
			// The last row and column lie between their own pixels and those behind them in the file.
			const std::span<const uint8> Large = std::span(File).subspan(Number(static_cast<std::size_t>(FirstLight + Light) * sizeof(uint32)));
			ForEachPixel(Rows(Side), [&](uint32 X, uint32 Y)
			{
				const auto At = [&](uint32 Right, uint32 Down)
				{
					const std::size_t Place = ((Y >> 16) + Down) * LargeSide + (X >> 16) + Right;
					return Place < Large.size() ? int32{Large[Place]} : 0;
				};
				const auto Between = [X](int32 From, int32 To) { return (To - From) * static_cast<int32>(X & 0xffff) + From * 0x10000; };
				const int32 Above = Between(At(0, 0), At(1, 0));
				const int32 Shade = (Between(At(0, 1), At(1, 1)) - Above) / 0x100 * static_cast<int32>((Y & 0xffff) >> 8) + Above;
				Made.push_back(static_cast<uint8>((Shade * Brightest) >> 24));
			});
		}
		return Made;
	}
}
