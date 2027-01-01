#include "Jazz1/Menus/MenuChoice.h"
#include "Jazz1/Menus/MenuDrawing.h"
#include "OptionWindow.h"
#include "OptionsPages.h"
#include "Shell/KeyLabels.h"
#include "Shell/SettingTurns.h"

#include <algorithm>
#include <array>
#include <iterator>
#include <span>
#include <vector>

namespace Carrotus::Jazz1
{
	namespace
	{
		TScript<> RunKeysPage(FShellParts& Shell, bool bSecond);

		struct FControl
		{
			EAction Action;
			std::string_view Name;
		};

		constexpr auto AllControls = std::to_array<FControl>({
			{EAction::Left, "Left"},
			{EAction::Right, "Right"},
			{EAction::Up, "Up"},
			{EAction::Down, "Down"},
			{EAction::Jump, "Jump"},
			{EAction::Fire, "Fire"},
			{EAction::Weapon1, "Weapon 1"},
			{EAction::Weapon2, "Weapon 2"},
			{EAction::Weapon3, "Weapon 3"},
			{EAction::Weapon4, "Weapon 4"},
			{EAction::Weapon5, "Weapon 5"},
			{EAction::NextWeapon, "Cycle"},
			{EAction::Menu, "Menu"},
			{EAction::Pause, "Pause"},
			{EAction::Run, "Run"},
		});

		constexpr std::string_view ButtonNames = "Buttons";
		constexpr std::string_view Vibration = "Vibration";
		constexpr std::string_view KeyboardDefaults = "Keyboard Defaults";
		constexpr std::string_view ControllerDefaults = "Controller Defaults";
		constexpr std::string_view OtherKeyboard = "Keyboard 2";

		constexpr int32 RowHeight = 12;
		/** The page holds so many lines, and rolls on to the others. */
		constexpr int32 SeenLines = 12;

		struct FPlace
		{
			EInputFamily Family;
			int32 Slot;
			int32 X;
		};
		constexpr std::array<FPlace, 3> Columns{
			{{EInputFamily::KeyboardAndMouse, 0, 0x6a}, {EInputFamily::KeyboardAndMouse, 1, 0xa4}, {EInputFamily::Gamepad, 0, 0xde}}};

		/** What the page has in it: everything the player can change, or what a second one at the keyboard uses. */
		struct FKeySet
		{
			explicit FKeySet(bool bInSecond, bool bHasRun) : bSecond(bInSecond)
			{
				const auto IsForAll = [](EAction Action) { return Action == EAction::Menu || Action == EAction::Pause; };
				std::ranges::copy_if(AllControls, std::back_inserter(Controls),
					[&](const FControl& Control) { return !(bSecond && IsForAll(Control.Action)) && (bHasRun || Control.Action != EAction::Run); });
				LastLines = bSecond ? std::vector{KeyboardDefaults, Back} : std::vector{ButtonNames, Vibration, KeyboardDefaults, ControllerDefaults, OtherKeyboard, Back};
			}

			int32 ControlCount() const { return static_cast<int32>(Controls.size()); }
			int32 LastLine() const { return ControlCount() + static_cast<int32>(LastLines.size()) - 1; }
			std::string_view LastLineAt(int32 Line) const { return LastLines[static_cast<std::size_t>(Line - ControlCount())]; }
			/** Its setting stands beside it. */
			bool IsTurned(int32 Line) const { return Line >= ControlCount() && (LastLineAt(Line) == ButtonNames || LastLineAt(Line) == Vibration); }
			const FControl& ControlAt(int32 Line) const { return Controls[static_cast<std::size_t>(Line)]; }
			/** A controller is never shared. */
			std::span<const FPlace> Places() const { return std::span(Columns).first(bSecond ? 2 : Columns.size()); }
			FControlBindings& In(FPlayerSettings& Settings) const { return bSecond ? Settings.SecondGame.SecondKeyboard : Settings.Controls; }
			const FControlBindings& In(const FPlayerSettings& Settings) const { return bSecond ? Settings.SecondGame.SecondKeyboard : Settings.Controls; }

