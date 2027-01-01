#include "Foundation/AtOnce.h"

#include <algorithm>
#include <atomic>
#include <thread>
#include <vector>

namespace Carrotus
{
	void ForEachAtOnce(std::size_t Count, const std::function<void(std::size_t)>& Do)
	{
		std::atomic<std::size_t> Next{0};
		const auto Work = [&] {
			for (std::size_t Number = Next++; Number < Count; Number = Next++)
			{
				Do(Number);
			}
		};
		const std::size_t Most = std::max<std::size_t>(std::thread::hardware_concurrency() / 2, 1);
		std::vector<std::thread> Helpers;
		for (std::size_t Helper = 1; Helper < std::min(Most, Count); ++Helper)
		{
			Helpers.emplace_back(Work);
		}
		Work();
		std::ranges::for_each(Helpers, [](std::thread& Helper) { Helper.join(); });
	}
}
