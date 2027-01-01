#include "Jazz1/Menus/NameEntry.h"

#include "Jazz1/Menus/MenuInput.h"

namespace Carrotus::Jazz1
{
	void EditName(std::string& Name, char Letter, std::size_t MostLetters)
	{
		if (Letter == FMenuInput::Backspace)
		{
			if (!Name.empty())
			{
				Name.pop_back();
			}
			return;
		}
		if (Letter >= 'a' && Letter <= 'z')
		{
			Letter = static_cast<char>(Letter - 'a' + 'A');
		}
		const bool bIsAllowed = Letter == ' ' || (Letter >= '0' && Letter <= '9') || (Letter >= 'A' && Letter <= 'Z');
		if (bIsAllowed && Name.size() < MostLetters)
		{
			Name += Letter;
		}
	}
}
