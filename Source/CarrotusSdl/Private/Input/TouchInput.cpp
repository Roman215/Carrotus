#include "Input/TouchInput.h"

#include "Kit/TouchFeedback.h"
#include "Kit/Window.h"
#include "Settings/PlayerSettings.h"
#include "Shell/GameShell.h"

#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_timer.h>
#include <SDL3/SDL_video.h>

#include <cstdlib>

namespace Carrotus::Sdl
{
	namespace
	{
		/** What a touch does, as the player's keys are named for. */
		constexpr std::array<EAction, TouchCount> Actions{EAction::Left, EAction::Right, EAction::Up, EAction::Down, EAction::Jump, EAction::Fire, EAction::NextWeapon, EAction::Run,
			EAction::Menu, EAction::Confirm, EAction::Cancel};

		bool IsOfOthers(const SDL_Event& Event)
		{
			constexpr int Pushed = SDL_JOYSTICK_AXIS_MAX / 2;
			switch (Event.type)
			{
			case SDL_EVENT_GAMEPAD_BUTTON_DOWN: return true;
			case SDL_EVENT_GAMEPAD_AXIS_MOTION: return std::abs(static_cast<int>(Event.gaxis.value)) > Pushed;
			// A phone's own way back is no keyboard's.
			case SDL_EVENT_KEY_DOWN: return Event.key.scancode != SDL_SCANCODE_AC_BACK;
			default: return false;
			}
		}
	}

	FTouchInput::FTouchInput(FHeldKeys& InKeys) : Keys(InKeys), bUsed(!SdlKit::FWindow::HasFrames()) {}

	void FTouchInput::HandleEvent(const SDL_Event& Event)
	{
		const float Across = Drawn.Layout().Across;
		switch (Event.type)
		{
		case SDL_EVENT_FINGER_DOWN:
			bUsed = true;
			if (bShown && Drawn.Press(Event.tfinger.fingerID, Event.tfinger.x * Across, Event.tfinger.y))
			{
				SdlKit::FeelTouch();
			}
			break;
		case SDL_EVENT_FINGER_MOTION: Drawn.Move(Event.tfinger.fingerID, Event.tfinger.x * Across, Event.tfinger.y); break;
		case SDL_EVENT_FINGER_UP:
		case SDL_EVENT_FINGER_CANCELED: Drawn.Release(Event.tfinger.fingerID); break;
		case SDL_EVENT_WINDOW_FOCUS_LOST: Drawn.ReleaseAll(); break;
		default:
			// The keyboard on the screen types with keys too.
			bUsed = bUsed && (bKeyboard || !IsOfOthers(Event));
			return;
		}
		TakeHeld(SDL_GetTicksNS());
	}

	void FTouchInput::TakeHeld(Uint64 Now)
	{
		for (std::size_t Touch = 0; Touch < Actions.size(); ++Touch)
		{
			const bool bHeld = (Drawn.Held() & TouchBit(static_cast<ETouch>(Touch))) != 0;
			std::string& Key = Pressed[Touch];
			if (bHeld && Key.empty() && !Meant[Touch].empty())
			{
				Key = Meant[Touch];
				Keys.Press(Key, 0, Now);
			}
			else if (!bHeld && !Key.empty())
			{
				Keys.Release(Key, 0);
				Key.clear();
			}
		}
	}

	void FTouchInput::Follow(SDL_Window* Window, const IGameShell* Playing, const FPlayerSettings& Settings, Uint64 Now)
	{
		bPoints = Playing != nullptr && Playing->Pointer() != IGameShell::EPointer::None;
		FollowKeyboard(Window, Playing != nullptr && Playing->IsWriting());
		bShown = bUsed && Playing != nullptr && !bPoints && !SDL_ScreenKeyboardShown(Window);
		for (std::size_t Touch = 0; Touch < Actions.size(); ++Touch)
		{
			const std::string_view OnPad = Settings.Controls.KeyAt(Actions[Touch], EInputFamily::Gamepad, 0);
			Meant[Touch] = OnPad.empty() ? Settings.Controls.KeyAt(Actions[Touch], EInputFamily::KeyboardAndMouse, 0) : OnPad;
		}
		int Width = 0, Height = 0;
		if (bShown && SDL_GetWindowSizeInPixels(Window, &Width, &Height) && Height > 0)
		{
			const float Density = SDL_GetWindowDisplayScale(Window);
			const float Scale = FTouchPad::ScaleFor(Density > 0.0f ? static_cast<float>(Height) / Density : 0.0f);
			Drawn.Follow({static_cast<float>(Width) / static_cast<float>(Height), Scale, Playing->IsPlaying(), Playing->HasRun(), Settings.Touch.Ways == ETouchWays::Stick});
			Drawn.LetFireStay(Settings.Touch.bFireStays && Playing->FiresWhileHeld());
		}
		else
		{
			Drawn.ReleaseAll();
		}
		TakeHeld(Now);
		Keys.KeepUp(Now);
	}

	void FTouchInput::FollowKeyboard(SDL_Window* Window, bool bWrites)
	{
		const bool bWanted = bWrites && bUsed;
		if (bWanted != bKeyboard)
		{
			bWanted ? SDL_StartTextInput(Window) : SDL_StopTextInput(Window);
			bKeyboard = bWanted;
		}
	}
}
