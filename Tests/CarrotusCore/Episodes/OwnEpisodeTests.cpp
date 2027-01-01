#include "Episodes/EpisodeWays.h"
#include "Episodes/OwnEpisode.h"
#include "Mods/Characters.h"
#include "Mods/ModFiles.h"
#include "Mods/PlayersMods.h"
#include "Mods/Sharing.h"
#include "Support/OwnEpisodes.h"

#include <catch_amalgamated.hpp>

#include <thread>

using namespace Carrotus;
using namespace Carrotus::Episodes;

namespace
{
	/** The first game's sign that leads to a secret level. */
	constexpr uint8 ExitKind = 0x29;

	constexpr std::string_view Garden = "name = \"The Garden\"\nauthor = \"Somebody\"\ngame = \"jazz 2\"\n"
										"world 1 = \"Lawn\"\nworld 1 levels = \"gate, Pond, cellar\"\n"
										"world 2 = \"Shed\"\nworld 2 planet = \"jazz1/level0.012\"\nworld 2 levels = \"door, attic\"\n";

	/** A garden with a cellar that only the pond leads to, and an end behind the door. */
	FOwnEpisode ReadGarden(const Tests::FScratchFolder& Files)
	{
		Tests::WriteEpisode(Files, "Garden", Garden);
		Tests::WriteLevel(Files, "Garden", "gate", "from = \"jazz1/level0.000\"\nname = \"At the gate\"\n");
		Tests::WriteLevel(Files, "Garden", "pond", "from = \"jazz1/level1.000\"\nsecret = \"cellar\"\n");
		Tests::WriteLevel(Files, "Garden", "cellar", "from = \"jazz1/level0.016\"\nis secret = \"yes\"\nnext = \"door\"\n");
		Tests::WriteLevel(Files, "Garden", "door", "from = \"jazz1/level0.012\"\nnext = \"end\"\n");
		Tests::WriteLevel(Files, "Garden", "attic", "from = \"jazz1/level1.012\"\nnext = \"nowhere\"\n");
		const std::optional<FOwnEpisode> Episode = FOwnEpisode::Read(Files.Path / "Episodes" / "Garden");
		REQUIRE(Episode);
		return *Episode;
	}

	std::string After(const FOwnEpisode& Episode, std::string_view Level) { return Episode.LevelAfter(Level, *Episode.HeadOf(Level)); }
	std::string SecretAfter(const FOwnEpisode& Episode, std::string_view Level) { return Episode.SecretAfter(Level, *Episode.HeadOf(Level)); }
}

TEST_CASE("An episode is what its file says, and is written as it was", "[Episodes]")
{
	const Tests::FScratchFolder Files("Garden");
	const FOwnEpisode Episode = ReadGarden(Files);
	CHECK(Episode.Key == "Garden");
	CHECK(Episode.Name == "The Garden");
	CHECK(Episode.Author == "Somebody");
	CHECK(Episode.Game == EGame::Jazz2);
	REQUIRE(Episode.Worlds.size() == 2);
	CHECK(Episode.Worlds[0].Name == "Lawn");
	CHECK(Episode.Worlds[0].Levels == std::vector<std::string>{"gate", "Pond", "cellar"});
	CHECK(Episode.BuiltFrom() == EEdition::Jazz1);

	CHECK(Episode.PlaceOf("DOOR") == FOwnEpisode::FPlace{1, 0});
	CHECK_FALSE(Episode.PlaceOf("roof"));
	CHECK(*Episode.LevelAt({0, 1}) == "Pond");
	CHECK(Episode.LevelAt({0, 3}) == nullptr);
	CHECK(Episode.LevelAt({2, 0}) == nullptr);
	CHECK(Episode.LevelAt({0, -1}) == nullptr);

	const std::vector<uint8> Written = Episode.Write();
	Tests::WriteEpisode(Files, "Copy", {reinterpret_cast<const char*>(Written.data()), Written.size()});
	const std::optional<FOwnEpisode> Copy = FOwnEpisode::Read(Files.Path / "Episodes" / "Copy");
	REQUIRE(Copy);
	CHECK(Copy->Name == Episode.Name);
	CHECK(Copy->Game == Episode.Game);
	REQUIRE(Copy->Worlds.size() == 2);
	CHECK(Copy->Worlds[1].Levels == Episode.Worlds[1].Levels);
	REQUIRE(Copy->Worlds[1].Planet);
	CHECK(*Copy->Worlds[1].Planet == *Episode.Worlds[1].Planet);

	CHECK_FALSE(FOwnEpisode::Read(Files.Path / "Episodes" / "Garden" / "levels"));
}

