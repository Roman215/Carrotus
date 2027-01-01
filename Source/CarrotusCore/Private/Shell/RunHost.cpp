#include "RunHost.h"

#include "Foundation/PathText.h"
#include "Foundation/WholeFiles.h"
#include "Shell/GameProgram.h"
#include "Shell/PlayersGames.h"

#include <algorithm>
#include <chrono>
#include <system_error>
#include <utility>

namespace Carrotus
{
	namespace
	{
		std::filesystem::path NameOf(std::string_view Utf8) { return std::u8string(Utf8.begin(), Utf8.end()); }
	}

	FRunHost::FRunHost(IGameProgram& InProgram, const FPlayersGames& InGames, EEdition InEdition, std::filesystem::path InSavesFolder, std::filesystem::path InModsFolder)
		: Program(InProgram), Games(InGames), Edition(InEdition), SavesFolder(std::move(InSavesFolder)), ModsFolder(std::move(InModsFolder))
	{
	}

	const FPlayerSettings& FRunHost::Settings() const { return Program.Settings(); }
	void FRunHost::ChangeSettings(const FPlayerSettings& Settings) { Program.ChangeSettings(Settings); }
	std::vector<FDisplaySize> FRunHost::WindowSizes() const { return Program.WindowSizes(); }
	FDisplaySize FRunHost::WindowSize() const { return Program.WindowSize(); }
	bool FRunHost::CanShowFiles() const { return Program.CanShowFiles(); }
	void FRunHost::ShowFile(const std::filesystem::path& Path) { Program.ShowFile(Path); }
	bool FRunHost::HasController(int32 Number) const { return Program.HasController(Number); }
	EControllerKind FRunHost::KindOfController(int32 Number) const { return Program.KindOfController(Number); }
	bool FRunHost::IsCapsLockOn() const { return Program.IsCapsLockOn(); }
	FDay FRunHost::Today() const { return Program.Today(); }
	bool FRunHost::IsTouched() const { return Program.IsTouched(); }
	bool FRunHost::CanAddGames() const { return Program.CanAddGames(); }
	void FRunHost::AddGames() { Program.AddGames(); }
	FUpdateCheck* FRunHost::Updates() { return Program.Updates(); }

	std::filesystem::path FRunHost::FolderOf(EEdition Owner) const
	{
		return SavesFolder / NameOf(EditionOf(Owner).Key);
	}

	std::optional<std::vector<uint8>> FRunHost::KeptBy(EEdition Other, std::string_view File) const
	{
		const std::filesystem::path Path = FolderOf(Other) / NameOf(File);
		TResult<std::optional<std::vector<uint8>>> Read = ReadWholeFile(Path);
		if (!Read)
		{
			Program.Tell(ETold::Trouble, PathText(Path) + " cannot be read: " + Read.Error().Message);
			return std::nullopt;
		}
		return std::move(*Read);
	}

	std::vector<std::string> FRunHost::NamesKeptBy(EEdition Other) const
	{
		std::vector<std::string> Names;
		std::error_code Error;
		for (std::filesystem::directory_iterator Each(FolderOf(Other), Error), End; !Error && Each != End; Each.increment(Error))
		{
			std::error_code Unknown;
			if (Each->is_regular_file(Unknown))
			{
				Names.push_back(PathText(Each->path().filename()));
			}
		}
		std::ranges::sort(Names);
		return Names;
	}

	bool FRunHost::Keep(std::string_view File, std::span<const uint8> Bytes)
	{
		const std::filesystem::path Path = FolderOf(Edition) / NameOf(File);
		if (const std::optional<FError> Failed = ReplaceWholeFile(Path, Bytes))
		{
			Program.Tell(ETold::Trouble, PathText(Path) + " cannot be written: " + Failed->Message);
			return false;
		}
		return true;
	}

	uint32 FRunHost::Seed() const
	{
		return static_cast<uint32>(std::chrono::steady_clock::now().time_since_epoch().count());
	}

	std::vector<EEdition> FRunHost::OtherGames() const
	{
		std::vector<EEdition> Others;
		for (const FInstalledEdition& Found : Games.Library().Editions)
		{
			if (Found.Edition != Edition)
			{
				Others.push_back(Found.Edition);
			}
		}
		return Others;
	}

	std::optional<FInstalledEdition> FRunHost::Installed(EEdition Other) const
	{
		const FInstalledEdition* const Found = Games.Library().Find(Other);
		return Found != nullptr ? std::optional(*Found) : std::nullopt;
	}
}
