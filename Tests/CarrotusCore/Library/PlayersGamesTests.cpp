#include "Shell/PlayersGames.h"

#include "Support/MadeUpProgram.h"
#include "Support/PlayerGames.h"
#include "Support/ScratchFolder.h"

using namespace Carrotus;

TEST_CASE("A player without games is told which ones there are", "[Library]")
{
	const Tests::FScratchFolder Folder("MissingGames");
	Tests::FMadeUpProgram Program;
	const std::string Text = FPlayersGames(Program, Folder.Path).TextOfMissing();
	for (const FEdition& Edition : KnownEditions())
	{
		CAPTURE(Edition.Title);
		CHECK(Text.find(Edition.Title) != std::string::npos);
	}
}

TEST_CASE("A folder that brings no game that was missing is not kept", "[Library]")
{
	const Tests::FScratchFolder Folder("NoNewGames");
	Folder.Write("readme.txt", "no game");
	Tests::FMadeUpProgram Program;
	FPlayersGames Games(Program, Folder.Path);
	CHECK_FALSE(Games.AddFolder(Folder.Path));
	CHECK(Program.Chosen.GameFolders.empty());
	CHECK(Program.Changes == 0);
}

TEST_CASE("A folder with a game that was missing is kept, and found the next time", "[Library]")
{
	const FInstalledEdition* const Player = Tests::PlayerGames().Find(EEdition::Jazz1);
	if (Player == nullptr)
	{
		SKIP("the first game was not found");
	}
	const Tests::FScratchFolder Empty("AddedFolder");
	Tests::FMadeUpProgram Program;
	// It has not looked anywhere yet.
	FPlayersGames Games(Program, Empty.Path);
	REQUIRE(Games.AddFolder(Player->Folder()));
	CHECK(Program.Chosen.GameFolders.size() == 1);
	REQUIRE(Games.Library().Find(EEdition::Jazz1) != nullptr);
	CHECK(Program.WasTold(ETold::Note));
	CHECK_FALSE(Games.AddFolder(Player->Folder()));
	CHECK(Program.Chosen.GameFolders.size() == 1);
}
