#include "SettingTurns.h"

#include "Shell/UpdateCheck.h"

#include <algorithm>
#include <array>

namespace Carrotus
{
	void KeepFinished(IShellHost& Host, bool FFinishedGames::* Game)
	{
		if (!(Host.Settings().Finished.*Game))
		{
			FPlayerSettings Settings = Host.Settings();
			Settings.Finished.*Game = true;
			Host.ChangeSettings(Settings);
		}
	}

	std::string_view NameOfStyle(const FPlayerSettings& Settings, EPlayStyle FPlayStyles::* Game)
	{
		if (!Settings.Finished.AreAll())
		{
			return "Beat Both Games";
		}
		return Settings.Styles.*Game == EPlayStyle::FirstGame ? "Jazz 1" : "Jazz 2";
	}

	ELike HudIn(EGame Game, const IShellHost& Host)
	{
		const FDisplayOptions& Display = Host.Settings().Display;
		const EGame Home = Host.ComesFrom().value_or(Game);
		for (const EGame Each : {Game, Home})
		{
			if (const EHud Chosen = Each == EGame::Jazz1 ? Display.FirstHud : Display.SecondHud; Chosen != EHud::Automatic)
			{
				return Chosen == EHud::FirstGame ? ELike::FirstGame : ELike::SecondGame;
			}
		}
		return Home == EGame::Jazz1 ? ELike::FirstGame : ELike::SecondGame;
	}

	std::string_view NameOfHud(EHud Hud)
	{
		return std::array<std::string_view, 3>{"Automatic", "Jazz 1", "Jazz 2"}[static_cast<std::size_t>(Hud)];
	}

	void TurnHud(EHud& Hud, int32 By)
	{
		TakeNext(Hud, By, 3);
	}

	void TurnStyle(FPlayerSettings& Settings, EPlayStyle FPlayStyles::* Game)
	{
		if (Settings.Finished.AreAll())
		{
			TakeNext(Settings.Styles.*Game, 1, 2);
		}
	}

	std::vector<FNamedArm> ArmsIn(EGame Game, EPlayStyle Whose)
	{
		const std::string_view Bounces = Whose == EPlayStyle::FirstGame ? "Launcher" : "Bouncer";
		if (Game == EGame::Jazz1)
		{
			std::vector<FNamedArm> Arms{{EArm::Toaster, "Toaster"}, {EArm::Missile, "RF-Missile"}, {EArm::Bouncer, Bounces}, {EArm::Tnt, "TNT"}};
			if (Whose == EPlayStyle::SecondGame)
			{
				Arms.insert(Arms.end(), {{EArm::Ice, "Ice"}, {EArm::Seeker, "Seeker"}, {EArm::Pepper, "Pepper"}, {EArm::Electro, "Electro"}});
			}
			return Arms;
		}
		// What the first game has nothing like stays the second one's.
		return {{EArm::Bouncer, Bounces}, {EArm::Ice, "Ice"}, {EArm::Seeker, "Seeker"}, {EArm::Missile, "RF-Missile"}, {EArm::Toaster, "Toaster"}, {EArm::Tnt, "TNT"},
			{EArm::Pepper, "Pepper"}, {EArm::Electro, "Electro"}};
	}

	namespace
	{
		constexpr std::array<std::string_view, 4> Rates{"Off", "Jazz 2", "Fast", "Rapid"};
		constexpr std::array<std::string_view, 5> ButtonNames{"Automatic", "Xbox", "PlayStation", "Nintendo", "Steam Deck"};
	}

	std::string_view NameOfRate(EAutoFire Rate)
	{
		return Rates[static_cast<std::size_t>(Rate)];
	}

	void TurnRate(FPlayerSettings& Settings, int32 By)
	{
		TakeNext(Settings.Rules.AutoFire, By, static_cast<int32>(Rates.size()));
	}

	std::string_view NameOfButtonNames(EButtonNames Names)
	{
		return ButtonNames[static_cast<std::size_t>(Names)];
	}

	void TurnButtonNames(FPlayerSettings& Settings, int32 By)
	{
		TakeNext(Settings.ButtonNames, By, static_cast<int32>(ButtonNames.size()));
	}

	EControllerKind KindShown(const FPlayerSettings& Settings, const IShellHost& Host, int32 UsedController)
	{
		int32 Number = Host.HasController(UsedController) ? UsedController : 0;
		while (Number < ControllerCount && !Host.HasController(Number))
		{
			++Number;
		}
		return KindNamed(Settings.ButtonNames, Number < ControllerCount ? Host.KindOfController(Number) : EControllerKind::Xbox);
	}

	std::string_view NameOfTouchWays(ETouchWays Ways) { return Ways == ETouchWays::Stick ? "Stick" : "D-Pad"; }

	void TurnTouchStrength(FTouchOptions& Touch, int32 By)
	{
		Touch.Strength = std::clamp(Touch.Strength + By * FTouchOptions::StrengthStep, FTouchOptions::LeastStrength, FTouchOptions::MostStrength);
	}

	namespace
	{
		bool FireStays(const FPlayerSettings& Settings, EPlayStyle Arms)
		{
			return Settings.Touch.bFireStays && (Arms == EPlayStyle::SecondGame || Settings.Rules.AutoFire != EAutoFire::Off);
		}
	}

	std::string_view NameOfTouchFire(const FPlayerSettings& Settings, EPlayStyle Arms) { return FireStays(Settings, Arms) ? "Toggle" : "Hold"; }

	void TurnTouchFire(FPlayerSettings& Settings, EPlayStyle Arms)
	{
		Settings.Touch.bFireStays = !FireStays(Settings, Arms);
		if (Settings.Touch.bFireStays && Arms == EPlayStyle::FirstGame && Settings.Rules.AutoFire == EAutoFire::Off)
		{
			Settings.Rules.AutoFire = EAutoFire::SecondGame;
		}
	}

	std::string NewsOf(FUpdateCheck& Updates)
	{
		switch (Updates.State())
		{
		case EUpdateState::Asking: return "Checking";
		case EUpdateState::Newest: return "This One";
		case EUpdateState::Older: return Updates.Newer() + " - Get It";
		case EUpdateState::Failed: return "No Answer";
		default: return "Check Now";
		}
	}

	void FollowNews(FUpdateCheck& Updates)
	{
		Updates.State() == EUpdateState::Older ? Updates.OpenPage() : Updates.Ask();
	}

	std::string_view NameOfSupply(const FArmSet& Endless, EArm Arm)
	{
		return Endless.Has(Arm) ? "Infinite" : "As Found";
	}

	FDisplaySize WindowSizeOf(const IShellHost& Host)
	{
		const FDisplaySize Chosen = Host.Settings().Display.WindowSize;
		return Chosen.IsSet() ? Chosen : Host.WindowSize();
	}

	FDisplaySize NextWindowSize(const IShellHost& Host, int32 By)
	{
		const FDisplaySize Now = WindowSizeOf(Host);
		const std::vector<FDisplaySize> Sizes = Host.WindowSizes();
		const auto Next = By > 0 ? std::ranges::upper_bound(Sizes, Now) : std::ranges::lower_bound(Sizes, Now);
		if (By > 0)
		{
			return Next != Sizes.end() ? *Next : Now;
		}
		return Next != Sizes.begin() ? *(Next - 1) : Now;
	}
}
