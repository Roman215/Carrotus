#pragma once

#include "Jazz1/Formats/Planet.h"
#include "Jazz1/Menus/PlayWindow.h"

#include <map>
#include <optional>
#include <string_view>
#include <vector>

namespace Carrotus::Tests
{
	/** Something done in the menus, as the oracle's scripts have it too. */
	struct FMenuCase
	{
		/** Which screen. */
		std::string_view Name;
		/** What more it wants to know. */
		int32 First;
		int32 Second;
		uint32 Seed;
		bool bChristmas;
		/** The episodes the player's copy lacks, a bit for each. */
		uint32 Missing;
		/** "20:down 45:enter 60:-down 80:'SOME<TEXT'": what goes down, or up again after a -, in which step; < is Backspace. */
		std::string_view Script;
		int32 Steps;
		std::string_view Digest;
	};

	/** The game's menus as the player's copy has them, less what a case takes away. */
	Jazz1::FMenuArt ArtOf(const Jazz1::FMenuArt& Art, const FMenuCase& Case);

	/** Shows a screen step by step while its case presses the keys. */
	class FMenuCaseRun final : private Jazz1::IMenuHost
	{
	public:
		FMenuCaseRun(const FGameFolder& Folder, const Jazz1::FMenuArt& Art, const FMenuCase& InCase, int32 Margin = 0);

		/** False with the last step. */
		bool Step();
		std::span<const uint8> Pixels() const;
		/** All black over a level, whose colours are not the menus'. */
		FColourSet Colours() const;
		const Jazz1::FPlayWindow& PlayWindow() const { return Window; }
		/** The sounds the latest step has started. */
		const std::vector<int32>& Sounds() const { return Started; }
		const std::vector<int32>& Outcome() const { return Decided; }

	private:
		struct FMove
		{
			uint32 Down = 0;
			uint32 Up = 0;
			std::string Typed;
		};

		void StartSound(Jazz1::EMenuSound Sound) override;
		void StartLevelSound(uint8 Sound) override;
		Jazz1::FHighScores HighScores() override;
		void SetHighScores(const Jazz1::FHighScores& InScores) override;
		bool SaveHighScores() override;
		std::optional<Jazz1::FSavedName> SavedGame(int32 Slot) override;

		bool IsInPlay() const { return Case.Name.ends_with(" in play"); }
		void ReadScript();
		TScript<> Run();
		TScript<> RunShell();
		Jazz1::FPlanet PlanetOf(int32 World) const;

		const FGameFolder& Folder;
		const FMenuCase& Case;
		std::map<int32, FMove> Moves;
		uint32 Held = 0;
		int32 StepsDone = 0;
		std::vector<int32> Started;
		std::vector<int32> Decided;
		Jazz1::FHighScores Scores;
		Jazz1::FMenus Menus;
		Jazz1::FPlayWindow Window;
		FScriptRun Script;
	};
}
