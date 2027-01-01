#include "PlaceInGame.h"

#include "EpisodeList.h"
#include "Episodes/EpisodeWays.h"
#include "Jazz2/Formats/LevelFile.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	int32 LevelsUntil(const FGameFolder& Folder, std::string Next, std::string_view Wanted)
	{
		constexpr int32 MostLevels = 20;
		for (int32 Number = 1; Number <= MostLevels && !Next.empty(); ++Number)
		{
			if (LevelKey(Next) == LevelKey(Wanted))
			{
				return Number;
			}
			const TResult<std::vector<uint8>> Bytes = Folder.Read(WithEnding(Next, ".j2l"));
			const TResult<FLevelFile> Level = Bytes ? ReadLevelFile(Bytes.Value()) : TResult<FLevelFile>(Bytes.Error());
			Next = Level ? Level.Value().NextLevel : std::string();
		}
		return 0;
	}

	FPlaceInGame FindPlace(const FGameFiles& Files, const FKeptFiles& Kept, std::string_view Episode, std::string_view Level)
	{
		if (const std::optional<Episodes::FOwnEpisode> Own = Files.OwnEpisode(Level))
		{
			const std::optional<Episodes::FOwnEpisode::FPlace> Place = Own->PlaceOf(Episodes::LevelIn(Level));
			return Place ? FPlaceInGame{Place->World + 1, Place->Level + 1} : FPlaceInGame{};
		}
		std::vector<FEpisode> Episodes = ReadEpisodes(Files, Kept);
		std::erase_if(Episodes, [](const FEpisode& Each) { return Each.bIsHome; });
		std::ranges::stable_partition(Episodes, [Episode](const FEpisode& Each) { return LevelKey(Each.File) == LevelKey(Episode); });
		for (const FEpisode& Each : Episodes)
		{
			if (const int32 Number = LevelsUntil(Files.Folder, Each.Content.FirstLevel, Level); Number != 0)
			{
				return {Each.Number, Number};
			}
		}
		return {};
	}
}
