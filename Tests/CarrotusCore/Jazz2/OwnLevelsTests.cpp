#include "Support/Jazz2Shell.h"
#include "Support/PlayerGames.h"
#include "Support/ScratchFolder.h"

#include <catch_amalgamated.hpp>

using namespace Carrotus;

TEST_CASE("The race level that asks for a tileset by an older name can be chosen and played", "[Jazz2][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	if (!Folder.Has("Arace2.j2l") || Folder.Has("HauntedH.j2t"))
	{
		SKIP("the player's copy is not the one whose tileset has another name");
	}
	const Tests::FScratchFolder Scratch("OwnLevels");
	const FInstalledEdition Copy = Tests::CopyOf(*Tests::PlayerGames().Find(EEdition::Jazz2), Scratch.Path, {"Arace2.j2l", "HauntedH1.j2t", "Castle1.j2t"});
	Tests::FMadeUpHost Host;
	Host.Chosen.SecondGame.PlayerCount = 2;
	Host.Chosen.SecondGame.Players[0].Name = "One";
	Host.Chosen.SecondGame.Players[1].Name = "Two";

	SECTION("as the only one on the page of own levels")
	{
		Tests::FShellRun Run = Tests::OpenCopy(Copy, Host, Jazz2::FStartAt{});
		Tests::GoToMainPage(Run);
		Run.Tap("Enter", 60);
		Run.Tap("Down");
		Run.Tap("Enter", 60);
		// Down to the race; so many; as they were the last time; an own level; the first one.
		Run.Tap("Down");
		Run.Tap("Down");
		Run.Tap("Enter", 60);
		Run.Tap("Enter", 60);
		Run.Tap("Enter", 60);
		Run.Tap("Down");
		Run.Tap("Enter", 60);
		REQUIRE_FALSE(Tests::ShowsLevel(Run));
		Run.Tap("Enter", 60);
		Tests::EnterLevel(Run);
		Run.Step(100);
		CHECK_FALSE(Run.Game->Failure());
		CHECK(Run.Game->Latest().Views.size() == 2);
	}
	SECTION("with the tileset it asks for where there is one")
	{
		const auto SeenIn = [&]
		{
			Tests::FShellRun Run = Tests::OpenCopy(Copy, Host, Jazz2::FStartAt{.Level = "arace2.j2l"});
			Tests::EnterLevel(Run);
			Run.Step(100);
			return Tests::Seen(Run).Pixels;
		};
		const std::vector<FColour> Renamed = SeenIn();
		std::filesystem::copy_file(Scratch.Path / "HauntedH1.j2t", Scratch.Path / "HauntedH.j2t");
		CHECK((SeenIn() == Renamed));
		std::filesystem::copy_file(Scratch.Path / "Castle1.j2t", Scratch.Path / "HauntedH.j2t", std::filesystem::copy_options::overwrite_existing);
		CHECK((SeenIn() != Renamed));
	}
}