			static constexpr std::string_view Back = "Back";

			bool bSecond;
			std::vector<FControl> Controls;
			std::vector<std::string_view> LastLines;
		};

		/** Where the player is on the page. */
		struct FCursor
		{
			int32 Line = 0;
			int32 Column = 0;
			int32 FirstSeen = 0;
			/** The next key pressed is for the place under it. */
			bool bListens = false;

			void Follow() { FirstSeen = std::clamp(FirstSeen, Line - SeenLines + 1, Line); }
			const FPlace& Place() const { return Columns[static_cast<std::size_t>(Column)]; }
		};

		void DrawLines(FShellParts& Shell, FMenuPage& Page, const FMenuBox& Box, const FKeySet& Set, const FCursor& Cursor)
		{
			constexpr std::string_view Listening = "...";
			constexpr std::string_view Nothing = "-";

			const FPlayerSettings& Settings = Shell.Host.Settings();
			const FControlBindings& Bindings = Set.In(Settings);
			const EControllerKind Kind = KindShown(Settings, Shell.Host, Shell.Input.UsedController());
			const FFont& Font = Shell.Menus.Art.Font;
			Page.Fill({Box.Left + 5, Box.Top + 0x16, Box.Right - 5, Box.Bottom - 5}, MenuInk::Black);
			for (int32 Seen = 0; Seen < SeenLines; ++Seen)
			{
				const int32 Line = Cursor.FirstSeen + Seen;
				const int32 Y = Box.Top + OptionY + Seen * RowHeight;
				const bool bIsHere = Line == Cursor.Line;
				const uint8 Ink = bIsHere ? MenuInk::Lit : MenuInk::Plain;
				if (Line >= Set.ControlCount())
				{
					DrawText(Page, Font, Set.LastLineAt(Line), Box.Left + OptionX, Y, Ink);
					if (Set.IsTurned(Line))
					{
						const std::string_view OnOff = Settings.bVibration ? "On" : "Off";
						DrawText(Page, Font, Set.LastLineAt(Line) == Vibration ? OnOff : NameOfButtonNames(Settings.ButtonNames), Box.Left + Columns[0].X, Y, Ink);
					}
					continue;
				}
				const FControl& Control = Set.ControlAt(Line);
				DrawText(Page, Font, Control.Name, Box.Left + OptionX, Y, Ink);
				for (const FPlace& Place : Set.Places())
				{
					const bool bIsThis = bIsHere && &Place == &Cursor.Place();
					const std::string_view Key = Bindings.KeyAt(Control.Action, Place.Family, Place.Slot);
					const std::string Label = bIsThis && Cursor.bListens ? std::string(Listening) : Key.empty() ? std::string(Nothing) : KeyLabel(Key, Kind);
					DrawText(Page, Font, Label, Box.Left + Place.X, Y, bIsThis ? MenuInk::Lit : MenuInk::Plain);
				}
			}
			MarkMoreLines(Page, Box, Cursor.FirstSeen > 0, Cursor.FirstSeen + SeenLines <= Set.LastLine());
		}

		void ChangeControls(FShellParts& Shell, const FKeySet& Set, const auto& Change)
		{
			FPlayerSettings Settings = Shell.Host.Settings();
			Change(Set.In(Settings));
			Shell.Host.ChangeSettings(Settings);
		}

		/** Waits for the key the player wants in the place under the cursor; Escape leaves it as it is. */
		TScript<> Listen(FShellParts& Shell, const FKeySet& Set, FCursor Cursor)
		{
			constexpr std::string_view LeavesIt = "Escape";
			while (true)
			{
				co_await Shell.Menus.Screen.MoveBackground(Shell.Menus.Screen.Shown);
				for (const std::string& Key : Shell.Input.KeysPressed())
				{
					if (Key != LeavesIt && FamilyOfKey(Key) != Cursor.Place().Family)
					{
						continue;
					}
					if (Key != LeavesIt)
					{
						const EAction Action = Set.ControlAt(Cursor.Line).Action;
						ChangeControls(Shell, Set, [&](FControlBindings& Bindings) { Bindings.Rebind(Action, Cursor.Place().Slot, Key); });
					}
					Shell.Menus.Host.StartSound(EMenuSound::Choose);
					Shell.Menus.Keys.Forget();
					co_return;
				}
			}
		}

