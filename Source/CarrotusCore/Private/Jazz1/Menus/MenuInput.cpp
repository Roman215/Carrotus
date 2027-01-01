#include "Jazz1/Menus/MenuInput.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	void FMenuKeys::Step(const FMenuInput& Input)
	{
		Waiting = (Waiting & Input.Held) | Input.Pressed;
		bTouched = bTouched || Input.Pressed != 0;
		Letters.append(Input.Typed.substr(0, MostLetters - std::min(Letters.size(), MostLetters)));
	}

	bool FMenuKeys::Take(uint32 Keys)
	{
		const bool bWaits = IsWaiting(Keys);
		Waiting &= ~Keys;
		return bWaits;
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
		Waiting = 0;
		Letters.clear();
	}
}
