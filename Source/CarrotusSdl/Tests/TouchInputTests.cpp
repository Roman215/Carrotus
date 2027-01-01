#include "Input/TouchInput.h"

#include "Input/HeldKeys.h"
#include "Presentation/Frame.h"
#include "Settings/PlayerSettings.h"
#include "Shell/GameShell.h"

#include <SDL3/SDL_hints.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_video.h>
#include <catch_amalgamated.hpp>

#include <algorithm>
#include <memory>

using namespace Carrotus;
using namespace Carrotus::Sdl;

namespace
{
	/** A window on no display. */
	class FNowhere
	{
	public:
		FNowhere()
		{
			SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
			REQUIRE(SDL_InitSubSystem(SDL_INIT_VIDEO));
			Window = SDL_CreateWindow("Carrotus", 1920, 1080, SDL_WINDOW_HIDDEN);
			REQUIRE(Window != nullptr);
		}
		~FNowhere()
		{
			SDL_DestroyWindow(Window);
			SDL_QuitSubSystem(SDL_INIT_VIDEO);
			SDL_ResetHint(SDL_HINT_VIDEO_DRIVER);
		}

		SDL_Window* Window = nullptr;
	};

	/** A game that is nothing but what its input depends on. */
	class FMadeUpGame final : public IGameShell
	{
	public:
		FStepRate Rate() const override { return {}; }
		void SetArea(FDisplaySize) override {}
		FPixelScale Scale() const override { return {}; }
		void Step(const FStepInput&) override {}
		bool IsPlaying() const override { return bPlays; }
		bool HasRun() const override { return bPlays; }
		bool FiresWhileHeld() const override { return bFiresWhileHeld; }
		EPointer Pointer() const override { return Pointing; }
		bool IsOver() const override { return false; }
		void Prepare(double) override {}
		const FFrame& Latest() const override { return Frame; }
		const FFrame* Previous() const override { return nullptr; }
		const FImageSheet& Sheet() const override { return Images; }
		uint32 SheetNumber() const override { return 1; }
		void RenderSound(std::span<int16>) override {}
		const std::optional<FError>& Failure() const override { return None; }

		bool bPlays = true;
		bool bFiresWhileHeld = true;
		EPointer Pointing = EPointer::None;

	private:
		FFrame Frame;
		FImageSheet Images;
		std::optional<FError> None;
	};

	/** A player with fingers, at a game. */
	struct FTouched
	{
		FTouched() : Input(Keys) {}

		void Follow() { Input.Follow(Nowhere.Window, &Game, Settings, 0); }
		void Finger(SDL_EventType Type, std::optional<ETouch> On = {})
		{
			SDL_Event Event{};
			Event.type = Type;
			Event.tfinger.fingerID = 1;
			if (On)
			{
				const auto Controls = Input.Pad().Controls();
				const auto Found = std::ranges::find(Controls, On, &FTouchControl::Does);
				REQUIRE(Found != Controls.end());
				Event.tfinger.x = Found->X / Input.Pad().Layout().Across;
				Event.tfinger.y = Found->Y;
			}
			Input.HandleEvent(Event);
		}
		std::vector<std::string> Held()
		{
			const FStepInput Taken = Keys.Take(Settings.Controls, Game.bPlays);
			return {Taken.KeysHeld.begin(), Taken.KeysHeld.end()};
		}
		std::vector<std::string> KeyOf(EAction Action, EInputFamily Family = EInputFamily::Gamepad) const
		{
			return {std::string(Settings.Controls.KeyAt(Action, Family, 0))};
		}

		FNowhere Nowhere;
		FMadeUpGame Game;
		FPlayerSettings Settings;
		FHeldKeys Keys;
		FTouchInput Input;
	};
}

TEST_CASE("The touch pad comes with a finger and goes with a controller or a keyboard", "[Sdl]")
{
	FTouched Player;
	Player.Follow();
	CHECK_FALSE(Player.Input.IsShown());
	Player.Finger(SDL_EVENT_FINGER_DOWN);
	Player.Finger(SDL_EVENT_FINGER_UP);
	Player.Follow();
	CHECK(Player.Input.IsShown());

	SDL_Event Event{};
	Event.type = SDL_EVENT_GAMEPAD_AXIS_MOTION;
	// A stick that does not come quite back to its middle.
	Event.gaxis.value = 3000;
	Player.Input.HandleEvent(Event);
	Player.Follow();
	CHECK(Player.Input.IsShown());
	for (const SDL_EventType Type : {SDL_EVENT_GAMEPAD_BUTTON_DOWN, SDL_EVENT_KEY_DOWN})
	{
		Player.Finger(SDL_EVENT_FINGER_DOWN, ETouch::Jump);
		Player.Follow();
		REQUIRE(Player.Input.IsShown());
		REQUIRE(Player.Held() == Player.KeyOf(EAction::Jump));
		Event = {};
		Event.type = Type;
		Player.Input.HandleEvent(Event);
		Player.Follow();
		CHECK_FALSE(Player.Input.IsShown());
		CHECK(Player.Held().empty());
		Player.Finger(SDL_EVENT_FINGER_UP);
		// The first touch brings it back.
		Player.Finger(SDL_EVENT_FINGER_DOWN);
		Player.Finger(SDL_EVENT_FINGER_UP);
		Player.Follow();
	}
}

