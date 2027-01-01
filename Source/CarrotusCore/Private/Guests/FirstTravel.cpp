#include "FirstTravel.h"

#include "Jazz1/Menus/MenuDrawing.h"
#include "Jazz1/Menus/PlanetScreen.h"
#include "Jazz1/Shell/ShellInput.h"
#include "Jazz2/Sound/SoundStage.h"

namespace Carrotus
{
	TResult<std::unique_ptr<Jazz2::ILevelWay>> OpenFirstTravel(
		const FInstalledEdition& FirstGame, const std::optional<FInstalledEdition>& HolidayHare, const Jazz2::FFirstJazz& Jazz, uint32 Seed)
	{
		FGameFolder Folder = FirstGame.Files();
		const TResult<std::vector<uint8>> Program = Folder.Read(FirstGame.Program.filename().string());
		if (!Program)
		{
			return Program.Error();
		}
		TResult<Jazz1::FMenuArt> Art = Jazz1::LoadMenuArt(Folder, Program.Value());
		if (!Art)
		{
			return Art.Error();
		}
		FPlanets Planets(std::move(Folder), HolidayHare ? std::optional(HolidayHare->Files()) : std::nullopt);
		return std::unique_ptr<Jazz2::ILevelWay>(std::make_unique<Guests::FFirstTravel>(std::move(Art.Value()), std::move(Planets), Jazz.PlanetSound, Jazz.LandingSound, Seed));
	}
}

namespace Carrotus::Guests
{
	FFirstTravel::FFirstTravel(Jazz1::FMenuArt InArt, FPlanets InPlanets, int32 InPlanetSound, int32 InLandingSound, uint32 Seed)
		: Art(std::move(InArt)), Planets(std::move(InPlanets)), PlanetSound(InPlanetSound), LandingSound(InLandingSound), Menus(Art, *this, Seed, 0, false)
	{
	}

	TScript<> FFirstTravel::ShowLoading(std::string LevelName)
	{
		return Jazz1::ShowLoadingOf(Menus, LevelName);
	}

	TScript<bool> FFirstTravel::Travel(FWorldToReach To, std::string LevelName)
	{
		FWorldAfar World = Planets.Find(To.Tileset, LevelName);
		if (!To.Name.empty())
		{
			World.Key += '/' + To.Name;
			World.Planet.Name = Jazz1::InCapitals(std::move(To.Name));
		}
		if (std::exchange(Here, World.Key) == World.Key)
		{
			co_return false;
		}
		World.Planet.Name = Jazz1::Shortened(Art.TravelFont, std::move(World.Planet.Name));
		co_await Jazz1::ApproachPlanet(Menus, World.Planet);
		co_return true;
	}

	void FFirstTravel::BeginStep(const FStepInput& Input, const FControlBindings& Controls, int32 Width)
	{
		ScreenWidth = Width;
		Menus.Screen.SetMargin(Jazz1::FMenuScreen::MarginFor(Width));
		Menus.Keys.Step(Jazz1::FShellInput(Input, Controls).ForMenus(Menus.Keys.LetterUse));
	}

	void FFirstTravel::EndStep()
	{
		const Jazz1::FMenuScreen& Screen = Menus.Screen;
		Canvas.Show(Screen.Pixels(), Screen.Width(), Screen.Height(), ScreenWidth);
		Canvas.SetColours(Screen.Colours());
	}

	void FFirstTravel::StartLevelSound(uint8 Sound)
	{
		using EKind = Jazz2::FSoundOrder::EKind;
		// One sound at a time: that is how the landing's comes to be heard whole only after the last start.
		Sounds.push_back({.Kind = EKind::Stops, .Voice = Voice});
		++Voice;
		Sounds.push_back({.Kind = EKind::Starts,
			.Voice = Voice,
			.Sample = Sound == Jazz1::TravelSound::Planet ? PlanetSound : LandingSound,
			.Volume = Jazz2::FSoundStage::SoundFullVolume,
			.Pan = Jazz2::FSoundStage::SoundMiddle});
	}
}