TEST_CASE("What somebody shares is found whatever the capitals of its files", "[Episodes][Mods]")
{
	const Tests::FScratchFolder Files("GardenCapitals");
	Files.Write("Mods/Greens/EPISODES/Garden/Episode.TXT", Garden);
	Files.Write("Mods/Greens/EPISODES/Garden/Levels/Gate.txt", "from = \"jazz1/level0.000\"\nname = \"At the gate\"\n");
	Files.Write("Mods/Greens/Characters/Gardener/Character.txt", "name = \"The Gardener\"\n");
	Files.Write("Mods/Greens/Jazz1/Words/Menus.txt", "x = \"y\"\n");
	const std::vector<FOwnEpisode> Episodes = FindEpisodes(Files.Path, {});
	REQUIRE(Episodes.size() == 1);
	CHECK(Episodes.front().Name == "The Garden");
	REQUIRE(Episodes.front().HeadOf("gate"));
	CHECK(Episodes.front().HeadOf("gate")->Name == "At the gate");
	const Mods::FCast Cast = Mods::FCast::Find(Files.Path, {});
	REQUIRE(Cast.Count() == 1);
	CHECK(Cast.Get(1)->Name == "The Gardener");
	CHECK(Mods::FModFiles::Gather(Mods::FoldersFor(EEdition::Jazz1, Files.Path, {})) != nullptr);
}

TEST_CASE("Levels lead to each other as their files say", "[Episodes]")
{
	const Tests::FScratchFolder Files("GardenWays");
	const FOwnEpisode Episode = ReadGarden(Files);
	CHECK(Episode.FirstLevel() == "gate");
	CHECK(After(Episode, "gate") == "Pond");
	// The cellar is a secret, and the next world begins with the door.
	CHECK(After(Episode, "pond") == "door");
	CHECK(SecretAfter(Episode, "pond") == "cellar");
	CHECK(SecretAfter(Episode, "gate") == "Pond");
	CHECK(After(Episode, "cellar") == "door");
	CHECK(After(Episode, "door").empty());
	CHECK(After(Episode, "attic").empty());

	// A world lies where its first level is from, unless its episode says where.
	REQUIRE(Episode.PlanetOf(0));
	CHECK(Episode.PlanetOf(0)->File == "level0.000");
	CHECK(Episode.PlanetOf(1)->File == "level0.012");
	CHECK_FALSE(Episode.PlanetOf(2));

	SECTION("in the first game by numbers")
	{
		Jazz1::FLevel Level;
		Level.SceneBefore = "a";
		Level.Events[3].Kind = ExitKind;
		LeadOn(Level, Episode, "pond", *Episode.HeadOf("pond"));
		CHECK(Level.NextWorld == FirstOwnWorld + 1);
		CHECK(Level.NextLevel == 0);
		CHECK(Level.Events[3].B == FirstOwnWorld);
		CHECK(Level.Events[3].A == 2);
		CHECK(Level.SceneBefore.empty());
		LeadOn(Level, Episode, "door", *Episode.HeadOf("door"));
		CHECK(Level.NextWorld == 99);
		CHECK(Level.NextLevel == 99);
	}

	SECTION("in the second by names")
	{
		Jazz2::FLevelFile Level;
		LeadOn(Level, Episode, "gate", *Episode.HeadOf("gate"));
		CHECK(Level.Name == "At the gate");
		CHECK(Level.NextLevel == "*Garden/Pond");
		CHECK(Level.SecretLevel == "*Garden/Pond");
		LeadOn(Level, Episode, "pond", *Episode.HeadOf("pond"));
		CHECK(Level.Name == "pond");
		CHECK(Level.SecretLevel == "*Garden/cellar");
		LeadOn(Level, Episode, "door", *Episode.HeadOf("door"));
		CHECK(Level.NextLevel == "end");
	}
}

