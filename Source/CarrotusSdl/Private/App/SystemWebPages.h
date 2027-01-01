#pragma once

#include "Kit/WebRequest.h"
#include "Shell/WebPages.h"

#include <map>
#include <memory>

namespace Carrotus::Sdl
{
	/** The web through the system's own requests, and its browser. */
	class FSystemWebPages final : public IWebPages
	{
	public:
		virtual uint32 Ask(const std::string& Address) override;
		virtual std::optional<FWebAnswer> TakeAnswer(uint32 Number) override;
		virtual void Open(const std::string& Address) override;

	private:
		/** The questions not yet answered, by their numbers. */
		std::map<uint32, std::unique_ptr<SdlKit::FWebRequest>> Requests;
		uint32 LastNumber = 0;
	};
}
