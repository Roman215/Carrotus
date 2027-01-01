#include "Jazz2/Play/CheatTyping.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr char Beginning = 'j';
		constexpr std::size_t Begun = 2;
		constexpr std::size_t MostLetters = 31;
	}

	ECheat FCheatTyping::Type(char Letter, std::span<const std::string> Words)
	{
		const char Small = Letter >= 'A' && Letter <= 'Z' ? static_cast<char>(Letter - 'A' + 'a') : Letter;
		const bool bIsLetter = Small >= 'a' && Small <= 'z';
		const bool bIsDigit = Small >= '0' && Small <= '9';
		if (Small == Backspace)
		{
			if (!Typed.empty())
			{
				Typed.pop_back();
			}
		}
		else if (Small == ' ' && Typed.size() >= Begun)
		{
			Typed.clear();
		}
		else if (Typed.size() < Begun)
		{
			if (bIsLetter)
			{
				Small == Beginning ? Typed.push_back(Small) : Typed.clear();
			}
		}
		else if (Small == Beginning && Typed.back() == Beginning)
		{
			Typed.assign(Begun, Beginning);
		}
		else if ((bIsLetter || bIsDigit) && Typed.size() < MostLetters)
		{
			Typed.push_back(Small);
			if (const auto Word = std::ranges::find(Words, Typed); Word != Words.end())
			{
				Typed.clear();
				return static_cast<ECheat>(Word - Words.begin());
			}
		}
		return ECheat::None;
	}
}
