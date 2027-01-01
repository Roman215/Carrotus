#pragma once

#include "Foundation/Types.h"

#include <string>
#include <string_view>

namespace Carrotus::Jazz1
{
	/** The keys the menus look at. */
	namespace MenuKey
	{
		inline constexpr uint32 Up = 0x000001;
		inline constexpr uint32 Down = 0x000002;
		inline constexpr uint32 Left = 0x000004;
		inline constexpr uint32 Right = 0x000008;
		inline constexpr uint32 Enter = 0x000010;
		inline constexpr uint32 Space = 0x000020;
		inline constexpr uint32 Escape = 0x000040;
		inline constexpr uint32 Home = 0x000080;
		inline constexpr uint32 End = 0x000100;
		inline constexpr uint32 Y = 0x000200;
		inline constexpr uint32 N = 0x000400;
		/** Go straight to an episode. A Z says yes as well: it lies where other keyboards have the Y. */
		inline constexpr uint32 One = 0x000800;
		inline constexpr uint32 Two = 0x001000;
		inline constexpr uint32 Three = 0x002000;
		inline constexpr uint32 Four = 0x004000;
		inline constexpr uint32 Five = 0x008000;
		inline constexpr uint32 Six = 0x010000;
		inline constexpr uint32 A = 0x020000;
		inline constexpr uint32 B = 0x040000;
		inline constexpr uint32 C = 0x080000;
		inline constexpr uint32 X = 0x100000;
		inline constexpr uint32 Z = 0x200000;
		/** F10, F11 and F12, all three down together: shows an episode's ending. */
		inline constexpr uint32 Ending = 0x400000;
		/** Any key the menus have no use for, where one is as good as another. */
		inline constexpr uint32 Other = 0x800000;
		/** To the episodes of other games, to the stages one has seen, and to what players have made. */
		inline constexpr uint32 O = 0x1000000;
		inline constexpr uint32 T = 0x2000000;
		inline constexpr uint32 M = 0x4000000;
	}

	struct FMenuInput
	{
		static constexpr char Backspace = '\b';

		/** Went down since the step before. A keyboard that repeats a held key presses it again. */
		uint32 Pressed = 0;
		/** Down in this step. A key let go before a menu came to look at it is forgotten. */
		uint32 Held = 0;
		/** The letters typed since the step before, for names; Backspace among them, Enter and Escape not. */
		std::string_view Typed;
	};

	/** What the letter keys are on the screen that is shown. */
	enum class ELetterUse : uint8
	{
		/** Those that move the player do so here too. */
		Moves,
		/** Some are the names of episodes. */
		Episodes,
		/** A name is being written. */
		Text,
	};

	/** What has been pressed and no menu has looked at yet. */
	class FMenuKeys
	{
	public:
		CARROTUSCORE_API void Step(const FMenuInput& Input);

		/** Whether one of Keys waits; it does so no longer. */
		CARROTUSCORE_API bool Take(uint32 Keys);
		/** The same, but it goes on waiting. */
		bool IsWaiting(uint32 Keys) const { return (Waiting & Keys) != 0; }
		bool IsAnyWaiting() const { return Waiting != 0; }
		/** Whether any key has gone down since ForgetTouch. */
		bool HasBeenTouched() const { return bTouched; }
		void ForgetTouch() { bTouched = false; }
		/** The oldest letter, or 0. */
		CARROTUSCORE_API char TakeLetter();
		CARROTUSCORE_API void Forget();

		ELetterUse LetterUse = ELetterUse::Moves;

	private:
		static constexpr std::size_t MostLetters = 15;

		uint32 Waiting = 0;
		bool bTouched = false;
		std::string Letters;
	};
}
