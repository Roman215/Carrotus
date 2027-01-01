#pragma once

#include "Jazz2/Play/Game.h"

#include <span>
#include <string>

namespace Carrotus::Jazz2
{
	/** What somebody types while they play. Nothing is noted until it begins with the letter all cheats begin with, twice. */
	class FCheatTyping
	{
	public:
		static constexpr char Backspace = '\b';

		/** The cheat that is whole with this letter, of the words of FProgramTables. A space forgets what was typed. */
		CARROTUSCORE_API ECheat Type(char Letter, std::span<const std::string> Words);
		void Forget() { Typed.clear(); }

	private:
		std::string Typed;
	};
}
