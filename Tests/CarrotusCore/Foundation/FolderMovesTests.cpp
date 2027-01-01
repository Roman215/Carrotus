#include "Foundation/FolderMoves.h"
#include "Support/ScratchFolder.h"

#include <catch_amalgamated.hpp>

#include <array>

using namespace Carrotus;

TEST_CASE("Folders move together: where one cannot, those before it are put back", "[Foundation]")
{
	const Tests::FScratchFolder Scratch("FolderMoves");
	Scratch.Write("A/Inner/file", "a");
	Scratch.Write("A/Kept", "mine");
	Scratch.Write("B/file", "b");
	Scratch.Write("New/A/Kept", "theirs");
	Scratch.Write("Blocked", "a file");
	const std::array<FFolderMove, 2> Moves{{{Scratch.Path / "A", Scratch.Path / "New" / "A"}, {Scratch.Path / "B", Scratch.Path / "Blocked" / "B"}}};

	const std::optional<FError> Failed = MoveFolders(Moves);
	REQUIRE(Failed);
	CHECK(Failed->Message.find("cannot move") != std::string::npos);
	CHECK(Scratch.Read("A/Inner/file") == "a");
	CHECK(Scratch.Read("A/Kept") == "mine");
	CHECK(Scratch.Read("B/file") == "b");
	CHECK(Scratch.Read("New/A/Kept") == "theirs");
	CHECK_FALSE(std::filesystem::exists(Scratch.Path / "New" / "A" / "Inner"));

	// The one that blocked gone, they move; a name taken at the new place keeps its file, and a folder that is not there is no fault.
	std::filesystem::remove(Scratch.Path / "Blocked");
	REQUIRE_FALSE(MoveFolders(Moves));
	CHECK(Scratch.Read("New/A/Inner/file") == "a");
	CHECK(Scratch.Read("New/A/Kept") == "theirs");
	CHECK(Scratch.Read("A/Kept") == "mine");
	CHECK(Scratch.Read("Blocked/B/file") == "b");
	CHECK_FALSE(std::filesystem::exists(Scratch.Path / "B"));
	REQUIRE_FALSE(MoveFolders(std::span(Moves).last(1)));
}

TEST_CASE("A folder with a relative link stays where the link leads", "[Foundation]")
{
	const Tests::FScratchFolder Scratch("FolderLinks");
	Scratch.Write("Synced/file", "synced");
	Scratch.Write("Home/A/file", "a");
	std::error_code Error;
	std::filesystem::create_directory_symlink(std::filesystem::path("..") / ".." / "Synced", Scratch.Path / "Home" / "A" / "Saves", Error);
	if (Error)
	{
		SUCCEED("Windows lets only some users make links");
		return;
	}
	const std::array<FFolderMove, 1> Moves{{{Scratch.Path / "Home" / "A", Scratch.Path / "Home" / "Shared" / "A"}}};
	REQUIRE(MoveFolders(Moves));
	CHECK(Scratch.Read("Home/A/Saves/file") == "synced");
	CHECK(Scratch.Read("Home/A/file") == "a");
	CHECK_FALSE(std::filesystem::exists(Scratch.Path / "Home" / "Shared"));
}
