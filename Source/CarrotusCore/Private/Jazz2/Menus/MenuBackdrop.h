#pragma once

#include "Foundation/Result.h"
#include "Jazz2/Formats/DataLibrary.h"
#include "Jazz2/Picture/PlayImages.h"

#include <array>

namespace Carrotus::Jazz2
{
	/** What turns behind the menus: a small pattern that turns in a larger one, which moves in the letters of one still larger. */
	class FMenuBackdrop
	{
	public:
		static TResult<FMenuBackdrop> Read(const FDataLibrary& Library);

		/** For the next picture; gives the view its backdrop. */
		void Step(FPlayImages& Images, FFrameView& View);

	private:
		static constexpr std::size_t SmallSide = 16;
		static constexpr std::size_t MiddleSide = 32;
		static constexpr std::size_t LargeSide = FFrameBackdrop::Side;

		std::array<uint8, SmallSide * SmallSide> Small{};
		std::array<uint8, MiddleSide * MiddleSide> Middle{};
		std::array<uint8, LargeSide * LargeSide> Large{};
		/** Sixteen to a picture. */
		int32 Time = 0;
	};
}
