#include "Episodes/OwnEpisode.h"

#include "Foundation/WholeFiles.h"
#include "Mods/OwnFolders.h"
#include "Mods/Sharing.h"

#include <algorithm>
#include <array>

namespace Carrotus::Episodes
{
	namespace
	{
		constexpr Mods::FOwnKind Kind{"Episodes", "episodes", EpisodeFile};
		constexpr std::string_view LevelsFolder = "levels";
		constexpr std::string_view LevelEnding = ".txt";
		constexpr std::string_view NameLine = "name";
		constexpr std::string_view AuthorLine = "author";
		constexpr std::string_view GameLine = "game";
		constexpr std::string_view SecondGame = "jazz 2";
		constexpr std::string_view FirstGame = "jazz 1";

		/** A level's file in the episode's folder. */
		std::string FileIn(std::string_view Level) { return std::string(LevelsFolder) + '/' + std::string(Level) + std::string(LevelEnding); }

		std::string WorldLine(std::size_t Number) { return "world " + std::to_string(Number); }

		/** `one, two` as its parts, but for those that no file can be called. */
		std::vector<std::string> LevelsIn(std::string_view Text)
		{
			constexpr std::string_view Between = ", \t";
			std::vector<std::string> Parts;
			while (true)
			{
				const std::size_t First = Text.find_first_not_of(Between);
				if (First == std::string_view::npos)
				{
					return Parts;
				}
				Text.remove_prefix(First);
				const std::size_t End = std::min(Text.find(','), Text.size());
				const std::string_view Part = Text.substr(0, End);
				if (const std::string_view Level = Part.substr(0, Part.find_last_not_of(Between) + 1); Mods::IsFileName(Level))
				{
					Parts.emplace_back(Level);
				}
				Text.remove_prefix(End);
			}
		}
	}

	std::optional<FOwnEpisode::FPlace> FOwnEpisode::PlaceOf(std::string_view Level) const
	{
		const std::string Wanted = Mods::InSmall(Level);
		for (std::size_t World = 0; World < Worlds.size(); ++World)
		{
			const std::vector<std::string>& Levels = Worlds[World].Levels;
			const auto Found = std::ranges::find(Levels, Wanted, [](const std::string& Each) { return Mods::InSmall(Each); });
			if (Found != Levels.end())
			{
				return FPlace{static_cast<int32>(World), static_cast<int32>(Found - Levels.begin())};
			}
		}
		return std::nullopt;
	}

	const std::string* FOwnEpisode::LevelAt(FPlace Place) const
	{
		const bool bIsWorld = Place.World >= 0 && Place.World < static_cast<int32>(Worlds.size());
		const std::vector<std::string>* const Levels = bIsWorld ? &Worlds[static_cast<std::size_t>(Place.World)].Levels : nullptr;
		return Levels != nullptr && Place.Level >= 0 && Place.Level < static_cast<int32>(Levels->size()) ? &(*Levels)[static_cast<std::size_t>(Place.Level)] : nullptr;
	}

	std::filesystem::path FOwnEpisode::FileOf(std::string_view Level) const
	{
		return Mods::FindIn(Folder, FileIn(Level));
	}

	TResult<FLevelText> FOwnEpisode::ReadLevel(std::string_view Level) const
	{
		const TResult<std::optional<std::vector<uint8>>> File = ReadWholeFile(FileOf(Level));
		if (!File)
		{
			return File.Error();
		}
		if (!File.Value())
		{
			return MakeError("the episode \"" + Name + "\" has no level \"" + std::string(Level) + "\"");
		}
		return FLevelText(*File.Value());
	}

	std::optional<FLevelHead> FOwnEpisode::HeadOf(std::string_view Level) const
	{
		const TResult<FLevelText> Text = ReadLevel(Level);
		return Text ? ReadHead(Text.Value()) : std::nullopt;
	}

	std::string FOwnEpisode::FirstLevel() const
	{
		return FirstLevel([this](std::string_view Level) { return HeadOf(Level); });
	}

	std::string FOwnEpisode::FirstLevel(const FHeads& Heads) const
	{
		for (const FOwnWorld& World : Worlds)
		{
			for (const std::string& Level : World.Levels)
			{
				const std::optional<FLevelHead> Head = Heads(Level);
				if (Head && !Head->bIsSecret)
				{
					return Level;
				}
			}
		}
		return {};
	}

	std::string FOwnEpisode::LevelAfter(std::string_view Level, const FLevelHead& Head) const
	{
		return LevelAfter(Level, Head, [this](std::string_view Other) { return HeadOf(Other); });
	}

	std::string FOwnEpisode::LevelAfter(std::string_view Level, const FLevelHead& Head, const FHeads& Heads) const
	{
		if (!Head.Next.empty())
		{
			return PlaceOf(Head.Next) ? Head.Next : std::string();
		}
		const std::optional<FPlace> Place = PlaceOf(Level);
		if (!Place)
		{
			return {};
		}
		int32 Next = Place->Level + 1;
		for (int32 World = Place->World; World < static_cast<int32>(Worlds.size()); ++World, Next = 0)
		{
			for (const std::string* Coming = LevelAt({World, Next}); Coming != nullptr; Coming = LevelAt({World, ++Next}))
			{
				const std::optional<FLevelHead> Its = Heads(*Coming);
				if (Its && !Its->bIsSecret)
				{
					return *Coming;
				}
			}
		}
		return {};
	}

