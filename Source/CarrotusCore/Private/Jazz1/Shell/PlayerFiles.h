#pragma once

#include "Jazz1/Formats/HighScores.h"
#include "Jazz1/Formats/SavedGame.h"
#include "Library/GameFolder.h"
#include "Shell/SaveSlots.h"
#include "Shell/ShellHost.h"

#include <optional>
#include <vector>

namespace Carrotus::Jazz1
{
	/** A level somebody has played in. */
	struct FSeenLevel
	{
		int32 Episode = 0;
		int32 World = 0;
		int32 Level = 0;
		/** They came there by a secret way. */
		bool bIsSecret = false;
	};

	/**
	 * The player's saved games and high scores, in the game's own files: the port's are kept among its saves, and as long as
	 * there is none, the one in the game's folder counts, which is never written.
	 */
	class FPlayerFiles
	{
	public:
		FPlayerFiles(const FGameFolder& InFolder, IShellHost& InHost, const std::array<std::string, FHighScores::Count>& FirstNames);

		FHighScores Scores;
		bool KeepScores();

		FSaveSlots Slots;
		std::optional<FSavedName> NameOf(int32 Slot) const;
		std::optional<FSavedGame> Load(int32 Slot) const;
		bool Save(int32 Slot, const FSavedGame& Game);

		static constexpr std::string_view StagesFile = "Stages.txt";
		/** Episode by episode, and there world by world. */
		const std::vector<FSeenLevel>& SeenLevels() const { return Seen; }
		void KeepSeen(const FSeenLevel& Level);
		/** The one that was played last, or the last there is; nothing where there is none. */
		const FSeenLevel* LatestSeen() const { return Latest < Seen.size() ? &Seen[Latest] : nullptr; }

	private:
		std::optional<std::vector<uint8>> Read(std::string_view File) const;

		const FGameFolder& Folder;
		IShellHost& Host;
		std::vector<FSeenLevel> Seen;
		std::size_t Latest = 0;
	};
}
