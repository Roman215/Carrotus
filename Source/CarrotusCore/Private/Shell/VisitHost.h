#pragma once

#include "Shell/GameEntry.h"
#include "Shell/ShellHost.h"

#include <memory>

namespace Carrotus
{
	/**
	 * What a game asks while somebody from the other one visits it. They play as they do at home: with the HUD they have there unless one
	 * is chosen for this game, and in its style and with its weapons once both games are finished. The style the visited game reads for
	 * itself is that of the home; what is changed in it during the visit is changed at home. All else goes to the host below.
	 */
	class FVisitHost final : public IShellHost
	{
	public:
		/** Nothing for a visit between two editions of one game, which have their settings in common. */
		static std::unique_ptr<FVisitHost> For(IShellHost& Below, const FGameEntry& Entry);

		/** The settings below may have changed. */
		void Follow();

		const FPlayerSettings& Settings() const override { return Shown; }
		void ChangeSettings(const FPlayerSettings& Settings) override;
		std::vector<FDisplaySize> WindowSizes() const override { return Below.WindowSizes(); }
		FDisplaySize WindowSize() const override { return Below.WindowSize(); }
		std::optional<std::vector<uint8>> Kept(std::string_view File) const override { return Below.Kept(File); }
		std::optional<std::vector<uint8>> KeptBy(EEdition Edition, std::string_view File) const override { return Below.KeptBy(Edition, File); }
		std::vector<std::string> NamesKept() const override { return Below.NamesKept(); }
		std::vector<std::string> NamesKeptBy(EEdition Edition) const override { return Below.NamesKeptBy(Edition); }
		bool Keep(std::string_view File, std::span<const uint8> Bytes) override { return Below.Keep(File, Bytes); }
		std::filesystem::path PlayersFolder() const override { return Below.PlayersFolder(); }
		bool CanShowFiles() const override { return Below.CanShowFiles(); }
		void ShowFile(const std::filesystem::path& Path) override { Below.ShowFile(Path); }
		bool HasController(int32 Number) const override { return Below.HasController(Number); }
		EControllerKind KindOfController(int32 Number) const override { return Below.KindOfController(Number); }
		bool IsCapsLockOn() const override { return Below.IsCapsLockOn(); }
		FDay Today() const override { return Below.Today(); }
		bool IsTouched() const override { return Below.IsTouched(); }
		bool CanAddGames() const override { return Below.CanAddGames(); }
		void AddGames() override { Below.AddGames(); }
		FUpdateCheck* Updates() override { return Below.Updates(); }
		uint32 Seed() const override { return Below.Seed(); }
		std::vector<EEdition> OtherGames() const override { return Below.OtherGames(); }
		std::optional<FInstalledEdition> Installed(EEdition Edition) const override { return Below.Installed(Edition); }
		std::optional<EGame> ComesFrom() const override { return Home; }
		void GoTo(const FGameEntry& Entry) override { Below.GoTo(Entry); }

	private:
		FVisitHost(IShellHost& InBelow, EGame InHome, bool bIsForOwn);

		/** The other game's in each one's place; done twice it is undone. */
		FPlayerSettings Exchanged(FPlayerSettings Settings) const;
		/** The settings below as the visited game has them. */
		void Take();

		IShellHost& Below;
		const EGame Home;
		/** Nobody chooses the style of a game before both are finished, the visitor neither, but where a player has made the episode: who did says whose style it is for. */
		const bool bHasStyle;
		/** Holds for the visit alone. Who comes from the second game has it as there, unless the first is set to the farther one; from the first one the second is seen as it is set to. */
		ELike Camera;
		FPlayerSettings Seen;
		FPlayerSettings Shown;
	};
}
