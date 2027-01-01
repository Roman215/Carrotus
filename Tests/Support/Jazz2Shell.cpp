#include "Support/Jazz2Shell.h"

#include "Support/PlayerGames.h"

#include <catch_amalgamated.hpp>

namespace Carrotus::Tests
{
	FShellRun OpenJazz2(FMadeUpHost& Host, std::optional<Jazz2::FStartAt> StartAt, FDisplaySize Size, EEdition Edition)
	{
		return OpenCopy(*PlayerGames().Find(Edition), Host, std::move(StartAt), Size);
	}

	FInstalledEdition CopyOf(const FInstalledEdition& Whole, const std::filesystem::path& Folder, std::initializer_list<std::string_view> Files)
	{
		const FGameFolder From(Whole.Folder());
		std::vector<std::string_view> All{"Anims.j2a", "Data.j2d", "English.j2s"};
		All.insert(All.end(), Files);
		for (const std::string_view Name : All)
		{
			std::filesystem::copy_file(From.Find(Name), Folder / Name);
		}
		const std::filesystem::path Program = Folder / Whole.Program.filename();
		std::filesystem::copy_file(Whole.Program, Program);
		return {Whole.Edition, Program};
	}

	FShellRun OpenCopy(const FInstalledEdition& Copy, FMadeUpHost& Host, std::optional<Jazz2::FStartAt> StartAt, FDisplaySize Size)
	{
		TResult<std::unique_ptr<IGameShell>> Game = Jazz2::FShell::Open(Copy, Host, std::move(StartAt));
		REQUIRE(Game);
		Game.Value()->SetArea(Size);
		return FShellRun(std::move(Game.Value()), Host);
	}

	bool WaitFor(FShellRun& Run, const std::function<bool()>& Condition, int32 MostSteps)
	{
		for (int32 Step = 0; Step < MostSteps && !Condition(); ++Step)
		{
			Run.Step();
		}
		return Condition();
	}

	bool ShowsLevel(const FShellRun& Run)
	{
		// Levels have sheets with odd numbers.
		return Run.Game->SheetNumber() % 2 == 1;
	}

	void EnterLevel(FShellRun& Run)
	{
		REQUIRE(WaitFor(Run, [&] { return Run.Game->IsPlaying(); }));
	}

	void GoToMainPage(FShellRun& Run)
	{
		Run.Step(40);
		Run.Tap("Enter", 100);
	}

	FColourRaster Seen(const FShellRun& Run)
	{
		const FFrame& Frame = Run.Game->Latest();
		FFrameLayout Layout;
		Layout.LayOut(Frame, nullptr, 1, Run.Game->Sheet(), {1, 1});
		FColourRaster Raster;
		DrawFrame(Layout, Frame, Run.Game->Sheet(), {1, 1}, Raster);
		return Raster;
	}

	double Brightness(const FShellRun& Run, FBox Part)
	{
		const FColourRaster Raster = Seen(Run);
		Part = Part.IsEmpty() ? FBox{0, 0, Raster.Width, Raster.Height} : Part;
		int32 Lit = 0;
		for (int32 Y = Part.Y; Y < Part.Y + Part.Height; ++Y)
		{
			for (int32 X = Part.X; X < Part.X + Part.Width; ++X)
			{
				Lit += Raster.Pixels[static_cast<std::size_t>(Y * Raster.Width + X)] != FColour{} ? 1 : 0;
			}
		}
		return static_cast<double>(Lit) / (Part.Width * Part.Height);
	}
}
