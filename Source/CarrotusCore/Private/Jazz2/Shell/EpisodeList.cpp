#include "EpisodeList.h"

#include "Jazz2/Mods/GameArt.h"

#include <algorithm>
#include <ranges>

namespace Carrotus::Jazz2
{
	namespace
	{
		bool Holds(std::string_view Name, std::string_view Part)
		{
			return std::ranges::search(Name, Part, [](char A, char B) { return (A >= 'a' && A <= 'z' ? A - 'a' + 'A' : A) == B; }).begin() != Name.end();
		}
	}

	std::vector<FEpisode> ReadEpisodes(const FGameFolder& Folder, bool bIsForChristmas, const FFinishedEpisodes& Finished)
	{
		constexpr int32 BeforeAll = -2;
		// The edition for Christmas knows two, and looks for no others.
		constexpr std::string_view Christmas = "xmas99.j2e";
		std::vector<FEpisode> Episodes;
		for (const std::string& Name : bIsForChristmas ? std::vector{std::string(Christmas), std::string("home.j2e")} : Folder.Names(".j2e"))
		{
			TResult<FEpisodeFile> Read = LoadEpisodeFile(Folder, Name);
			if (!Read)
			{
				continue;
			}
			FEpisode& Episode = Episodes.emplace_back(FEpisode{Name, std::move(Read.Value())});
			Episode.Number = Episode.Content.Order;
			Episode.bIsFinished = Finished.contains(LevelKey(Name));
			const std::string& First = Episode.Content.FirstLevel;
			Episode.bIsHome = Holds(First, "HOME");
			Episode.bIsFree = Episode.bIsHome || Holds(First, "SHARE") || Holds(First, "XMAS") || Holds(First, "EASTER");
			if (Holds(Name, "SECRETF") || Name == Christmas)
			{
				Episode.Content.Order = BeforeAll;
			}
		}
		std::ranges::stable_sort(Episodes, {}, [](const FEpisode& Episode) { return Episode.Content.Order; });
		return Episodes;
	}

	std::vector<FEpisode> ReadEpisodes(const FGameFiles& Files, const FKeptFiles& Kept)
	{
		return ReadEpisodes(Files.Folder, Files.Tables.bIsForChristmas, Kept.FinishedEpisodes());
	}

	std::string PlainName(std::string Name)
	{
		std::erase(Name, '#');
		std::ranges::replace(Name, '@', ' ');
		Name.resize(Name.find_last_not_of(' ') + 1);
		return Name;
	}

	bool IsOpen(std::span<const FEpisode> Episodes, std::size_t Index)
	{
		const FEpisode& Episode = Episodes[Index];
		const auto Counts = [](const FEpisode& Any) { return Any.bIsFinished && Any.Content.bNeedsFullGame; };
		return Episode.bIsFree || (Episode.Content.bNeedsFullGame && (Episode.bIsFinished || Index <= 1 || Counts(Episodes[Index - 1])));
	}
}
