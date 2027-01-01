#include "Shell/KeptLines.h"

#include <utility>

namespace Carrotus
{
	std::vector<std::string> ReadKeptLines(const std::optional<std::vector<uint8>>& Bytes)
	{
		std::vector<std::string> Lines;
		std::string Line;
		for (const uint8 Letter : Bytes.value_or(std::vector<uint8>{}))
		{
			if (Letter != '\n')
			{
				Line.push_back(static_cast<char>(Letter));
			}
			else
			{
				Lines.push_back(std::exchange(Line, {}));
			}
		}
		return Lines;
	}
}
