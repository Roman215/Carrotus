#pragma once

#include "Foundation/Types.h"

#include <optional>
#include <string>

namespace Carrotus
{
	/** What a server answered. */
	struct FWebAnswer
	{
		/** The HTTP status; 0 where no answer came. */
		int32 Status = 0;
		std::string Body;
	};

	/** The web as the program reaches it. */
	class IWebPages
	{
	public:
		virtual ~IWebPages() = default;

		/** Asks for the page at an https address without waiting for it: the number its answer is taken by, or 0 where nothing can be asked. */
		virtual uint32 Ask(const std::string& Address) = 0;
		/** The answer to a question, once, when it has come: with no status where the server was not reached in time. */
		virtual std::optional<FWebAnswer> TakeAnswer(uint32 Number) = 0;
		/** Shows the player a page in their browser. */
		virtual void Open(const std::string& Address) = 0;
	};
}