		void TurnLine(FShellParts& Shell, std::string_view Line, int32 By)
		{
			FPlayerSettings Settings = Shell.Host.Settings();
			if (Line == Vibration)
			{
				Settings.bVibration = !Settings.bVibration;
			}
			else
			{
				TurnButtonNames(Settings, By);
			}
			Shell.Host.ChangeSettings(Settings);
		}

		/** Sets the keys back, or opens the page of the second keyboard. */
		TScript<> DoLastLine(FShellParts& Shell, const FKeySet& Set, std::string_view Line)
		{
			if (Line == OtherKeyboard)
			{
				co_await RunKeysPage(Shell, true);
			}
			else if (Set.bSecond)
			{
				ChangeControls(Shell, Set, [](FControlBindings& Bindings) { Bindings = FControlBindings::SecondKeyboard(); });
			}
			else
			{
				const EInputFamily Family = Line == KeyboardDefaults ? EInputFamily::KeyboardAndMouse : EInputFamily::Gamepad;
				ChangeControls(Shell, Set, [&](FControlBindings& Bindings) { Bindings.ResetFamily(Family); });
			}
		}

		TScript<> RunKeysPage(FShellParts& Shell, bool bSecond)
		{
			FMenus& Menus = Shell.Menus;
			FMenuScreen& Screen = Menus.Screen;
			const FMenuPage Behind = Screen.Work;
			// Running is for the second game's heroes alone.
			const FKeySet Set(bSecond, Shell.SecondGame().has_value());
			const auto DrawWindow = [&] { return DrawOptionWindow(Menus, bSecond ? "second keyboard" : "controls", SeenLines, RowHeight); };
			const FMenuBox Box = DrawWindow();
			FCursor Cursor;
			const int32 Back = Set.LastLine();
			int32 Drawn = 0;
			const auto Draw = [&](FMenuPage& Page) { DrawLines(Shell, Page, Box, Set, Cursor); };
			const auto Highlight = [&](FMenus& M) -> TScript<>
			{
				if (Cursor.Line != Drawn)
				{
					Cursor.Follow();
					Draw(M.Screen.Shown);
					Drawn = Cursor.Line;
				}
				co_return;
			};
			for (bool bGoesOn = true; bGoesOn;)
			{
				Draw(Screen.Work);
				co_await Screen.ShowWork();
				const EMenuAnswer Answer = co_await RunChoice(Menus, Cursor.Line, Back, 0, Highlight);
				const bool bIsControl = Cursor.Line < Set.ControlCount();
				if (Answer == EMenuAnswer::Cancelled || (Answer == EMenuAnswer::Chosen && Cursor.Line == Back))
				{
					bGoesOn = false;
				}
				else if (Set.IsTurned(Cursor.Line))
				{
					TurnLine(Shell, Set.LastLineAt(Cursor.Line), Answer == EMenuAnswer::Left ? -1 : 1);
				}
				else if (Answer != EMenuAnswer::Chosen)
				{
					const int32 Count = static_cast<int32>(Set.Places().size());
					Cursor.Column = (Cursor.Column + (Answer == EMenuAnswer::Left ? Count - 1 : 1)) % Count;
				}
				else if (bIsControl)
				{
					Cursor.bListens = true;
					Draw(Screen.Work);
					co_await Screen.ShowWork();
					co_await Listen(Shell, Set, Cursor);
					Cursor.bListens = false;
				}
				else
				{
					Screen.Work = Behind;
					co_await DoLastLine(Shell, Set, Set.LastLineAt(Cursor.Line));
					DrawWindow();
				}
			}
			Screen.Work = Behind;
			co_await Screen.ShowWork();
		}
	}

	TScript<> RunControlsPage(FShellParts& Shell)
	{
		return RunKeysPage(Shell, false);
	}
}
