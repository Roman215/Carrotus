#include "App/SdlProgram.h"

#include "App/ProgramFiles.h"
#include "Support/ScratchFolder.h"

#include <catch_amalgamated.hpp>

using namespace Carrotus;
using namespace Carrotus::Sdl;

TEST_CASE("The settings are kept in the file, which the first start writes", "[Sdl]")
{
	const Tests::FScratchFolder Folder("SdlProgram");
	const std::filesystem::path File = Folder.Path / "Settings" / "Settings.txt";
	{
		FSdlProgram Program(File);
		CHECK(Program.Settings() == FPlayerSettings{});
		CHECK(std::filesystem::is_regular_file(File));
		FPlayerSettings Changed = Program.Settings();
		Changed.Display.bGlow = true;
		Changed.LastEdition = "jazz2";
		Program.ChangeSettings(Changed);
	}
	const FSdlProgram Again(File);
	CHECK(Again.Settings().Display.bGlow);
	CHECK(Again.Settings().LastEdition == "jazz2");
	// Nothing is asked of a window or controllers that are not there.
	CHECK(Again.WindowSizes().empty());
	CHECK_FALSE(Again.HasController(0));
	CHECK(Again.Today().Month >= 1);
}

TEST_CASE("The program's files are where it is told, or in the player's own profile", "[Sdl]")
{
	const char* const Arguments[] = {"Carrotus", "-Profile=C:/Somewhere/Trial", "-Games=C:/My Games", "-Silent"};
	const FProgramFiles Files = FProgramFiles::Of(4, Arguments);
	CHECK(Files.Games == "C:/My Games");
	CHECK(Files.Profile.SettingsFile() == std::filesystem::path("C:/Somewhere/Trial") / "Settings.txt");
	CHECK(Files.Profile.Saves == std::filesystem::path("C:/Somewhere/Trial") / "Saves");
	CHECK(Files.Mods() == "C:/Somewhere/Trial");
	CHECK(Files.Log().parent_path() == std::filesystem::path("C:/Somewhere/Trial") / "Logs");
}
