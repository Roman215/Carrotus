#pragma once

#include "Shell/ControlInput.h"

#include <deque>
#include <string>

namespace Carrotus::Jazz2
{
	enum class EMenuKey : uint8
	{
		None,
		Up,
		Down,
		Left,
		Right,
		Enter,
		Escape,
		PageUp,
		PageDown,
		Home,
		End,
		Yes,
		No,
		/** Any the menus have no use for, where one is as good as another. */
		Other,
	};

	/** What letter keys are on the page that is shown. */
	enum class ELetterUse : uint8
	{
		/** They do what they do in play. */
		Act,
		/** Those that move the player do so here too, the others are letters. */
		Move,
		/** A name is being written, and the space bar is a letter too. */
		Write,
	};

	/** What has been pressed and no page has looked at yet. A page takes one key a picture. */
	class FMenuKeys
	{
	public:
		void Step(const FControlInput& Input);
		void Press(EMenuKey Key) { Waiting.push_back(Key); }
		void Type(char Letter) { Letters.push_back(Letter); }

		/** The oldest key, or none. */
		EMenuKey Take();
		/** The oldest letter, or 0; Backspace is one. */
		char TakeLetter();
		/** What is pressed on a page that reads letters is one of two things, and it has looked at the other. */
		void ForgetLetters() { Letters.clear(); }
		void Forget();

		ELetterUse LetterUse = ELetterUse::Act;

	private:
		std::deque<EMenuKey> Waiting;
		std::string Letters;
	};

	/** The line a key leads to, from the last one on to the first and back. */
	int32 LineAfter(EMenuKey Key, int32 Line, int32 Lines);
	/** The same for a key that goes sideways. */
	int32 SideAfter(EMenuKey Key, int32 Place, int32 Places);
}
