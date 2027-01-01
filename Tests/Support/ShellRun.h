#pragma once

#include "Input/HeldKeys.h"
#include "Library/GameFolder.h"
#include "Presentation/FrameRaster.h"
#include "Shell/GameShell.h"
#include "Shell/ShellHost.h"

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace Carrotus::Tests
{
	/** A platform with nothing behind it, which remembers what the game asked for. */
	class FMadeUpHost final : public IShellHost
	{
	public:
		const FPlayerSettings& Settings() const override { return Chosen; }
		void ChangeSettings(const FPlayerSettings& Settings) override;
		std::vector<FDisplaySize> WindowSizes() const override { return {{1280, 720}, {1600, 900}, {1920, 1080}}; }
		FDisplaySize WindowSize() const override { return Chosen.Display.WindowSize.IsSet() ? Chosen.Display.WindowSize : FDisplaySize{1600, 900}; }
		std::optional<std::vector<uint8>> Kept(std::string_view File) const override;
		std::optional<std::vector<uint8>> KeptBy(EEdition Edition, std::string_view File) const override;
		std::vector<std::string> NamesKept() const override;
		std::vector<std::string> NamesKeptBy(EEdition Edition) const override;
		bool Keep(std::string_view File, std::span<const uint8> Bytes) override;
		FDay Today() const override { return Day; }
		uint32 Seed() const override { return Dice; }
		std::vector<EEdition> OtherGames() const override { return Others; }
		std::optional<FInstalledEdition> Installed(EEdition Edition) const override;
		std::filesystem::path PlayersFolder() const override { return Player; }
		bool CanShowFiles() const override { return true; }
		void ShowFile(const std::filesystem::path& Path) override { WasShown = Path; }
		bool HasController(int32 Number) const override { return Number < Controllers; }
		EControllerKind KindOfController(int32 Number) const override { return Kinds[static_cast<std::size_t>(Number)]; }
		bool IsCapsLockOn() const override { return bCapsLock; }
		void GoTo(const FGameEntry& Entry) override { WentTo = Entry; }
		FUpdateCheck* Updates() override { return Version; }
		bool IsTouched() const override { return bTouched; }

		FPlayerSettings Chosen;
		int32 Changes = 0;
		std::map<std::string, std::vector<uint8>, std::less<>> Files;
		std::map<EEdition, std::map<std::string, std::vector<uint8>, std::less<>>> FilesOfOthers;
		/** Files can be written. */
		bool bKeeps = true;
		FDay Day{6, 1};
		uint32 Dice = 1;
		std::vector<EEdition> Others;
		/** Copies of games there are for the one that runs to take guests from. */
		std::vector<FInstalledEdition> Lent;
		int32 Controllers = 1;
		std::array<EControllerKind, ControllerCount> Kinds{};
		bool bCapsLock = false;
		std::optional<FGameEntry> WentTo;
		/** Where the player keeps mods; nowhere at first. */
		std::filesystem::path Player;
		std::filesystem::path WasShown;
		/** Told on the titles; none at first. */
		FUpdateCheck* Version = nullptr;
		bool bTouched = false;
	};

	/** Where every list of saved games begins: the slot that was used last. */
	int32 LatestSlot(const FMadeUpHost& Host);

	/** A game with somebody at its keys. */
	class FShellRun
	{
	public:
		FShellRun(std::unique_ptr<IGameShell> InGame, const FMadeUpHost& InHost) : Game(std::move(InGame)), Host(InHost) {}

		void Press(std::string_view Key, int32 Controller = 0) { Keys.Press(Key, Controller); }
		void Release(std::string_view Key, int32 Controller = 0) { Keys.Release(Key, Controller); }
		void Repeat(std::string_view Key, int32 Controller = 0) { Keys.Repeat(Key, Controller); }
		/** A controller goes away, or comes back. */
		void Lose(int32 Controller) { Keys.Lose(Controller); }
		void Find(int32 Controller) { Keys.Find(Controller); }
		/** The mouse goes there, in pixels of the display. */
		void PointAt(FPointerPlace Place) { Keys.PointAt(Place); }
		/** And is pressed there. */
		void Click(FPointerPlace Place, int32 StepsAfter = 10);
		void Step(int32 Count = 1);
		int32 StepsDone() const { return Done; }
		/** The same on one of several controllers. */
		void TapOn(int32 Controller, std::string_view Button, int32 StepsAfter = 10);
		/** From there to another slot, in a list that is open. */
		void GoToSlot(int32 Slot, int32 StepsAfter = 10);
		/** A key goes down, and up again a few steps later. */
		void Tap(std::string_view Key, int32 StepsAfter = 10);
		void Type(std::string_view Text);
		/**
		 * "20:Enter 40:+Right 90:-Right 95:'TEXT": what happens before which step: a key is tapped, goes down, goes up, or
		 * something is written. Look is called after every so many steps.
		 */
		void Play(std::string_view Script, int32 Steps, int32 Every = 0, const std::function<void(int32)>& Look = {});

		/** How far down each layer is seen from: where the camera is, by what does not go by the screen's width. */
		std::vector<int32> CameraHeights() const;
		/** What the latest step shows, a pixel for a pixel. */
		FRaster Picture();
		/** The same as its display shows it, in colours. */
		FColourRaster OnDisplay();
		/** So much of it is not black. */
		double Brightness();
		/** How far the sound of the next seconds swings, up to 32768. */
		int32 Loudness(int32 Seconds = 1);

		std::unique_ptr<IGameShell> Game;

	private:
		const FMadeUpHost& Host;
		FHeldKeys Keys;
		struct FTap
		{
			std::string Key;
			int32 StepsLeft;
		};
		void PressShortly(std::string_view Key);

		std::vector<FTap> Taps;
		int32 Done = 0;
	};
}