	std::string FOwnEpisode::SecretAfter(std::string_view Level, const FLevelHead& Head) const
	{
		return Head.Secret.empty() ? LevelAfter(Level, Head) : PlaceOf(Head.Secret) ? Head.Secret : std::string();
	}

	std::optional<FGameLevel> FOwnEpisode::PlanetOf(int32 World) const
	{
		if (World < 0 || World >= static_cast<int32>(Worlds.size()))
		{
			return std::nullopt;
		}
		const FOwnWorld& Its = Worlds[static_cast<std::size_t>(World)];
		const std::optional<FLevelHead> First = Its.Planet || Its.Levels.empty() ? std::nullopt : HeadOf(Its.Levels.front());
		return First ? std::optional(First->Model) : Its.Planet;
	}

	std::optional<EEdition> FOwnEpisode::BuiltFrom() const
	{
		const std::string First = FirstLevel();
		const std::optional<FLevelHead> Head = First.empty() ? std::nullopt : HeadOf(First);
		return Head ? std::optional(Head->Model.Edition) : std::nullopt;
	}

	std::optional<FOwnEpisode> FOwnEpisode::Read(const std::filesystem::path& Folder)
	{
		const TResult<std::optional<std::vector<uint8>>> File = ReadWholeFile(Mods::FindIn(Folder, EpisodeFile));
		if (!File || !File.Value())
		{
			return std::nullopt;
		}
		const FLevelText Text(*File.Value());
		FOwnEpisode Episode;
		Episode.Folder = Folder;
		Episode.Key = Mods::TextOf(Folder.filename());
		Episode.Name = Text.Word(NameLine).value_or(Episode.Key);
		Episode.Author = Text.Word(AuthorLine).value_or(std::string());
		Episode.Game = Text.Word(GameLine) == SecondGame ? EGame::Jazz2 : EGame::Jazz1;
		for (std::size_t Number = 1;; ++Number)
		{
			const std::string Line = WorldLine(Number);
			const std::optional<std::string> Levels = Text.Word(Line + " levels");
			const std::optional<std::string> Name = Text.Word(Line);
			if ((!Levels && !Name) || Number > MostWorlds)
			{
				return Episode;
			}
			FOwnWorld& World = Episode.Worlds.emplace_back(FOwnWorld{Name.value_or(std::string()), ReadGameLevel(Text.Word(Line + " planet").value_or(std::string())), LevelsIn(Levels.value_or(std::string()))});
			World.Levels.resize(std::min(World.Levels.size(), FOwnWorld::MostLevels));
		}
	}

	std::vector<uint8> FOwnEpisode::Write() const
	{
		constexpr std::string_view Heading = "# An episode of your own: its worlds, and the levels of each in the order they are played in.\n"
											 "# The levels lie in the folder \"levels\". \"game\" is where it is offered, and how everybody moves: jazz 1 or jazz 2.\n";
		FLevelText Text;
		Text.SetWord(NameLine, Name);
		Text.SetWord(AuthorLine, Author);
		Text.SetWord(GameLine, std::string(Game == EGame::Jazz2 ? SecondGame : FirstGame));
		for (std::size_t Index = 0; Index < Worlds.size(); ++Index)
		{
			const FOwnWorld& World = Worlds[Index];
			const std::string Line = WorldLine(Index + 1);
			std::string Levels;
			for (const std::string& Level : World.Levels)
			{
				Levels += (Levels.empty() ? "" : ", ") + Level;
			}
			Text.SetWord(Line, World.Name);
			if (World.Planet)
			{
				Text.SetWord(Line + " planet", WriteGameLevel(*World.Planet));
			}
			Text.SetWord(Line + " levels", Levels);
		}
		return Text.Write(Heading);
	}

	std::vector<FOwnEpisode> FindEpisodes(const std::filesystem::path& Player, const Mods::FModOptions& Options)
	{
		std::vector<FOwnEpisode> Episodes;
		for (const std::filesystem::path& Folder : Mods::FindFolders(Kind, Player, Options))
		{
			if (std::optional<FOwnEpisode> Episode = FOwnEpisode::Read(Folder))
			{
				Episodes.push_back(std::move(*Episode));
			}
		}
		return Episodes;
	}

	std::filesystem::path FolderOfEpisodes(const std::filesystem::path& Player) { return Mods::FolderOf(Kind, Player); }

	std::filesystem::path FolderOfEpisodes(const std::filesystem::path& Player, const std::string& Mod) { return Mods::FolderOf(Kind, Player, Mod); }

	Mods::FToShare ToShare(const FOwnEpisode& Episode, const std::filesystem::path& Player, const std::string& Mod)
	{
		Mods::FToShare What{.From = Episode.Folder, .To = FolderOfEpisodes(Player, Mod) / Episode.Folder.filename(), .Content = [] { return std::vector<Mods::FContentPart>(); }};
		What.Whole.emplace_back(EpisodeFile);
		for (const FOwnWorld& World : Episode.Worlds)
		{
			for (const std::string& Level : World.Levels)
			{
				What.Whole.push_back(FileIn(Level));
			}
		}
		return What;
	}
}
