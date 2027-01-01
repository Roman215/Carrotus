#include "LinesPage.h"
#include "SettingPages.h"
#include "Shell/KeyLabels.h"
#include "Shell/SettingTurns.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr auto Actions = std::to_array<EAction>({EAction::Up, EAction::Down, EAction::Left, EAction::Right, EAction::Fire, EAction::NextWeapon, EAction::Jump, EAction::Run,
			EAction::Weapon1, EAction::Weapon2, EAction::Weapon3, EAction::Weapon4, EAction::Weapon5, EAction::Weapon6, EAction::Weapon7, EAction::Weapon8, EAction::Weapon9,
			EAction::Menu, EAction::Pause});
		/** The first ones are the original's, and the only ones a second player at the keyboard has. */
		constexpr int32 OriginalCount = 8;
		constexpr int32 SeenRows = 8;

		/** Whose keys the page shows. All controllers share theirs. */
		enum class EKeySet : uint8
		{
			Keyboard,
			SecondKeyboard,
			Controller,
		};
		constexpr int32 KeySetCount = 3;

		enum class EPlace : uint8
		{
			Set,
			Keys,
			Foot,
		};
		enum EFoot : int32
		{
			Cancel,
			Defaults,
			Done,
			FootCount,
		};

		struct FKeysCursor
		{
			EKeySet Set = EKeySet::Keyboard;
			EPlace Place = EPlace::Set;
			int32 Row = 0;
			int32 FirstSeen = 0;
			int32 Foot = Done;
			/** The next key pressed is for the row. */
			bool bListens = false;

			/** After those of a controller comes whose names its buttons are called by, and whether it shakes. */
			static constexpr int32 ButtonNames = static_cast<int32>(Actions.size());
			static constexpr int32 Vibration = ButtonNames + 1;
			int32 RowCount() const { return Set == EKeySet::SecondKeyboard ? OriginalCount : Set == EKeySet::Controller ? Vibration + 1 : ButtonNames; }
			bool IsAction(int32 Which) const { return Which < ButtonNames; }
			EInputFamily Family() const { return Set == EKeySet::Controller ? EInputFamily::Gamepad : EInputFamily::KeyboardAndMouse; }
		};

		/** Of the settings as they are, or as they may be changed. */
		template <typename TSettings>
		auto& BindingsOf(TSettings& Settings, EKeySet Set)
		{
			return Set == EKeySet::SecondKeyboard ? Settings.SecondGame.SecondKeyboard : Settings.Controls;
		}

		std::string NameOf(const FMenus& Menus, int32 Row)
		{
			const EAction Action = Actions[static_cast<std::size_t>(Row)];
			if (Row < OriginalCount)
			{
				return Menus.Text(MenuText::FirstAction + Row);
			}
			if (Action == EAction::Menu)
			{
				return "#Menu";
			}
			return Action == EAction::Pause ? "#Pause" : "#Weapon " + std::to_string(static_cast<int32>(Action) - static_cast<int32>(EAction::Weapon1) + 1);
		}

		/** The language's own words for keys stand in this order. */
		constexpr auto NamedKeys = std::to_array<std::string_view>({"Zero", "One", "Two", "Three", "Four", "Five", "Six", "Seven", "Eight", "Nine", "NumPadEight", "PageUp", "Up", "NumPadTwo",
			"PageDown", "Down", "NumPadFour", "Left", "NumPadSix", "Right", "SpaceBar", "Enter", "BackSpace", "Hyphen", "Equals", "Add", "Subtract", "Home", "End", "Insert", "Delete",
			"NumPadZero", "Decimal", "NumPadSeven", "NumPadOne", "NumPadNine", "NumPadThree", "", "LeftControl", "RightControl", "LeftAlt", "RightAlt", "LeftShift", "RightShift", "F1", "F2",
			"F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12", "CapsLock", "Escape"});

		std::string KeyName(const FMenus& Menus, std::string_view Key, EControllerKind Kind)
		{
			constexpr int32 FirstLetter = MenuText::FirstKey + 1;
			constexpr int32 LetterCount = 26;
			if (Key.size() == 1 && Key[0] >= 'A' && Key[0] <= 'Z')
			{
				return Menus.Text(FirstLetter + Key[0] - 'A');
			}
			// Both shift keys have one word.
			const auto Named = std::ranges::find(NamedKeys, Key == "RightShift" ? std::string_view("LeftShift") : Key);
			return Named == NamedKeys.end() || Key.empty() ? KeyLabel(Key, Kind) : Menus.Text(FirstLetter + LetterCount + static_cast<int32>(Named - NamedKeys.begin()));
		}

		std::string KeysOf(const FMenus& Menus, const FPlayerSettings& Settings, const FControlBindings& Bindings, EAction Action, EInputFamily Family)
		{
			const EControllerKind Kind = KindShown(Settings, Menus.Host, Menus.Input.UsedController());
			std::string Keys;
			for (int32 Slot = 0; Slot < ControlSlots; ++Slot)
			{
				const std::string_view Key = Bindings.KeyAt(Action, Family, Slot);
				if (!Key.empty())
				{
					Keys += (Keys.empty() ? "" : Menus.Text(MenuText::KeyOrKey)) + KeyName(Menus, Key, Kind);
				}
			}
			return Keys.empty() ? "-" : Keys;
		}

		/** An action has two keys: a third one takes the place of the first, and one it has already becomes its only one. */
		void Assign(FControlBindings& Bindings, EAction Action, const std::string& Key)
		{
			const EInputFamily Family = FamilyOfKey(Key);
			std::vector<std::string> Own;
			std::vector<std::string> Others;
			for (const std::string& Each : Bindings.Keys(Action))
			{
				(FamilyOfKey(Each) == Family ? Own : Others).push_back(Each);
			}
			if (std::ranges::find(Own, Key) != Own.end())
			{
				Own = {Key};
			}
			else
			{
				if (Own.size() >= ControlSlots)
				{
					Own = {Own[ControlSlots - 1]};
				}
				Own.push_back(Key);
			}
			Own.insert(Own.end(), Others.begin(), Others.end());
			Bindings.SetKeys(Action, Own);
		}

		class FKeysPage
		{
		public:
			explicit FKeysPage(FMenus& InMenus) : Menus(InMenus), Stage(InMenus.Stage), Settings(InMenus.Host.Settings()) {}

			void Draw();
			/** Takes a key; false once the player has left the page. */
			bool Step();

		private:
			void DrawKeys();
			std::string NameOfRow(int32 Row) const { return Cursor.IsAction(Row) ? NameOf(Menus, Row) : Row == FKeysCursor::Vibration ? "#Vibration" : "#Buttons"; }
			std::string SettingOf(int32 Row) const;
			void Turn(int32 Row, int32 By);
			FMenuLamp Lamp() const;
			int32 RowY(int32 Row) const { return Stage.Height() / 4 + (Row - Cursor.FirstSeen) * (Stage.Height() / 14); }
			int32 FootY() const;
			int32 FootX(int32 Foot) const { return Foot == Cancel ? Stage.Width() / 8 : Foot == Defaults ? Stage.Width() * 3 / 8 : Stage.Width() * 2 / 3; }

			void Listen();
			void StepSet(EMenuKey Key);
			void StepKeys(EMenuKey Key);
			/** False for a line that leaves the page. */
			bool StepFoot(EMenuKey Key);
			void GoToRow(int32 Row);

			FMenus& Menus;
			FMenuStage& Stage;
			/** Changed on the page, and kept only when the player says so. */
			FPlayerSettings Settings;
			FKeysCursor Cursor;
		};

		int32 FKeysPage::FootY() const
		{
			constexpr int32 Above = 8;
			return Stage.Height() * 15 / 16 - Above;
		}

		void FKeysPage::Draw()
		{
			constexpr std::string_view ControllerName = "\xa7" "2#Controller";
			Stage.BeginPicture();
			Stage.BeginLetters();
			Stage.WriteHeader(Menus.Text(Cursor.bListens ? MenuText::PressNewKey : Cursor.Place == EPlace::Keys ? MenuText::EnterToChange : MenuText::SetControls));
			Stage.WriteHeadline(Menus.Text(MenuText::ControlsHeadline));
			const std::string_view Set = Cursor.Set == EKeySet::Controller ? ControllerName : std::string_view(Menus.Text(MenuText::Keyboard + static_cast<int32>(Cursor.Set)));
			Stage.WriteLine(FTextPlace::Middle(0, Stage.Height() / 8), Set, Cursor.Place == EPlace::Set, FMenuStage::Gentle);
			DrawKeys();
			for (int32 Foot = 0; Foot < FootCount; ++Foot)
			{
				const std::string_view Name = Foot == Defaults ? std::string_view("#Defaults") : std::string_view(Menus.Text(Foot == Cancel ? MenuText::Cancel : MenuText::Done));
				Stage.WriteLine(FTextPlace::Left(FootX(Foot), FootY()), Name, Cursor.Place == EPlace::Foot && Cursor.Foot == Foot, FMenuStage::Gentle);
			}
			Stage.EndLetters();
			Stage.EndPicture({LogoLamp, Lamp()});
		}

		std::string FKeysPage::SettingOf(int32 Row) const
		{
			if (Cursor.IsAction(Row))
			{
				return KeysOf(Menus, Settings, BindingsOf(Settings, Cursor.Set), Actions[static_cast<std::size_t>(Row)], Cursor.Family());
			}
			return Row == FKeysCursor::Vibration ? OnOrOff(Menus, Settings.bVibration) : std::string(NameOfButtonNames(Settings.ButtonNames));
		}

		void FKeysPage::Turn(int32 Row, int32 By)
		{
			if (Row == FKeysCursor::Vibration)
			{
				Settings.bVibration = !Settings.bVibration;
			}
			else
			{
				TurnButtonNames(Settings, By);
			}
		}

		void FKeysPage::DrawKeys()
		{
			for (int32 Row = Cursor.FirstSeen; Row < std::min(Cursor.FirstSeen + SeenRows, Cursor.RowCount()); ++Row)
			{
				const bool bIsChosen = Cursor.Place == EPlace::Keys && Row == Cursor.Row;
				const bool bListens = bIsChosen && Cursor.bListens;
				Stage.WriteLine(FTextPlace::Left(Stage.NamesX(), RowY(Row)), NameOfRow(Row), bIsChosen && !bListens, FMenuStage::Gentle);
				Stage.WriteLine(FTextPlace::Left(Stage.Width() / 2, RowY(Row)), (bListens ? "#" : "") + SettingOf(Row), bListens, FMenuStage::Gentle);
			}
		}

		FMenuLamp FKeysPage::Lamp() const
		{
			constexpr int32 BesideName = 8;
			switch (Cursor.Place)
			{
			case EPlace::Set:
				return Stage.LampAt(Stage.Width() / 2, Stage.Height() / 8);
			case EPlace::Keys:
				return Stage.LampAt(Cursor.bListens ? Stage.Width() * 2 / 3 : Stage.NamesX() + BesideName, RowY(Cursor.Row));
			default:
				return Stage.LampAt(Cursor.Foot == Cancel ? Stage.Width() / 4 : Cursor.Foot == Defaults ? Stage.Width() / 2 : Stage.Width() * 3 / 4, FootY());
			}
		}

		void FKeysPage::GoToRow(int32 Row)
		{
			Cursor.Place = EPlace::Keys;
			Cursor.Row = Row;
			Cursor.FirstSeen = std::clamp(Cursor.FirstSeen, Row - SeenRows + 1, Row);
		}

		/** Escape leaves the key as it is; so does no other key that belongs to something else than the set. */
		void FKeysPage::Listen()
		{
			constexpr std::string_view LeavesIt = "Escape";
			Menus.Keys.Forget();
			for (const std::string& Key : Menus.Input.KeysPressed())
			{
				if (Key != LeavesIt && FamilyOfKey(Key) != Cursor.Family())
				{
					continue;
				}
				Cursor.bListens = false;
				Menus.StartKeySound();
				if (Key != LeavesIt)
				{
					Assign(BindingsOf(Settings, Cursor.Set), Actions[static_cast<std::size_t>(Cursor.Row)], Key);
					if (Cursor.Row + 1 < Cursor.RowCount())
					{
						GoToRow(Cursor.Row + 1);
					}
				}
				return;
			}
		}

		void FKeysPage::StepSet(EMenuKey Key)
		{
			if (Key == EMenuKey::Down)
			{
				GoToRow(0);
			}
			else if (Key == EMenuKey::Up)
			{
				Cursor.Place = EPlace::Foot;
			}
			else
			{
				Cursor.Set = static_cast<EKeySet>(SideAfter(Key == EMenuKey::Enter ? EMenuKey::Right : Key, static_cast<int32>(Cursor.Set), KeySetCount));
				Cursor.FirstSeen = 0;
			}
		}

		void FKeysPage::StepKeys(EMenuKey Key)
		{
			const int32 Row = Cursor.Row + (Key == EMenuKey::Up ? -1 : Key == EMenuKey::Down ? 1 : 0);
			Cursor.bListens = Key == EMenuKey::Enter && Cursor.IsAction(Cursor.Row);
			if (!Cursor.IsAction(Cursor.Row) && (Key == EMenuKey::Left || Key == EMenuKey::Right || Key == EMenuKey::Enter))
			{
				Turn(Cursor.Row, Key == EMenuKey::Left ? -1 : 1);
			}
			if (Row < 0)
			{
				Cursor.Place = EPlace::Set;
			}
			else if (Row >= Cursor.RowCount())
			{
				Cursor.Place = EPlace::Foot;
			}
			else
			{
				GoToRow(Row);
			}
		}

		bool FKeysPage::StepFoot(EMenuKey Key)
		{
			if (Key == EMenuKey::Up)
			{
				GoToRow(Cursor.RowCount() - 1);
			}
			else if (Key == EMenuKey::Down)
			{
				Cursor.Place = EPlace::Set;
			}
			else if (Key != EMenuKey::Enter)
			{
				Cursor.Foot = SideAfter(Key, Cursor.Foot, FootCount);
			}
			else if (Cursor.Foot == Defaults)
			{
				if (Cursor.Set == EKeySet::SecondKeyboard)
				{
					Settings.SecondGame.SecondKeyboard = FControlBindings::SecondKeyboard();
				}
				else
				{
					Settings.Controls.ResetFamily(Cursor.Family());
				}
			}
			else
			{
				if (Cursor.Foot == Done)
				{
					Menus.Host.ChangeSettings(Settings);
				}
				return false;
			}
			return true;
		}

		bool FKeysPage::Step()
		{
			if (Cursor.bListens)
			{
				Listen();
				return true;
			}
			const EMenuKey Key = Menus.TakeKey(true);
			if (Key == EMenuKey::Escape)
			{
				return false;
			}
			switch (Cursor.Place)
			{
			case EPlace::Set:
				StepSet(Key);
				return true;
			case EPlace::Keys:
				StepKeys(Key);
				return true;
			default:
				return StepFoot(Key);
			}
		}
	}

	TScript<> RunControls(FMenus& Menus)
	{
		FKeysPage Page(Menus);
		Menus.Stage.BeginPage();
		do
		{
			Page.Draw();
			co_await FNextStep{};
		} while (Page.Step());
	}
}
