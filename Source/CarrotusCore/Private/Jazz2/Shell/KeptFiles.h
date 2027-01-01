#pragma once

#include "GameFiles.h"
#include "Jazz2/Formats/ScoreFile.h"
#include "Jazz2/Shell/SavedLevel.h"
#include "Presentation/ColouredPicture.h"
#include "Shell/SaveSlots.h"
#include "Shell/ShellHost.h"

#include <optional>
#include <set>
#include <string>
#include <vector>

namespace Carrotus::Jazz2
{
	/** By their files, as LevelKey has the names. */
	using FFinishedEpisodes = std::set<std::string, std::less<>>;
	/** Those in the port's file of them; none where there is none. */
	FFinishedEpisodes ReadFinishedEpisodes(const std::optional<std::vector<uint8>>& Bytes);

	/** A level of an episode somebody has played in, all by their files as LevelKey has the names. */
	struct FSeenLevel
	{
		std::string Episode;
		std::string Level;
		/** For a side level the one that leads there. */
		std::string LeftLevel;
	};

	/**
	 * What the player has done so far: the high scores, the episodes they have finished, the levels they have seen and the games
	 * they have saved. The port's files are kept among its saves; as long as there is none, the original's in the game's folder
	 * counts, which is never written.
	 */
	class FKeptFiles
	{
	public:
		/** The original's. */
		static constexpr int32 SlotCount = 5;
		static constexpr std::string_view EpisodesFile = "Episodes.txt";
		static constexpr std::string_view StagesFile = "Stages.txt";

		FKeptFiles(const FGameFiles& InFiles, IShellHost& InHost);

		FHighScores Scores;
		bool KeepScores();

		const FFinishedEpisodes& FinishedEpisodes() const { return Finished; }
		void Finish(std::string_view Episode);

		/** In the order in which they were first played. */
		const std::vector<FSeenLevel>& SeenLevels() const { return Seen; }
		void KeepSeen(FSeenLevel Level);
		/** The one that was played last, or the last there is; nothing where there is none. */
		const FSeenLevel* LatestSeen() const { return Latest < Seen.size() ? &Seen[Latest] : nullptr; }
		/** What a level looks like where it begins; nothing before it was kept. */
		std::optional<FColouredPicture> ViewOf(std::string_view Level) const;
		void KeepView(std::string_view Level, const FColouredPicture& View);

		FSaveSlots Slots;
		static std::string SlotFile(int32 Slot);
		/** Nothing for a slot without a game that can be read. */
		std::optional<FSavedLevel> Load(int32 Slot) const;
		bool Save(int32 Slot, const FSavedLevel& Game);

	private:
		const FGameFiles& Files;
		IShellHost& Host;
		FFinishedEpisodes Finished;
		std::vector<FSeenLevel> Seen;
		std::size_t Latest = 0;
	};
}