TEST_CASE("An own episode and its levels have names that no file has", "[Episodes]")
{
	const Tests::FScratchFolder Files("GardenNames");
	const std::vector<FOwnEpisode> All{ReadGarden(Files)};
	CHECK(NameOf(All[0]) == "*Garden");
	CHECK(NameOf(All[0], "gate") == "*Garden/gate");
	CHECK(IsOwn("*Garden"));
	CHECK_FALSE(IsOwn("castle1.j2l"));
	CHECK_FALSE(IsOwn(""));
	CHECK(EpisodeIn("*Garden/gate") == "Garden");
	CHECK(EpisodeIn("Garden") == "Garden");
	CHECK(LevelIn("*Garden/gate") == "gate");
	CHECK(LevelIn("*Garden").empty());
	CHECK(FindIn(All, "*garden/gate") == &All[0]);
	CHECK(FindIn(All, "garden") == &All[0]);
	CHECK(FindIn(All, "*Wood") == nullptr);
}

TEST_CASE("No episode reaches beyond its own folder", "[Episodes]")
{
	const Tests::FScratchFolder Files("GardenWalls");
	Tests::WriteEpisode(Files, "Bad", "world 1 levels = \"../../secret, a/b, c\\\\d, .., , C:x, *, good one\"\n");
	const std::optional<FOwnEpisode> Episode = FOwnEpisode::Read(Files.Path / "Episodes" / "Bad");
	REQUIRE(Episode);
	REQUIRE(Episode->Worlds.size() == 1);
	CHECK(Episode->Worlds[0].Levels == std::vector<std::string>{"good one"});
	// Without a level that can be read there is nothing to play.
	CHECK(Episode->FirstLevel().empty());
	CHECK_FALSE(Episode->BuiltFrom());
}

TEST_CASE("An episode goes into a mod with all of its levels, and nothing else", "[Episodes][Mods]")
{
	const Tests::FScratchFolder Files("GardenShared");
	const FOwnEpisode Episode = ReadGarden(Files);
	Files.Write("Episodes/Garden/notes.txt", "Mine alone");
	{
		Mods::FSharing Work({ToShare(Episode, Files.Path, "Gift")});
		while (!Work.Work().IsOver())
		{
			std::this_thread::yield();
		}
		CHECK_FALSE(Work.Failure());
		CHECK(Work.Written() == 6);
		CHECK(Work.LeftOut().empty());
	}
	CHECK(Files.Read("Mods/Gift/episodes/Garden/episode.txt") == std::string(Garden));
	CHECK_FALSE(Files.Read("Mods/Gift/episodes/Garden/notes.txt"));
	std::filesystem::rename(Files.Path / "Episodes", Files.Path / "Elsewhere");
	const std::vector<FOwnEpisode> Found = FindEpisodes(Files.Path, {});
	REQUIRE(Found.size() == 1);
	CHECK(After(Found[0], "pond") == "door");
}

TEST_CASE("Mods bring episodes along, before which the player's own count", "[Episodes][Mods]")
{
	const Tests::FScratchFolder Files("GardenMods");
	Tests::WriteEpisode(Files, "Both", "name = \"Mine\"\n");
	Files.Write("Mods/More/episodes/Both/episode.txt", "name = \"Theirs\"\n");
	Files.Write("Mods/More/episodes/Another/episode.txt", "name = \"Another\"\n");
	Files.Write("Mods/More/episodes/Empty/readme.txt", "nothing");
	Mods::FModOptions Options;
	std::vector<FOwnEpisode> Episodes = FindEpisodes(Files.Path, Options);
	REQUIRE(Episodes.size() == 2);
	CHECK(Episodes[0].Name == "Another");
	CHECK(Episodes[1].Name == "Mine");
	CHECK(FindEpisodes({}, Options).empty());
}
