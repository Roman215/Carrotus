#include "Library/GameLibrary.h"

#include "Library/GogInstalls.h"
#include "Support/PlayerGames.h"
#include "Support/ScratchFolder.h"

#include <algorithm>
#include <array>

using namespace Carrotus;
using Tests::FScratchFolder;

namespace
{
	/** What makes a folder a copy of an edition, and nothing more: its program under a name of its own and the files it needs. */
	void CopyEdition(EEdition Edition, const std::filesystem::path& To, const std::string& ProgramName)
	{
		const FGameFolder From(Tests::PlayerGames().Find(Edition)->Folder());
		std::filesystem::create_directories(To);
		std::filesystem::copy_file(Tests::PlayerGames().Find(Edition)->Program, To / ProgramName);
		for (const std::string_view File : EditionOf(Edition).Files)
		{
			std::filesystem::copy_file(From.Find(File), To / From.Find(File).filename());
		}
	}

	FGameLibrary FindIn(const std::filesystem::path& Folder, int32 Depth = SearchDepth)
	{
		const std::array Folders{Folder};
		return FindGames(Folders, Depth);
	}
}

TEST_CASE("Every edition is known by a key of its own, in the order of release", "[Library]")
{
	REQUIRE(KnownEditions().size() == static_cast<std::size_t>(EditionCount));
	for (std::size_t Index = 0; Index < KnownEditions().size(); ++Index)
	{
		const FEdition& Edition = KnownEditions()[Index];
		CHECK(static_cast<std::size_t>(Edition.Id) == Index);
		CHECK(FindEdition(Edition.Key) == &Edition);
		CHECK(Edition.ProgramSha1.size() == 40);
		CHECK_FALSE(Edition.Files.empty());
	}
	CHECK(FindEdition("jazz3") == nullptr);
}

TEST_CASE("The games GOG installed are found where they lie", "[Library]")
{
	const std::vector<std::filesystem::path> Folders = GogInstallFolders();
	if (Folders.empty())
	{
		SKIP("GOG has installed neither game here");
	}
	const FGameLibrary Library = FindGames(Folders);
	CHECK_FALSE(Library.Editions.empty());
	CHECK(Library.Unusable.empty());
	for (const FInstalledEdition& Found : Library.Editions)
	{
		CAPTURE(EditionOf(Found.Edition).Title);
		CHECK(std::filesystem::is_regular_file(Found.Program));
	}
	// The collection holds two programs, the second in a folder below the first's.
	CHECK((Library.Find(EEdition::Jazz1) == nullptr) == (Library.Find(EEdition::HolidayHare95) == nullptr));
}

TEST_CASE("An edition is known by its program's contents, at any depth, whatever its name", "[Library]")
{
	CARROTUS_REQUIRE_EDITION(Player, EEdition::HolidayHare95);
	const FScratchFolder Games("Depth");
	CopyEdition(EEdition::HolidayHare95, Games.Path / "My Games" / "Hare", "PLAY.EXE");
	Games.Write("My Games/Hare/ANOTHER.EXE", "MZ, but no program anyone knows");
	Games.Write("NOTES.EXE", "MZ");

	const FGameLibrary Library = FindIn(Games.Path);
	REQUIRE(Library.Editions.size() == 1);
	CHECK(Library.Editions[0].Edition == EEdition::HolidayHare95);
	CHECK(Library.Editions[0].Program.filename() == "PLAY.EXE");
	CHECK(Library.Unusable.empty());
	CHECK_FALSE(Library.HasEverything());
	CHECK(FindIn(Games.Path, 1).Editions.empty());
}

TEST_CASE("Of two copies of an edition the first folder's is kept", "[Library]")
{
	CARROTUS_REQUIRE_EDITION(Player, EEdition::HolidayHare95);
	const FScratchFolder First("First");
	const FScratchFolder Second("Second");
	CopyEdition(EEdition::HolidayHare95, First.Path / "Z", "JAZZ.EXE");
	CopyEdition(EEdition::HolidayHare95, Second.Path / "A", "JAZZ.EXE");

	const FGameLibrary Library = FindGames(First.Path, std::array{Second.Path});
	REQUIRE(Library.Find(EEdition::HolidayHare95) != nullptr);
	CHECK(Library.Find(EEdition::HolidayHare95)->Folder() == First.Path / "Z");
}

TEST_CASE("A copy that cannot be played is told, with the reason", "[Library]")
{
	const FScratchFolder Games("Unusable");
	Games.Write("Patched/Jazz2.exe", "MZ, a program changed by someone");
	Games.Write("Patched/Anims.j2a", "");
	Games.Write("Elsewhere/readme.txt", "no game");
	FGameLibrary Library = FindIn(Games.Path);
	CHECK(Library.Editions.empty());
	REQUIRE(Library.Unusable.size() == 1);
	CHECK(Library.Unusable[0].Game == EGame::Jazz2);
	CHECK(Library.Unusable[0].Folder == Games.Path / "Patched");
	CHECK(Library.Unusable[0].MissingFiles.empty());

	CARROTUS_REQUIRE_EDITION(Player, EEdition::HolidayHare95);
	const FScratchFolder Partial("Partial");
	CopyEdition(EEdition::HolidayHare95, Partial.Path, "JAZZ.EXE");
	std::filesystem::remove(FGameFolder(Partial.Path).Find("blocks.050"));
	Library = FindIn(Partial.Path);
	CHECK(Library.Editions.empty());
	REQUIRE(Library.Unusable.size() == 1);
	CHECK(Library.Unusable[0].MissingFiles == std::vector<std::string>{"blocks.050"});
}

TEST_CASE("Nothing is found in a folder that is not there", "[Library]")
{
	const FGameLibrary Library = FindIn(std::filesystem::temp_directory_path() / "CarrotusTests-NoSuchFolder");
	CHECK(Library.Editions.empty());
	CHECK(Library.Unusable.empty());
}

TEST_CASE("A game's files are read by their names in any case", "[Library]")
{
	const FScratchFolder Games("Names");
	Games.Write("Castle1.J2L", "level");
	Games.Write("BLOCKS.000", "tiles");
	const FGameFolder Folder(Games.Path);
	CHECK(Folder.Has("castle1.j2l"));
	CHECK(Folder.Names(".J2L") == std::vector<std::string>{"castle1.j2l"});
	CHECK(Folder.Names().size() == 2);
	const TResult<std::vector<uint8>> Bytes = Folder.Read("Blocks.000");
	REQUIRE(Bytes);
	CHECK(Bytes->size() == 5);
	CHECK_FALSE(Folder.Read("blocks.001"));
}
