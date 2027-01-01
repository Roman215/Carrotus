#include "Settings/PlayerProfile.h"
#include "Support/PlayerProfiles.h"
#include "Support/ScratchFolder.h"

#include <catch_amalgamated.hpp>

#include <string>
#include <vector>

using namespace Carrotus;

TEST_CASE("The player's folders lie where the system keeps programs' data", "[Settings]")
{
	const Tests::FScratchFolder Scratch("PlayerFolders");
	const Tests::FUserBase User(Scratch);
	const FPlayerProfile Profile = UserProfile(User.Path);
	CHECK(Profile.SettingsFile() == Profile.Settings / "Settings.txt");
#if defined(_WIN32)
	CHECK(Profile.Settings == User.Path / "Romasters" / "Carrotus");
	CHECK(Profile.Saves == User.Path / "Romasters" / "Carrotus" / "Saves");
#elif defined(__APPLE__)
	CHECK(Profile.Settings == User.Path / "Library" / "Application Support" / "Romasters" / "Carrotus");
	CHECK(Profile.Saves == Profile.Settings / "Saves");
#else
	CHECK(Profile.Settings == User.Path / ".config" / "Romasters" / "Carrotus");
	CHECK(Profile.Saves == User.Path / ".local" / "share" / "Romasters" / "Carrotus" / "Saves");
#endif
}

TEST_CASE("An earlier profile moves whole into the folder the ports share, once", "[Settings]")
{
	const Tests::FScratchFolder Scratch("MovedProfile");
	const Tests::FUserBase User(Scratch);
	const FPlayerProfile Before = Tests::PutBefore(Scratch, User.Path);
	std::vector<std::string> Reported;
	const FProfileReport Report = [&Reported](bool bIsFault, const std::string& Line)
	{
		CHECK_FALSE(bIsFault);
		Reported.push_back(Line);
	};

	// Looking does not move it.
	CHECK(UserProfile(User.Path).Settings == Before.Settings);
	CHECK(UserProfile(User.Path).Saves == Before.Saves);
	const FPlayerProfile Moved = MovedUserProfile(User.Path, Report);
	CHECK(Moved.Settings.parent_path().filename() == "Romasters");
	CHECK(Scratch.Read(Moved.SettingsFile()) == "settings");
	CHECK(Scratch.Read(Moved.Settings / "Saved" / "Logs" / "Carrotus.log") == "old log");
	CHECK(Scratch.Read(Moved.Saves / "jazz1" / "SAVE.0") == "first");
	CHECK_FALSE(std::filesystem::exists(Before.Settings));
	CHECK_FALSE(std::filesystem::exists(Before.Saves.parent_path()));
	CHECK(Reported.size() == 1);

	// An earlier version started again makes a folder of its own: the one in use stays as it is.
	Scratch.Write(Before.SettingsFile(), "defaults");
	Scratch.Write(Before.Saves / "jazz1" / "SAVE.0", "another");
	CHECK(MovedUserProfile(User.Path, Report).Settings == Moved.Settings);
	CHECK(Scratch.Read(Moved.SettingsFile()) == "settings");
	CHECK(Scratch.Read(Moved.Saves / "jazz1" / "SAVE.0") == "first");
	CHECK(Scratch.Read(Before.Saves / "jazz1" / "SAVE.0") == "another");
	CHECK(Reported.size() == 1);
}

TEST_CASE("A moved profile joins the files the engine has put in the shared folder, and replaces none", "[Settings]")
{
	const Tests::FScratchFolder Scratch("JoinedProfile");
	const Tests::FUserBase User(Scratch);
	const std::filesystem::path Shared = UserProfile(User.Path).Settings;
	const FPlayerProfile Before = Tests::PutBefore(Scratch, User.Path);
	Scratch.Write(Shared / "Saved" / "Logs" / "Carrotus.log", "new log");

	const FPlayerProfile Moved = MovedUserProfile(User.Path, nullptr);
	CHECK(Moved.Settings == Shared);
	CHECK(Scratch.Read(Moved.SettingsFile()) == "settings");
	CHECK(Scratch.Read(Moved.Saves / "jazz1" / "SAVE.0") == "first");
	CHECK(Scratch.Read(Shared / "Saved" / "Logs" / "Carrotus.log") == "new log");
	CHECK(Scratch.Read(Shared / "Saved" / "Logs" / "Older.log") == "older log");
	CHECK(Scratch.Read(Before.Settings / "Saved" / "Logs" / "Carrotus.log") == "old log");
	CHECK_FALSE(std::filesystem::exists(Before.SettingsFile()));
	CHECK(UserProfile(User.Path).Settings == Shared);
}

TEST_CASE("A profile that cannot move stays whole and in use where it is", "[Settings]")
{
	const Tests::FScratchFolder Scratch("UnmovedProfile");
	const Tests::FUserBase User(Scratch);
	const std::filesystem::path Shared = UserProfile(User.Path).Settings.parent_path();
	const FPlayerProfile Before = Tests::PutBefore(Scratch, User.Path);
	Scratch.Write(Shared, "a file in the shared folder's place");
	std::vector<std::string> Reported;

	const FPlayerProfile Used = MovedUserProfile(User.Path, [&Reported](bool bIsFault, const std::string& Line)
	{
		CHECK(bIsFault);
		Reported.push_back(Line);
	});
	CHECK(Used.Settings == Before.Settings);
	CHECK(Used.Saves == Before.Saves);
	CHECK(Scratch.Read(Before.SettingsFile()) == "settings");
	CHECK(Scratch.Read(Before.Saves / "jazz1" / "SAVE.0") == "first");
	CHECK(Scratch.Read(Shared) == "a file in the shared folder's place");
	REQUIRE(Reported.size() == 1);
	CHECK(Reported.front().find("stay where they are") != std::string::npos);
}
