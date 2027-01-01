#include "ShellInput.h"

#include "Jazz1/Play/PlayInput.h"

#include <algorithm>
#include <array>
#include <utility>

namespace Carrotus::Jazz1
{
	namespace
	{
		struct FNamedKey
		{
			std::string_view Name;
			uint32 InMenus;
			uint16 InScenes = 0;
		};

		constexpr std::array<FNamedKey, 29> Keyboard{{
			{"Up", MenuKey::Up, SceneKey::Up},
			{"Down", MenuKey::Down, SceneKey::Down},
			{"Left", MenuKey::Left, SceneKey::Left},
			{"Right", MenuKey::Right, SceneKey::Right},
			{"PageUp", MenuKey::Other, SceneKey::PageUp},
			{"PageDown", MenuKey::Other, SceneKey::PageDown},
			{"Enter", MenuKey::Enter, SceneKey::Enter},
			{"SpaceBar", MenuKey::Space, SceneKey::Space},
			{"Escape", MenuKey::Escape, SceneKey::Escape},
			{"Home", MenuKey::Home},
			{"End", MenuKey::End},
			{"Y", MenuKey::Y, SceneKey::Y},
			{"N", MenuKey::N, SceneKey::N},
			{"Z", MenuKey::Z, SceneKey::Z},
			{"One", MenuKey::One},
			{"Two", MenuKey::Two},
			{"Three", MenuKey::Three},
			{"Four", MenuKey::Four},
			{"Five", MenuKey::Five},
			{"Six", MenuKey::Six},
			{"A", MenuKey::A},
			{"B", MenuKey::B},
			{"C", MenuKey::C},
			{"X", MenuKey::X},
			{"O", MenuKey::O},
			{"T", MenuKey::T},
			{"M", MenuKey::M},
			{"NumPadZero", MenuKey::Other},
			{"BackSpace", MenuKey::Other},
		}};

		struct FAction
		{
			EAction Action;
			uint32 InMenus;
			uint16 InScenes;
		};

		constexpr std::array<FAction, 8> Actions{{
			{EAction::Left, MenuKey::Left, SceneKey::Left},
			{EAction::Right, MenuKey::Right, SceneKey::Right},
			{EAction::Up, MenuKey::Up, SceneKey::Up},
			{EAction::Down, MenuKey::Down, SceneKey::Down},
			{EAction::Jump, MenuKey::Enter, SceneKey::Enter | SceneKey::Y},
			{EAction::Fire, MenuKey::Enter, SceneKey::Enter | SceneKey::Y},
			{EAction::Confirm, MenuKey::Enter, SceneKey::Enter | SceneKey::Y},
			{EAction::Cancel, MenuKey::Escape, SceneKey::Escape | SceneKey::N},
		}};

		bool IsLetter(std::string_view Key)
		{
			return Key.size() == 1 && Key[0] >= 'A' && Key[0] <= 'Z';
		}

		/** What a key does in the menus and in the scenes. */
		std::pair<uint32, uint16> KeysOf(std::string_view Key, const FControlBindings& Controls, ELetterUse Letters)
		{
			const auto Named = std::ranges::find(Keyboard, Key, &FNamedKey::Name);
			const bool bIsNamed = Named != Keyboard.end();
			std::pair<uint32, uint16> Keys = bIsNamed ? std::pair{Named->InMenus, Named->InScenes} : std::pair{MenuKey::Other, uint16{0}};
			const bool bOnController = FamilyOfKey(Key) == EInputFamily::Gamepad;
			const std::optional<EAction> Does = Controls.ActionOf(Key);
			const auto Action = Does ? std::ranges::find(Actions, *Does, &FAction::Action) : Actions.end();
			const bool bIsLetterThatMoves = IsLetter(Key) && (Letters == ELetterUse::Moves || (Letters == ELetterUse::Episodes && !bIsNamed));
			if (Action != Actions.end() && (bOnController || bIsLetterThatMoves))
			{
				Keys.first = Action->InMenus | (bIsNamed ? Named->InMenus : 0);
				Keys.second = static_cast<uint16>(Action->InScenes | Keys.second);
			}
			else if (bOnController && Controls.ActionOf(Key, true) == EAction::Menu)
			{
				Keys = {MenuKey::Escape, SceneKey::Escape};
			}
			return Keys;
		}
	}

	FMenuInput FShellInput::ForMenus(ELetterUse Letters) const
	{
		FMenuInput Input;
		Input.Typed = Step.Typed;
		for (const std::string& Key : Step.KeysPressed)
		{
			Input.Pressed |= KeysOf(Key, *Controls, Letters).first;
		}
		constexpr std::array<std::string_view, 3> EndingKeys{"F10", "F11", "F12"};
		std::size_t EndingKeysHeld = 0;
		for (const std::string& Key : Step.KeysHeld)
		{
			Input.Held |= KeysOf(Key, *Controls, Letters).first;
			EndingKeysHeld += std::ranges::count(EndingKeys, Key) != 0 ? 1 : 0;
		}
		if (EndingKeysHeld == EndingKeys.size())
		{
			Input.Pressed |= MenuKey::Ending;
			Input.Held |= MenuKey::Ending;
		}
		return Input;
	}

	FSceneInput FShellInput::ForScenes() const
	{
		FSceneInput Input;
		for (const std::string& Key : Step.KeysPressed)
		{
			Input.Pressed |= KeysOf(Key, *Controls, ELetterUse::Moves).second;
		}
		for (const std::string& Key : Step.KeysHeld)
		{
			Input.Held |= KeysOf(Key, *Controls, ELetterUse::Moves).second;
		}
		return Input;
	}

	uint32 KeysOfPlay(uint32 HeldActions)
	{
		constexpr std::array<std::pair<EAction, uint32>, 17> Keys{{{EAction::Run, PlayKey::Run}, {EAction::Left, PlayKey::Left}, {EAction::Right, PlayKey::Right},
			{EAction::Up, PlayKey::Up}, {EAction::Down, PlayKey::Down}, {EAction::Jump, PlayKey::Jump}, {EAction::Fire, PlayKey::Fire},
			{EAction::NextWeapon, PlayKey::NextWeapon}, {EAction::Weapon1, PlayKey::FirstWeapon},
			{EAction::Weapon2, PlayKey::FirstWeapon << 1}, {EAction::Weapon3, PlayKey::FirstWeapon << 2},
			{EAction::Weapon4, PlayKey::FirstWeapon << 3}, {EAction::Weapon5, PlayKey::FirstWeapon << 4},
			{EAction::Weapon6, PlayKey::FirstLentWeapon}, {EAction::Weapon7, PlayKey::FirstLentWeapon << 1},
			{EAction::Weapon8, PlayKey::FirstLentWeapon << 2}, {EAction::Weapon9, PlayKey::FirstLentWeapon << 3}}};
		uint32 Held = 0;
		for (const auto& [Action, Key] : Keys)
		{
			Held |= (HeldActions & FStepInput::Bit(Action)) != 0 ? Key : 0;
		}
		return Held;
	}
}
