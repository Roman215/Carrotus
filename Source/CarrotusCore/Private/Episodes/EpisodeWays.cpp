#include "Episodes/EpisodeWays.h"

#include "Jazz1/Play/Objects.h"
#include "Mods/OwnFolders.h"

#include <algorithm>

namespace Carrotus::Episodes
{
	namespace
	{
		constexpr char BetweenNames = '/';

		/** A level's numbers in the first game; the end of an episode is the last level of the last world there can be. */
		struct FNumbers
		{
			uint8 Level = 99;
			uint8 World = 99;
		};

		FNumbers NumbersOf(const FOwnEpisode& Episode, std::string_view Level)
		{
			const std::optional<FOwnEpisode::FPlace> Place = Episode.PlaceOf(Level);
			return Place ? FNumbers{static_cast<uint8>(Place->Level), static_cast<uint8>(FirstOwnWorld + Place->World)} : FNumbers{};
		}
	}

	std::string NameOf(const FOwnEpisode& Episode, std::string_view Level)
	{
		return OwnSign + Episode.Key + (Level.empty() ? std::string() : BetweenNames + std::string(Level));
	}

	std::string_view EpisodeIn(std::string_view Name)
	{
		Name.remove_prefix(IsOwn(Name) ? 1 : 0);
		return Name.substr(0, Name.find(BetweenNames));
	}

	std::string_view LevelIn(std::string_view Name)
	{
		const std::size_t Between = Name.find(BetweenNames);
		return Between == std::string_view::npos ? std::string_view() : Name.substr(Between + 1);
	}

	const FOwnEpisode* FindIn(std::span<const FOwnEpisode> Episodes, std::string_view Name)
	{
		const auto Found = std::ranges::find(Episodes, Mods::InSmall(EpisodeIn(Name)), [](const FOwnEpisode& Each) { return Mods::InSmall(Each.Key); });
		return Found != Episodes.end() ? &*Found : nullptr;
	}

	void LeadOn(Jazz1::FLevel& Level, const FOwnEpisode& Episode, std::string_view Key, const FLevelHead& Head)
	{
		const FNumbers Next = NumbersOf(Episode, Episode.LevelAfter(Key, Head));
		const FNumbers Secret = NumbersOf(Episode, Episode.SecretAfter(Key, Head));
		Level.NextLevel = Next.Level;
		Level.NextWorld = Next.World;
		Level.SecretLevel = Secret.Level;
		Level.SecretWorld = Secret.World;
		for (Jazz1::FEvent& Event : Level.Events)
		{
			if (Event.Kind == Jazz1::ObjectKind::Exit)
			{
				Event.A = Secret.Level;
				Event.B = Secret.World;
			}
		}
		Level.SceneBefore.clear();
		Level.SceneAfter.clear();
	}

	void LeadOn(Jazz2::FLevelFile& Level, const FOwnEpisode& Episode, std::string_view Key, const FLevelHead& Head)
	{
		const auto NameAt = [&Episode](const std::string& Coming) { return Coming.empty() ? std::string(EndOfEpisode) : NameOf(Episode, Coming); };
		Level.Name = TitleOf(Key, Head);
		Level.NextLevel = NameAt(Episode.LevelAfter(Key, Head));
		Level.SecretLevel = NameAt(Episode.SecretAfter(Key, Head));
		Level.BonusLevel.clear();
	}

	std::string TitleOf(std::string_view Key, const FLevelHead& Head) { return Head.Name.empty() ? std::string(Key) : Head.Name; }
}
