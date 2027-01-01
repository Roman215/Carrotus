#pragma once

#include "Foundation/Types.h"

#include <string>

namespace Carrotus::Jazz1
{
	/** Puts a typed letter behind a name, or takes the last one away for Backspace. Names have capitals, digits and spaces. */
	void EditName(std::string& Name, char Letter, std::size_t MostLetters);
}
