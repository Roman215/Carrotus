#include "PortMark.h"

#include "Foundation/Inflate.h"
#include "PortMarkArt.h"
#include "Shell/UpdateCheck.h"

#include <algorithm>

namespace Carrotus
{
	FColouredPicture PortMarkFor(EGame Game)
	{
		const FPortMarkArt& Art = Game == EGame::Jazz1 ? FirstGameMark : SecondGameMark;
		const std::size_t PixelCount = static_cast<std::size_t>(Art.Width) * static_cast<std::size_t>(Art.Height);
		TResult<std::vector<uint8>> Pixels = Inflate(Art.Pixels, PixelCount);
		FColouredPicture Mark{Art.Width, Art.Height, Pixels ? std::move(Pixels.Value()) : std::vector<uint8>(PixelCount), {}};
		for (std::size_t Number = 0; Number < Art.Colours.size() / 3; ++Number)
		{
			std::ranges::copy(Art.Colours.subspan(Number * 3, 3), Mark.Colours[Number].begin());
		}
		return Mark;
	}

	std::string LineOfPortMark(FUpdateCheck& Updates)
	{
		return Updates.State() == EUpdateState::Older ? Updates.Newer() + " is out" : Updates.Version();
	}

	FColourSet Shining(FColourSet Colours, int32 Step)
	{
		constexpr int32 Period = 140;
		constexpr int32 Rise = 35;
		constexpr int32 Brightest = 255;
		/** So many more of 256 parts of what a colour has, and of white where it is bright itself: outlines stay as they are. */
		constexpr int32 Most = 128;
		const int32 At = Step % Period;
		const int32 Part = std::max(0, Rise - std::abs(At - Rise)) * Most / Rise;
		for (FColour& Colour : Colours)
		{
			const int32 White = Part * std::ranges::max(Colour) / Brightest / 4;
			for (uint8& Shade : Colour)
			{
				Shade = static_cast<uint8>(std::min(Shade + Shade * Part / 256 + White, Brightest));
			}
		}
		return Colours;
	}
}
