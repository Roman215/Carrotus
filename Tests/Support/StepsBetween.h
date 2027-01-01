#pragma once

#include "Shell/GameShell.h"

#include <cstdint>
#include <map>
#include <string>
#include <tuple>
#include <unordered_map>
#include <vector>

namespace Carrotus::Tests
{
	/**
	 * Looks at what a display shows between two steps, for which there is no original to compare with: what is seen there has to
	 * be seen at one of the two steps as well.
	 */
	class FStepsBetween
	{
	public:
		enum class EFault : uint8
		{
			/** Seen between two steps, hidden at both. */
			Flashes,
			/** Moves but has no key, so it is ahead of everything that is on its way. */
			Unkeyed,
			/** Two things with the same key: one comes from the other's place. */
			SameKey,
			/** On its way to where it was put, not moved. */
			Slides,
		};

		struct FFault
		{
			/** Pixels of the display, or how often. */
			int32 Count = 0;
			/** The most in one picture. */
			int32 Most = 0;
			int32 InLatest = 0;
			int32 LatestStep = 0;
			/** Where that was. */
			std::string Example;
		};

		void Look(const IGameShell& Game, int32 Step);
		/** By the fault, the layer and what tells the thing. */
		const std::map<std::tuple<EFault, int32, std::string>, FFault>& All() const { return Faults; }

	private:
		struct FMove
		{
			int32 X = 0;
			int32 Y = 0;
			int32 Step = 0;
			bool bWasFar = false;
		};

		void LookForFlashes(const IGameShell& Game, const FFrame& Now, const FFrame& Then, double Alpha, int32 Step);
		void LookAtKeys(const IGameShell& Game, const FFrame& Now, const FFrame& Then, int32 Step);
		void Add(EFault Fault, int32 Layer, const std::string& What, int32 Step, const std::string& Where);

		std::map<std::tuple<EFault, int32, std::string>, FFault> Faults;
		std::unordered_map<uint64, FMove> Moves;
	};
}
