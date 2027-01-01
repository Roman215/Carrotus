#pragma once

#include "Foundation/Types.h"

#include <span>
#include <vector>

namespace Carrotus::Jazz2
{
	/** A ball in every size, lit from every side. The game's file has one large one; the others are made when they are first asked for. */
	class FBallPictures
	{
	public:
		static constexpr int32 LargestSide = 127;
		static constexpr int32 LightCount = 64;

		explicit FBallPictures(std::vector<uint8> InFile) : File(std::move(InFile)) {}
		/** Whether all is in the file that is taken from it by its own account; nothing may be asked for otherwise. */
		bool IsWhole() const;

		/** Two numbers for each row: its first pixel, and how many there are. All pictures of a size have only these pixels, one behind the other. */
		std::span<const uint8> Rows(int32 Side) const { return Part(FirstRows + Side, static_cast<std::size_t>(Side) * 2); }
		/** How much of the light goes past it, of 16. */
		std::span<const uint8> Shadow(int32 Side) const { return Part(FirstShadow + Side, PixelCount(Side)); }
		/** How far it stands out towards the eye. */
		const std::vector<uint8>& Relief(int32 Side);
		/** How bright it is, below 32. */
		const std::vector<uint8>& Shades(int32 Side, int32 Light);

	private:
		/** The file begins with the places of its parts: how the large ball stands out, how each light falls on it, the rows of each size, its shadow; and behind them the count of its pixels. */
		static constexpr int32 FirstLight = 1;
		static constexpr int32 FirstRows = FirstLight + LightCount;
		static constexpr int32 FirstShadow = FirstRows + LargestSide + 1;
		static constexpr int32 FirstCount = FirstShadow + LargestSide + 1;

		uint32 Number(std::size_t Place) const;
		std::span<const uint8> Part(int32 Index, std::size_t Size) const;
		std::size_t PixelCount(int32 Side) const { return Number(static_cast<std::size_t>(FirstCount + Side) * sizeof(uint32)); }

		std::vector<uint8> File;
		std::vector<std::vector<uint8>> Reliefs{LargestSide + 1};
		/** By size and then by light. So many do not belong on the stack, where a scene is while it is read. */
		std::vector<std::vector<uint8>> Lit{(LargestSide + 1) * LightCount};
	};
}