TEST_CASE("The touch pad presses what the player has on the controller, and lets go of the same", "[Sdl]")
{
	FTouched Player;
	Player.Finger(SDL_EVENT_FINGER_DOWN);
	Player.Finger(SDL_EVENT_FINGER_UP);
	Player.Follow();
	Player.Finger(SDL_EVENT_FINGER_DOWN, ETouch::Fire);
	const std::vector<std::string> Before = Player.KeyOf(EAction::Fire);
	CHECK(Player.Held() == Before);
	// Another key for it while it is held is the next touch's.
	Player.Settings.Controls.SetKeys(EAction::Fire, {"Gamepad_LeftShoulder"});
	Player.Follow();
	CHECK(Player.Held() == Before);
	Player.Finger(SDL_EVENT_FINGER_UP);
	CHECK(Player.Held().empty());
	Player.Finger(SDL_EVENT_FINGER_DOWN, ETouch::Fire);
	CHECK(Player.Held() == std::vector<std::string>{"Gamepad_LeftShoulder"});
	Player.Finger(SDL_EVENT_FINGER_UP);
	// What no button of a controller does is done by its key.
	Player.Settings.Controls.SetKeys(EAction::Fire, {"F"});
	Player.Follow();
	Player.Finger(SDL_EVENT_FINGER_DOWN, ETouch::Fire);
	CHECK(Player.Held() == std::vector<std::string>{"F"});
}

TEST_CASE("The button to fire stays on where the player has it so and the weapon goes on firing", "[Sdl]")
{
	FTouched Player;
	const auto Tap = [&Player]
	{
		Player.Follow();
		Player.Finger(SDL_EVENT_FINGER_DOWN, ETouch::Fire);
		Player.Finger(SDL_EVENT_FINGER_UP);
		// A tap between two steps is one step long.
		CHECK_FALSE(Player.Held().empty());
		return !Player.Held().empty();
	};
	Player.Finger(SDL_EVENT_FINGER_DOWN);
	Player.Finger(SDL_EVENT_FINGER_UP);
	Player.Held();
	CHECK_FALSE(Tap());
	Player.Settings.Touch.bFireStays = true;
	CHECK(Tap());
	Player.Game.bFiresWhileHeld = false;
	Player.Follow();
	CHECK(Player.Held().empty());
	CHECK_FALSE(Tap());
}

TEST_CASE("As a menu comes up under a finger, and behind another window, nothing is held", "[Sdl]")
{
	FTouched Player;
	Player.Finger(SDL_EVENT_FINGER_DOWN);
	Player.Finger(SDL_EVENT_FINGER_UP);
	Player.Follow();
	Player.Finger(SDL_EVENT_FINGER_DOWN, ETouch::Fire);
	REQUIRE_FALSE(Player.Held().empty());
	Player.Game.bPlays = false;
	Player.Follow();
	CHECK(Player.Held().empty());
	Player.Finger(SDL_EVENT_FINGER_UP);
	Player.Finger(SDL_EVENT_FINGER_DOWN, ETouch::Confirm);
	// No button of a controller is for that alone.
	CHECK(Player.Held() == Player.KeyOf(EAction::Confirm, EInputFamily::KeyboardAndMouse));
	SDL_Event Lost{};
	Lost.type = SDL_EVENT_WINDOW_FOCUS_LOST;
	Player.Input.HandleEvent(Lost);
	CHECK(Player.Held().empty());
}

TEST_CASE("What has a pointer is touched itself", "[Sdl]")
{
	FTouched Player;
	Player.Game.Pointing = IGameShell::EPointer::Own;
	Player.Finger(SDL_EVENT_FINGER_DOWN);
	Player.Finger(SDL_EVENT_FINGER_UP);
	Player.Follow();
	CHECK(Player.Input.IsPointer());
	CHECK_FALSE(Player.Input.IsShown());
}
