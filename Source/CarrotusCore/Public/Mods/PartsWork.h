#pragma once

#include "Foundation/Types.h"
#include "Mods/Content.h"

#include <atomic>
#include <functional>
#include <thread>
#include <vector>

namespace Carrotus::Mods
{
	/** Goes through all of a game's content on threads of its own while the game goes on. */
	class FPartsWork
	{
	public:
		struct FTasks
		{
			/** Finds what there is to go through. */
			std::function<std::vector<FContentPart>()> Begin;
			/** Several are done at once, in no order. */
			std::function<void(const FContent&)> Do;
			/** After the last, unless the work was stopped. */
			std::function<void()> End;
		};

		CARROTUSCORE_API explicit FPartsWork(FTasks InTasks);
		/** What is not begun yet is left. */
		CARROTUSCORE_API ~FPartsWork();
		FPartsWork(const FPartsWork&) = delete;
		FPartsWork& operator=(const FPartsWork&) = delete;

		bool IsOver() const { return bOver; }
		/** Does what is left before anything else goes on. */
		CARROTUSCORE_API void Finish();
		/** How many parts there are, once that is known, and how many of them are done. */
		std::size_t PartCount() const { return Count; }
		std::size_t PartsDone() const { return Done; }

	private:
		void Run();

		const FTasks Tasks;
		std::atomic<std::size_t> Count{0};
		std::atomic<std::size_t> Done{0};
		std::atomic<bool> bStop{false};
		std::atomic<bool> bOver{false};
		std::thread Leader;
	};
}
