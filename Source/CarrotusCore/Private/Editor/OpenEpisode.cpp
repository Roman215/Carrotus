#include "Editor/Desk.h"
#include "Editor/GameEpisodes.h"
#include "Foundation/WholeFiles.h"
#include "Mods/OwnFolders.h"

#include <algorithm>

namespace Carrotus::Editor
{
	using Episodes::FLevelHead;
	using Episodes::FLevelText;
	using Episodes::FOwnEpisode;

	namespace
	{
		constexpr std::string_view LevelHeading = "# A level of an episode: what it takes after, and below that all it has otherwise. The editor writes it anew.\n";

		/** What a folder can be called after an episode. */
		std::string FolderNameOf(const std::string& Name)
		{
			std::string Folder;
			std::ranges::copy_if(Name, std::back_inserter(Folder), [](char Letter) { return Mods::IsFileName(std::string{'a', Letter}); });
			const std::size_t First = Folder.find_first_not_of(" .");
			const std::size_t Last = Folder.find_last_not_of(" .");
			return First == std::string::npos ? std::string("My Episode") : Folder.substr(First, Last - First + 1);
		}
	}

	FOpenEpisode::FOpenEpisode(FOwnEpisode InEpisode) : Episode(std::move(InEpisode))
	{
		for (FOwnEpisode::FPlace Place; Place.World < static_cast<int32>(Episode.Worlds.size()); ++Place.World)
		{
			std::vector<std::string>& Levels = Episode.Worlds[static_cast<std::size_t>(Place.World)].Levels;
			std::erase_if(Levels, [this](const std::string& Level)
				{
					TResult<FLevelText> Text = Episode.ReadLevel(Level);
					return !Text || !Texts.emplace(Level, std::move(Text.Value())).second;
				});
		}
	}

	FOpenEpisode FOpenEpisode::CopyOf(const FOwnEpisode& Other)
	{
		FOpenEpisode Copy(Other);
		Copy.Episode.Folder.clear();
		return Copy;
	}

	FOpenEpisode FOpenEpisode::New(EGame Game)
	{
		FOpenEpisode Made;
		Made.Episode.Name = "My Episode";
		Made.Episode.Game = Game;
		Made.Change().Worlds.push_back({"World 1", {}, {}});
		return Made;
	}

	FOpenEpisode FOpenEpisode::CopyOf(const FInstalledEdition& Installed, const FGameEpisode& Other, const FPlanets& Planets)
	{
		FOpenEpisode Copy;
		Copy.Episode.Name = Other.Name;
		Copy.Episode.Game = EditionOf(Installed.Edition).Game;
		for (const FGameWorld& World : ReadWorlds(Installed, Other, Planets))
		{
			Episodes::FOwnWorld& Own = Copy.Episode.Worlds.emplace_back();
			Own.Name = World.Name;
			for (const FGameStage& Stage : World.Stages)
			{
				Own.Levels.push_back(Stage.Key);
				Episodes::WriteHead(Stage.Head, Copy.Texts[Stage.Key]);
			}
		}
		return Copy;
	}

	FOwnEpisode& FOpenEpisode::Change()
	{
		bIsChanged = true;
		++Versions;
		return Episode;
	}

	void FOpenEpisode::SetText(const std::string& Level, FLevelText Text)
	{
		Texts[Level] = std::move(Text);
		Unwritten.insert(Level);
		Change();
	}

	std::optional<FLevelHead> FOpenEpisode::HeadOf(std::string_view Level) const
	{
		const auto Found = Texts.find(Level);
		return Found != Texts.end() ? Episodes::ReadHead(Found->second) : std::nullopt;
	}

	void FOpenEpisode::SetHead(const std::string& Level, const FLevelHead& Head)
	{
		FLevelText Text = TextOf(Level);
		Episodes::WriteHead(Head, Text);
		SetText(Level, std::move(Text));
	}

