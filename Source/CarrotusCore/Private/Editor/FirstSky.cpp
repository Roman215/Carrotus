#include "Editor/FirstSky.h"

#include "Jazz1/Picture/PlayPicture.h"
#include "Jazz1/Picture/Shades.h"

#include <algorithm>

namespace Carrotus::Editor
{
	using Jazz1::FBlocks;

	FColourSet SkyOf(const Jazz1::FLevel& Level, const FBlocks& Blocks)
	{
		FColourSet Sky;
		Sky.fill(Jazz1::InFullShades(Blocks.Colours)[FBlocks::SkyPixel]);
		if (Level.Background != Jazz1::ManySkies)
		{
			return Sky;
		}
		constexpr int32 LinesPerColour = 3;
		constexpr int32 LinesPerNumber = 2;
		constexpr int32 Lines = Jazz1::LevelRows * FBlocks::Size / static_cast<int32>(std::tuple_size_v<FColourSet>);
		const FColourSet High = Jazz1::InFullShades(Blocks.Sky);
		const FColourSet Low = Jazz1::InFullShades(Blocks.LowSky);
		for (std::size_t Part = 0; Part < Sky.size(); ++Part)
		{
			const int32 Y = static_cast<int32>(Part) * Lines;
			const int32 Top = std::max(Y - Jazz1::PlayHeight / 2, 0);
			const auto Number = static_cast<std::size_t>(Top / LinesPerColour + (Y - Top) / LinesPerNumber);
			Sky[Part] = Number / High.size() == 1 ? Low[Number % Low.size()] : High[Number % High.size()];
		}
		return Sky;
	}
}
