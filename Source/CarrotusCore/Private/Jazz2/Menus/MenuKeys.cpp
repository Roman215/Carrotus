#include "MenuKeys.h"

#include <algorithm>
#include <array>
#include <optional>

namespace Carrotus::Jazz2
{
	namespace
	{
		struct FNamedKey
		{
			std::string_view Name;
			EMenuKey Key;
		};

		constexpr auto Keyboard = std::to_array<FNamedKey>({
			{"Up", EMenuKey::Up},
			{"Down", EMenuKey::Down},
			{"Left", EMenuKey::Left},
			{"Right", EMenuKey::Right},
			{"Enter", EMenuKey::Enter},
			{"Escape", EMenuKey::Escape},
			{"PageUp", EMenuKey::PageUp},
			{"PageDown", EMenuKey::PageDown},
			{"Home", EMenuKey::Home},
			{"End", EMenuKey::End},
			{"Y", EMenuKey::Yes},
			{"N", EMenuKey::No},
		});

		/** What an action does here; none for those of play alone. */
		std::optional<EMenuKey> KeyOf(EAction Action)
		{
			switch (Action)
			{
			case EAction::Up:
				return EMenuKey::Up;
			case EAction::Down:
				return EMenuKey::Down;
			case EAction::Left:
				return EMenuKey::Left;
			case EAction::Right:
				return EMenuKey::Right;
			case EAction::Jump:
			case EAction::Fire:
			case EAction::Confirm:
				return EMenuKey::Enter;
			case EAction::Cancel:
				return EMenuKey::Escape;
			default:
				return std::nullopt;
			}
		}

		bool IsLetter(std::string_view Name)
		{
			return Name.size() == 1 && Name[0] >= 'A' && Name[0] <= 'Z';
		}

		bool Moves(EMenuKey Key)
		{
			return Key >= EMenuKey::Up && Key <= EMenuKey::Right;
		}

		EMenuKey KeyNamed(std::string_view Name, const FControlInput& Input, ELetterUse Letters)
		{
			const auto Named = std::ranges::find(Keyboard, Name, &FNamedKey::Name);
			if (Named != Keyboard.end())
			{
				return Named->Key;
			}
			if (Name == "SpaceBar")
			{
				return Letters == ELetterUse::Write ? EMenuKey::Other : EMenuKey::Enter;
			}
			const std::optional<EAction> Action = Input.ActionOf(Name, false);
			const std::optional<EMenuKey> Does = Action ? KeyOf(*Action) : std::nullopt;
			if (FamilyOfKey(Name) == EInputFamily::Gamepad)
			{
				return Input.ActionOf(Name, true) == EAction::Menu ? EMenuKey::Escape : Does.value_or(EMenuKey::Other);
			}
			const bool bIsKey = Letters == ELetterUse::Act || (Letters == ELetterUse::Move && Does && Moves(*Does));
			return Does && IsLetter(Name) && bIsKey ? *Does : EMenuKey::Other;
		}
	}

	void FMenuKeys::Step(const FControlInput& Input)
	{
		for (const std::string& Name : Input.KeysPressed())
		{
			Press(KeyNamed(Name, Input, LetterUse));
		}
		Letters.append(Input.Typed());
	}

	EMenuKey FMenuKeys::Take()
	{
		if (Waiting.empty())
		{
			return EMenuKey::None;
		}
		const EMenuKey Key = Waiting.front();
		Waiting.pop_front();
		return Key;
	}

	char FMenuKeys::TakeLetter()
	{
		if (Letters.empty())
		{
			return 0;
		}
		const char Letter = Letters.front();
		Letters.erase(Letters.begin());
		return Letter;
	}

	void FMenuKeys::Forget()
	{
		Waiting.clear();
		Letters.clear();
	}

	int32 LineAfter(EMenuKey Key, int32 Line, int32 Lines)
	{
		return Key == EMenuKey::Up ? (Line + Lines - 1) % Lines : Key == EMenuKey::Down ? (Line + 1) % Lines : Line;
	}

	int32 SideAfter(EMenuKey Key, int32 Place, int32 Places)
	{
		return Key == EMenuKey::Left ? (Place + Places - 1) % Places : Key == EMenuKey::Right ? (Place + 1) % Places : Place;
	}
}
