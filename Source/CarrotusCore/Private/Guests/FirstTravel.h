#pragma once

#include "Guests/Planets.h"
#include "Jazz1/Menus/Menus.h"
#include "Jazz2/Play/FirstJazz.h"
#include "Jazz2/Shell/LevelWay.h"
#include "Library/GameLibrary.h"

#include <memory>

namespace Carrotus
{
	/** The first game's way from level to level for the second, from the player's copies: Holiday Hare 95's may be missing. Its sounds are those that Jazz has brought along. */
	TResult<std::unique_ptr<Jazz2::ILevelWay>> OpenFirstTravel(
		const FInstalledEdition& FirstGame, const std::optional<FInstalledEdition>& HolidayHare, const Jazz2::FFirstJazz& Jazz, uint32 Seed);
}

namespace Carrotus::Guests
{
	/** "Loading", and then the flight through the stars to another planet. */
	class FFirstTravel final : public Jazz2::ILevelWay, private Jazz1::IMenuHost
	{
	public:
		FFirstTravel(Jazz1::FMenuArt InArt, FPlanets InPlanets, int32 InPlanetSound, int32 InLandingSound, uint32 Seed);

		TScript<> ShowLoading(std::string LevelName) override;
		TScript<bool> Travel(FWorldToReach To, std::string LevelName) override;
		void BeginStep(const FStepInput& Input, const FControlBindings& Controls, int32 Width) override;
		void EndStep() override;
		const FCanvasScreen& Screen() const override { return Canvas; }
		std::vector<Jazz2::FSoundOrder> TakeSounds() override { return std::exchange(Sounds, {}); }

	private:
		void StartLevelSound(uint8 Sound) override;
		// No menu is ever opened here.
		void StartSound(Jazz1::EMenuSound) override {}
		Jazz1::FHighScores HighScores() override { return {}; }
		void SetHighScores(const Jazz1::FHighScores&) override {}
		bool SaveHighScores() override { return false; }
		std::optional<Jazz1::FSavedName> SavedGame(int32) override { return std::nullopt; }

		Jazz1::FMenuArt Art;
		FPlanets Planets;
		int32 PlanetSound;
		int32 LandingSound;
		Jazz1::FMenus Menus;
		FCanvasScreen Canvas;
		int32 ScreenWidth = Jazz1::FMenuPage::Width;
		std::vector<Jazz2::FSoundOrder> Sounds;
		int32 Voice = 0;
		/** The world of the last level, even if that was in another game. */
		std::string Here;
	};
}