	std::optional<EEdition> FOpenEpisode::BuiltFrom() const
	{
		for (const Episodes::FOwnWorld& World : Episode.Worlds)
		{
			for (const std::string& Level : World.Levels)
			{
				if (const std::optional<FLevelHead> Head = HeadOf(Level))
				{
					return Head->Model.Edition;
				}
			}
		}
		return std::nullopt;
	}

	std::string FOpenEpisode::Add(FOwnEpisode::FPlace Place, std::string_view Key, FLevelText Text)
	{
		std::string Free(Key);
		for (int32 Number = 2; Episode.PlaceOf(Free) || std::ranges::find(Removed, Free) != Removed.end(); ++Number)
		{
			Free = std::string(Key) + "-" + std::to_string(Number);
		}
		std::vector<std::string>& Levels = Change().Worlds[static_cast<std::size_t>(Place.World)].Levels;
		Levels.insert(Levels.begin() + std::clamp(Place.Level, 0, static_cast<int32>(Levels.size())), Free);
		SetText(Free, std::move(Text));
		return Free;
	}

	void FOpenEpisode::Move(const std::string& Level, FOwnEpisode::FPlace To)
	{
		const std::optional<FOwnEpisode::FPlace> From = Episode.PlaceOf(Level);
		if (!From || *From == To || (From->World == To.World && From->Level + 1 == To.Level))
		{
			return;
		}
		// Its own name, as the reference can be into the list it is taken out of.
		const std::string Key = Level;
		std::vector<Episodes::FOwnWorld>& Worlds = Change().Worlds;
		std::vector<std::string>& Old = Worlds[static_cast<std::size_t>(From->World)].Levels;
		Old.erase(Old.begin() + From->Level);
		To.Level -= From->World == To.World && From->Level < To.Level ? 1 : 0;
		std::vector<std::string>& New = Worlds[static_cast<std::size_t>(To.World)].Levels;
		New.insert(New.begin() + std::clamp(To.Level, 0, static_cast<int32>(New.size())), Key);
	}

	void FOpenEpisode::Remove(const std::string& Level)
	{
		const std::string Key = Level;
		if (const std::optional<FOwnEpisode::FPlace> Place = Episode.PlaceOf(Key))
		{
			std::vector<std::string>& Levels = Change().Worlds[static_cast<std::size_t>(Place->World)].Levels;
			Levels.erase(Levels.begin() + Place->Level);
			Texts.erase(Key);
			Unwritten.erase(Key);
			Removed.push_back(Key);
		}
	}

	std::optional<FError> FOpenEpisode::Write(const std::filesystem::path& Folders)
	{
		constexpr std::string_view Aside = "removed";
		if (Episode.Folder.empty())
		{
			const auto IsTaken = [&Folders](const std::string& Name)
			{
				std::error_code Error;
				return std::filesystem::exists(Folders / Mods::PathOf(Name), Error);
			};
			Episode.Key = Mods::FreeName(FolderNameOf(Episode.Name), IsTaken);
			Episode.Folder = Folders / Mods::PathOf(Episode.Key);
			std::ranges::for_each(Texts, [this](const auto& Each) { Unwritten.insert(Each.first); });
		}
		while (!Unwritten.empty())
		{
			const std::string& Level = *Unwritten.begin();
			if (std::optional<FError> Failed = ReplaceWholeFile(Episode.FileOf(Level), TextOf(Level).Write(LevelHeading)))
			{
				return Failed;
			}
			Unwritten.erase(Unwritten.begin());
		}
		if (std::optional<FError> Failed = ReplaceWholeFile(Episode.Folder / Mods::PathOf(Episodes::EpisodeFile), Episode.Write()))
		{
			return Failed;
		}
		// No level is lost by a wrong press: the player finds it in a folder beside the others.
		for (const std::string& Level : Removed)
		{
			const std::filesystem::path File = Episode.FileOf(Level);
			std::error_code Error;
			std::filesystem::create_directories(File.parent_path() / Mods::PathOf(Aside), Error);
			std::filesystem::rename(File, File.parent_path() / Mods::PathOf(Aside) / File.filename(), Error);
		}
		Removed.clear();
		bIsChanged = false;
		return std::nullopt;
	}
}
