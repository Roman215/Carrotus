#include "Settings/PlayerProfile.h"
#include "Support/PlayerProfiles.h"
#include "Support/ScratchFolder.h"

#include <catch_amalgamated.hpp>

#include <string>
#include <vector>

using namespace Carrotus;

namespace
{
	struct FReports
	{
		std::vector<std::string> Faults;
		std::vector<std::string> Lines;

		FProfileReport Taker()
		{
			return [this](bool bIsFault, const std::string& Line) { (bIsFault ? Faults : Lines).push_back(Line); };
		}
	};

	std::ptrdiff_t EntriesIn(const std::filesystem::path& Folder)
	{
		return std::distance(std::filesystem::directory_iterator(Folder), std::filesystem::directory_iterator());
	}
}

TEST_CASE("A Portable folder beside the program takes a copy of the player's files at its first start", "[Settings]")
{
	const Tests::FScratchFolder Scratch("PortableFirst");
	const Tests::FUserBase User(Scratch);
	const FPlayerProfile Shared = UserProfile(User.Path);
	const std::filesystem::path Program = Scratch.Path / "Program";
	Scratch.Write(Shared.SettingsFile(), "settings");
	Scratch.Write(Shared.Saves / "jazz1" / "SAVE.0", "first");
	Scratch.Write(Shared.Saves / "jazz1" / "SAVE.1", "second");
	Scratch.Write(Shared.Saves / "jazz2" / "SAVEGAME.1", "third");
	Scratch.Write(Shared.Saves / "jazz2" / "SAVEGAME.2.new", "cut short");
	Scratch.Write("Program/Portable/Saves/jazz1/SAVE.0", "the folder's own");
	FReports Reports;

	const FPlayerProfile Used = ProfileOfProgram(Program, User.Path, Reports.Taker());
	CHECK(Used.bIsPortable);
	CHECK(Used.Settings == Program / "Portable");
	CHECK(Used.Saves == Program / "Portable" / "Saves");
	CHECK(Scratch.Read(Used.SettingsFile()) == "settings");
	CHECK(Scratch.Read(Used.Saves / "jazz1" / "SAVE.0") == "the folder's own");
	CHECK(Scratch.Read(Used.Saves / "jazz1" / "SAVE.1") == "second");
	CHECK(Scratch.Read(Used.Saves / "jazz2" / "SAVEGAME.1") == "third");
	CHECK_FALSE(Scratch.Read(Used.Saves / "jazz2" / "SAVEGAME.2.new"));
	// Besides these two only the mark that it is done.
	CHECK(EntriesIn(Used.Settings) == 3);
	CHECK(Reports.Lines.size() == 1);
	CHECK(Reports.Faults.empty());

	// The originals are left as they are.
	CHECK(Scratch.Read(Shared.SettingsFile()) == "settings");
	CHECK(Scratch.Read(Shared.Saves / "jazz1" / "SAVE.0") == "first");
	CHECK(Scratch.Read(Shared.Saves / "jazz1" / "SAVE.1") == "second");
	CHECK(Scratch.Read(Shared.Saves / "jazz2" / "SAVEGAME.1") == "third");
}

TEST_CASE("Later starts with a Portable folder take nothing more from the user's", "[Settings]")
{
	const Tests::FScratchFolder Scratch("PortableLater");
	const Tests::FUserBase User(Scratch);
	const FPlayerProfile Shared = UserProfile(User.Path);
	const std::filesystem::path Program = Scratch.Path / "Program";
	Scratch.Write(Shared.SettingsFile(), "settings");
	Scratch.Write(Shared.Saves / "jazz1" / "SAVE.0", "first");
	std::filesystem::create_directories(Program / "Portable");
	FReports Reports;
	const FPlayerProfile First = ProfileOfProgram(Program, User.Path, Reports.Taker());
	REQUIRE(First.bIsPortable);

	// Played on in both places, and a save thrown away in this one.
	Scratch.Write(First.SettingsFile(), "changed here");
	std::filesystem::remove(First.Saves / "jazz1" / "SAVE.0");
	Scratch.Write(Shared.SettingsFile(), "changed there");
	Scratch.Write(Shared.Saves / "jazz1" / "SAVE.1", "second");
	const FPlayerProfile Later = ProfileOfProgram(Program, User.Path, Reports.Taker());
	CHECK(Later.bIsPortable);
	CHECK(Later.Settings == First.Settings);
	CHECK(Scratch.Read(Later.SettingsFile()) == "changed here");
	CHECK_FALSE(Scratch.Read(Later.Saves / "jazz1" / "SAVE.0"));
	CHECK_FALSE(Scratch.Read(Later.Saves / "jazz1" / "SAVE.1"));
	CHECK(Reports.Lines.size() == 1);
	CHECK(Reports.Faults.empty());
}

