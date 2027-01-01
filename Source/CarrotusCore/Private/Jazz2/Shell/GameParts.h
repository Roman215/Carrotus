#pragma once

#include "Jazz2/Menus/Menus.h"
#include "Jazz2/Picture/PlayPicture.h"
#include "LevelWay.h"
#include "OwnCharacters.h"
#include "Presentation/ScreenFit.h"
#include "Shell/Script.h"
#include "Shell/Shakes.h"

#include <memory>
#include <optional>
#include <string>

namespace Carrotus::Jazz2
{
	/** A level that is played, with what shows it. */
	struct FLevelInPlay
	{
		FLevelInPlay(FPlayWorld InWorld, FPlayArt Art, IPlayPanel* Panel) : World(std::move(InWorld)), Picture(World, std::move(Art), Panel) {}

		/** That of the first two players. */
		std::array<int32, 2> LightNow() const { return {State.Players[0].LightNow, State.Players[1].LightNow}; }

		FPlayWorld World;
		FPlayState State;
		FPlayOutput Output;
		FPlayPicture Picture;
		/** As it was when its players went off into a side level, which they reach a little later. */
		std::shared_ptr<const FPlayState> Left;
		/** The episode it is of as far as that is known, and the level's name, or that of the one it is a side level of. */
		std::string Episode;
		std::string Name;
		/** Found when a panel first asks for it. */
		std::optional<FPlaceInGame> Place;
		/** A boss's song plays in place of the level's. */
		bool bHasBossSong = false;
	};

	/** Whose picture the screen shows. */
	enum class EShown : uint8
	{
		Menus,
		Level,
		/** What another game has between two levels. */
		Way,
	};

	/** Everything the scripts of the second game's shell work with. */
	class FGameParts
	{
	public:
		FGameParts(FGameFiles InFiles, FMenuArt Art, IShellHost& InHost);
		FGameParts(const FGameParts&) = delete;
		FGameParts& operator=(const FGameParts&) = delete;

		/** The menus' stage has the screen from now on, or the level. No key pressed for the other is theirs. */
		void ShowMenus();
		void ShowLevel();
		void ShowWay();

		/** All that was heard gives way to a song by its file, if there is one, and grows louder. */
		void BeginSound(std::string_view SongFile, bool bLoops = true);
		/** The same after a way that is still heard: neither gives way to the other. */
		void AddSong(std::string_view SongFile);
		/** Nothing is heard any more, at once. */
		void Silence();
		/** The screen is black until nothing is heard any more. */
		TScript<> EndSound();
		std::shared_ptr<const FModule> ReadSong(std::string_view File) const;

		/** Fits all that is shown to the area there is for it, by the player's settings. */
		void FitToArea();
		/** Shows as much of the level as the picture does; one that has just been read needs it in any case. */
		void FitLevel(bool bIsNew = false);
		const FPlayerSettings& Settings() const { return Host.Settings(); }
		/** Whether the next level is reached the first game's way: by whoever plays it with that game's HUD. */
		bool HasFirstWay(const FSavedLevel& Coming) const { return Way != nullptr && HasFirstHud(Coming.Mode, static_cast<int32>(Coming.Players.size())); }

		FGameFiles Files;
		IShellHost& Host;
		FKeptFiles Kept;
		FGameSound Sound;
		FOwnCharacters Own;
		FMenus Menus;
		FShakes Shakes;

		/** What of the display there is for the game, and the picture that fits it. */
		FDisplaySize Area{640, 480};
		FPixelScale Scale;
		int32 Width = 640;
		int32 Height = 480;
		/** The same for the level that is played, which can be seen from nearer. */
		FScreenFit LevelFit;
		/** The first game's, where the player has that too. It outlives the level. */
		std::unique_ptr<IPlayPanel> Panel;
		std::unique_ptr<ILevelWay> Way;
		FScreenFit WayFit;
		std::unique_ptr<FLevelInPlay> Level;
		uint32 LevelsBegun = 0;
		/** As the original has it, a level begins as bright as its players were when they left the one before, and a game's first as the last level that was read is at its darkest. */
		std::array<int32, 2> LightBefore{};
		int32 LeastLight = 0;
		EShown Shown = EShown::Menus;
		/** Keys mean what they do in play. */
		bool bPlays = false;
		/** What plays is a recording, which only goes as it went by the original's rules. */
		bool bShowsRecording = false;
		bool bIsOver = false;

	private:
		/** That HUD is for who plays alone, and no recording was made with it. */
		bool HasFirstHud(EGameMode Mode, int32 PlayerCount) const;
		bool ShowsPanel() const { return Panel != nullptr && HasFirstHud(Level->World.Mode, Level->World.PlayerCount); }
		/** Finds LevelFit, and how the level lies in the area with it. */
		FPlayFit FitCamera();
		FPanelFit FitPanel(const FPlayFit& Fit) const;

		bool bAllAwake = true;
	};
}
