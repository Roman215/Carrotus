#pragma once

#include "Shell/ShellHost.h"

namespace Carrotus
{
	class FPlayersGames;
	class IGameProgram;

	/** What one game asks of the port: from the program, its files among the saves, and the other games. */
	class FRunHost final : public IShellHost
	{
	public:
		FRunHost(IGameProgram& InProgram, const FPlayersGames& InGames, EEdition InEdition, std::filesystem::path InSavesFolder, std::filesystem::path InModsFolder);

		const FPlayerSettings& Settings() const override;
		void ChangeSettings(const FPlayerSettings& Settings) override;
		std::vector<FDisplaySize> WindowSizes() const override;
		FDisplaySize WindowSize() const override;
		std::optional<std::vector<uint8>> Kept(std::string_view File) const override { return KeptBy(Edition, File); }
		std::optional<std::vector<uint8>> KeptBy(EEdition Other, std::string_view File) const override;
		std::vector<std::string> NamesKept() const override { return NamesKeptBy(Edition); }
		std::vector<std::string> NamesKeptBy(EEdition Other) const override;
		bool Keep(std::string_view File, std::span<const uint8> Bytes) override;
		std::filesystem::path PlayersFolder() const override { return ModsFolder; }
		bool CanShowFiles() const override;
		void ShowFile(const std::filesystem::path& Path) override;
		bool HasController(int32 Number) const override;
		EControllerKind KindOfController(int32 Number) const override;
		bool IsCapsLockOn() const override;
		FDay Today() const override;
		bool IsTouched() const override;
		bool CanAddGames() const override;
		void AddGames() override;
		FUpdateCheck* Updates() override;
		uint32 Seed() const override;
		std::vector<EEdition> OtherGames() const override;
		std::optional<FInstalledEdition> Installed(EEdition Other) const override;
		void GoTo(const FGameEntry& Entry) override { Wanted = Entry; }

		/** Where the player goes over to, once they have chosen another game. */
		const std::optional<FGameEntry>& NextGame() const { return Wanted; }

	private:
		std::filesystem::path FolderOf(EEdition Owner) const;

		IGameProgram& Program;
		const FPlayersGames& Games;
		const EEdition Edition;
		const std::filesystem::path SavesFolder;
		const std::filesystem::path ModsFolder;
		std::optional<FGameEntry> Wanted;
	};
}