TEST_CASE("A Portable folder the copy fails in is left as it was, and tried again at the next start", "[Settings]")
{
	const Tests::FScratchFolder Scratch("PortableFailed");
	const Tests::FUserBase User(Scratch);
	const FPlayerProfile Shared = UserProfile(User.Path);
	const std::filesystem::path Program = Scratch.Path / "Program";
	Scratch.Write(Shared.SettingsFile(), "settings");
	Scratch.Write(Shared.Saves / "jazz1" / "SAVE.0", "first");
	Scratch.Write("Program/Portable/Saves", "a file in the saves' place");
	FReports Reports;

	const FPlayerProfile Used = ProfileOfProgram(Program, User.Path, Reports.Taker());
	CHECK_FALSE(Used.bIsPortable);
	CHECK(Used.Settings == Shared.Settings);
	CHECK(Used.Saves == Shared.Saves);
	CHECK(Reports.Lines.empty());
	REQUIRE(Reports.Faults.size() == 1);
	CHECK(Reports.Faults.front().find("is not used for this run") != std::string::npos);
	CHECK(Scratch.Read("Program/Portable/Saves") == "a file in the saves' place");
	// Not even the settings, which could be copied: they would be older than the user's by the next start.
	CHECK(EntriesIn(Program / "Portable") == 1);

	Scratch.Write(Shared.SettingsFile(), "newer settings");
	Scratch.Write(Shared.Saves / "jazz1" / "SAVE.0", "played on");
	std::filesystem::remove(Program / "Portable" / "Saves");
	const FPlayerProfile Again = ProfileOfProgram(Program, User.Path, Reports.Taker());
	CHECK(Again.bIsPortable);
	CHECK(Scratch.Read(Again.SettingsFile()) == "newer settings");
	CHECK(Scratch.Read(Again.Saves / "jazz1" / "SAVE.0") == "played on");
	CHECK(Reports.Lines.size() == 1);
	CHECK(Reports.Faults.size() == 1);
}

TEST_CASE("A copy into a Portable folder that was cut short begins again with the player's files of that day", "[Settings]")
{
	const Tests::FScratchFolder Scratch("PortableCutShort");
	const Tests::FUserBase User(Scratch);
	const FPlayerProfile Shared = UserProfile(User.Path);
	const std::filesystem::path Program = Scratch.Path / "Program";
	Scratch.Write(Shared.SettingsFile(), "settings");
	Scratch.Write(Shared.Saves / "jazz1" / "SAVE.0", "played on");
	// What a start that ended in the middle of its copy leaves.
	Scratch.Write("Program/Portable/.profile-import/0", "older settings");
	Scratch.Write("Program/Portable/.profile-import/1", "older sa");

	const FPlayerProfile Used = ProfileOfProgram(Program, User.Path, nullptr);
	CHECK(Used.bIsPortable);
	CHECK(Scratch.Read(Used.SettingsFile()) == "settings");
	CHECK(Scratch.Read(Used.Saves / "jazz1" / "SAVE.0") == "played on");
	CHECK(EntriesIn(Used.Settings) == 3);
}

TEST_CASE("A Portable folder copies an earlier version's files from where they lie, and only without it do they move", "[Settings]")
{
	const Tests::FScratchFolder Scratch("PortableBefore");
	const Tests::FUserBase User(Scratch);
	const FPlayerProfile Before = Tests::PutBefore(Scratch, User.Path);
	std::filesystem::create_directories(Scratch.Path / "Program" / "Portable");
	std::filesystem::create_directories(Scratch.Path / "Plain");

	const FPlayerProfile Portable = ProfileOfProgram(Scratch.Path / "Program", User.Path, nullptr);
	CHECK(Portable.bIsPortable);
	CHECK(Scratch.Read(Portable.SettingsFile()) == "settings");
	CHECK(Scratch.Read(Portable.Saves / "jazz1" / "SAVE.0") == "first");
	CHECK(Scratch.Read(Before.SettingsFile()) == "settings");
	CHECK(Scratch.Read(Before.Saves / "jazz1" / "SAVE.0") == "first");

	const FPlayerProfile Plain = ProfileOfProgram(Scratch.Path / "Plain", User.Path, nullptr);
	CHECK_FALSE(Plain.bIsPortable);
	CHECK(Plain.Settings == UserProfile(User.Path).Settings);
	CHECK(Plain.Settings != Before.Settings);
	CHECK(Scratch.Read(Plain.SettingsFile()) == "settings");
	CHECK_FALSE(std::filesystem::exists(Before.Settings));
}

TEST_CASE("A new player's Portable folder begins empty", "[Settings]")
{
	const Tests::FScratchFolder Scratch("PortableNew");
	const Tests::FUserBase User(Scratch);
	std::filesystem::create_directories(Scratch.Path / "Program" / "Portable");
	const FPlayerProfile Portable = ProfileOfProgram(Scratch.Path / "Program", User.Path, nullptr);
	CHECK(Portable.bIsPortable);
	CHECK_FALSE(Scratch.Read(Portable.SettingsFile()));
	CHECK_FALSE(std::filesystem::exists(UserProfile(User.Path).Settings));
}
