#include <catch_amalgamated.hpp>

#include <cstdlib>
#include <exception>
#include <iostream>
#include <string_view>

namespace Catch
{
	/** Without exceptions a test that cannot go on ends the run: as CTest knows one that was skipped, or by failing. */
	[[noreturn]] void throw_exception(const std::exception& Why)
	{
		constexpr int Skipped = 4;
		std::cout.flush();
		if (std::string_view(Why.what()).find("skipping") != std::string_view::npos)
		{
			std::_Exit(Skipped);
		}
		std::terminate();
	}
}
