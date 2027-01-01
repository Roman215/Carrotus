#include "KeptFiles.h"

#include "EpisodeList.h"
#include "OriginalSave.h"
#include "Shell/KeptLines.h"
#include "StageView.h"

#include <algorithm>
#include <sstream>

namespace Carrotus::Jazz2
{
	namespace
	{
		std::string ViewFile(std::string_view Level)
		{
			return LevelKey(Level) + ".view";
		}

		/** No file's name has one of these. */
		constexpr char BetweenNames = '\t';

		std::vector<FSeenLevel> ReadSeen(const std::optional<std::vector<uint8>>& Bytes)
		{
			std::vector<FSeenLevel> Seen;
			for (const std::string& Line : ReadKeptLines(Bytes))
			{
				std::istringstream Names(Line);
				FSeenLevel Level;
				if (std::getline(Names, Level.Episode, BetweenNames) && std::getline(Names, Level.Level, BetweenNames))
				{
					std::getline(Names, Level.LeftLevel, BetweenNames);
					Seen.push_back(std::move(Level));
				}
			}
			return Seen;
		}
	}

	FFinishedEpisodes ReadFinishedEpisodes(const std::optional<std::vector<uint8>>& Bytes)
	{
		const std::vector<std::string> Lines = ReadKeptLines(Bytes);
		return {Lines.begin(), Lines.end()};
	}

	FKeptFiles::FKeptFiles(const FGameFiles& InFiles, IShellHost& InHost)
		: Scores(FirstHighScores(InFiles.Tables.ScoreNames)), Slots(InHost, SlotFile), Files(InFiles), Host(InHost), Finished(ReadFinishedEpisodes(InHost.Kept(EpisodesFile))), Seen(ReadSeen(InHost.Kept(StagesFile)))
	{
		Latest = Seen.empty() ? 0 : Seen.size() - 1;
		std::optional<std::vector<uint8>> Bytes = Host.Kept(FHighScores::FileName);
		if (!Bytes)
		{
			TResult<std::vector<uint8>> Original = Files.Folder.Read(FHighScores::FileName);
			Bytes = Original ? std::optional(std::move(Original.Value())) : std::nullopt;
		}
		if (Bytes)
		{
			if (const TResult<FHighScores> Read = ReadHighScores(*Bytes, Files.Tables.Version))
			{
				Scores = Read.Value();
			}
		}
	}

	bool FKeptFiles::KeepScores()
	{
		return Host.Keep(FHighScores::FileName, WriteHighScores(Scores, Files.Tables.Version));
	}

	void FKeptFiles::Finish(std::string_view Episode)
	{
		if (Finished.insert(LevelKey(Episode)).second)
		{
			Host.Keep(EpisodesFile, WriteKeptLines(Finished));
		}
	}

	void FKeptFiles::KeepSeen(FSeenLevel Level)
	{
		for (std::string* const Name : {&Level.Episode, &Level.Level, &Level.LeftLevel})
		{
			*Name = LevelKey(*Name);
		}
		const auto Known = std::ranges::find_if(Seen, [&Level](const FSeenLevel& Each) { return Each.Episode == Level.Episode && Each.Level == Level.Level; });
		Latest = static_cast<std::size_t>(Known - Seen.begin());
		if (Known != Seen.end())
		{
			return;
		}
		Seen.push_back(std::move(Level));
		std::vector<std::string> Lines;
		for (const FSeenLevel& Each : Seen)
		{
			Lines.push_back(Each.Episode + BetweenNames + Each.Level + (Each.LeftLevel.empty() ? "" : BetweenNames + Each.LeftLevel));
		}
		Host.Keep(StagesFile, WriteKeptLines(Lines));
	}

	std::optional<FColouredPicture> FKeptFiles::ViewOf(std::string_view Level) const
	{
		const std::optional<std::vector<uint8>> Bytes = Host.Kept(ViewFile(Level));
		return Bytes ? ReadStageView(*Bytes) : std::nullopt;
	}

	void FKeptFiles::KeepView(std::string_view Level, const FColouredPicture& View)
	{
		Host.Keep(ViewFile(Level), WriteStageView(View));
	}

	std::string FKeptFiles::SlotFile(int32 Slot)
	{
		constexpr std::size_t Digits = 3;
		const std::string Number = std::to_string(Slot);
		return "SAVEGAME." + std::string(Digits - Number.size(), '0') + Number;
	}

	std::optional<FSavedLevel> FKeptFiles::Load(int32 Slot) const
	{
		if (const std::optional<std::vector<uint8>> Kept = Host.Kept(SlotFile(Slot)))
		{
			TResult<FSavedLevel> Game = ReadSavedLevel(*Kept);
			return Game ? std::optional(std::move(Game.Value())) : std::nullopt;
		}
		const TResult<std::vector<uint8>> Original = Files.Folder.Read(SlotFile(Slot));
		TResult<FOriginalSave> Read = Original ? ReadOriginalSave(Original.Value(), Files.Tables.Version) : TResult<FOriginalSave>(Original.Error());
		if (!Read)
		{
			return std::nullopt;
		}
		const std::vector<FEpisode> Episodes = ReadEpisodes(Files, *this);
		if (const auto Place = static_cast<std::size_t>(Read.Value().Episode); Place < Episodes.size())
		{
			Read.Value().Game.Episode = Episodes[Place].File;
		}
		return std::move(Read.Value().Game);
	}

	bool FKeptFiles::Save(int32 Slot, const FSavedLevel& Game)
	{
		return Host.Keep(SlotFile(Slot), WriteSavedLevel(Game));
	}
}
