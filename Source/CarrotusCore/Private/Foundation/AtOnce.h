#pragma once

#include <cstddef>
#include <functional>

namespace Carrotus
{
	/** Does something for each number below Count, several at once and in no order, on half of the machine at most: the game goes on beside it. Comes back when all are done. */
	void ForEachAtOnce(std::size_t Count, const std::function<void(std::size_t)>& Do);
}
