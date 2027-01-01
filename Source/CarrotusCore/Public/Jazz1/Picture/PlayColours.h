#pragma once

#include "Foundation/Colour.h"
#include "Jazz1/Formats/Blocks.h"
#include "Jazz1/Play/Play.h"

#include <array>
#include <optional>

namespace Carrotus::Jazz1
{
	/** What of a level is in sight, as far as its colours go by it. */
	struct FColourView
	{
		/** Where a view of the original's size stands in the middle of it. */
		int32 X = 0;
		int32 Y = 0;
		/** The first of the lines in sight, and how many there are. */
		int32 Top = 0;
		int32 Rows = PlayHeight;
	};

	/**
	 * The colours of a level as they are step after step: some turn, some follow the view, all of them fade. A value that
	 * belongs to the moment of play it was stepped to. Shades go from 0 to 63.
	 */
	class FPlayColours
	{
	public:
		/** Seen from far away, a sky of many colours takes its numbers from so many sets in turn: enough for the largest view and a step beyond. */
		static constexpr int32 SkySets = 5;

		CARROTUSCORE_API void SetLevel(const FLevel& Level, const FBlocks& Blocks);
		/** In place of the level's those of a guest, or of a HUD that is not the panel: they fade with the level's, and that is all. */
		void SetOthers(const FColourSet& Colours);
		/** A guest's as they are under water, all of them. */
		void SetInWater(const FLevel& Level, const FColourSet& Colours);
		/** One of those sets of a sky's colours. */
		void SetSky(const FBlocks& Blocks, int32 Number);
		/** The colours before a level's first step, which fades in from From, or is there at once where that is nothing. */
		CARROTUSCORE_API void Begin(const FLevel& Level, const FPlayState& State, std::optional<FColour> From, const FColourView& View);
		/** All are there at once: play was under way before these were. */
		void EndFade();
		/** Follows a step of play. */
		CARROTUSCORE_API void Step(const FLevel& Level, const FPlayState& State, const FPlayOutput& Output, const FColourView& View);
		/** For a set of a sky's colours: each number stands for the line of the level that it has in this view. */
		void FollowSky(const FColourView& View);

		/** Nothing moves any more, but a fade that is under way goes on. */
		void StepLastFade(const FFade& Way);

		/** What the screen shows, in 256 shades. */
		CARROTUSCORE_API FColourSet Shown() const;

	private:
		static constexpr std::size_t TurnCount = 8;
		static constexpr std::size_t TurnSize = 15;
		using FTurn = std::array<FColour, TurnSize>;

		enum class EKind : uint8
		{
			Level,
			Others,
			InWater,
			Sky,
		};

		void TakeSky(const FBlocks& Blocks);
		/** Makes the upper half of the colours what the lower one is under water. */
		void MakeWet(uint8 Background);
		void StartFade(const FLevel& Level, const FPlayState& State, const FPlayOutput& Output, const FColourView& View);
		/** How often the original moves the colours when it draws its whole view: once more where that shows a sky. */
		int32 TurnsWithView(int32 ViewY) const { return ViewY < SkyEnd ? 2 : 1; }
		void Move(const FLevel& Level, const FPlayState& State, const FColourView& View);
		void MoveSky(int32 ViewY);
		void Darken(int32 Depth);
		void Turn(const FLevel& Level, const FPlayState& State, const FColourView& View);
		void Fade(const FFade& Way);
		/** A colour as it is now; the screen has it at once unless a fade is under way. */
		void Set(std::size_t Number, FColour Colour);

		/** The level's own colours, which the moving ones are taken from. */
		FColourSet Base{};
		EKind Kind = EKind::Level;
		int32 SkySet = 0;
		std::array<FColour, 768> Sky{};
		std::array<FTurn, TurnCount> Turns{};
		std::array<FTurn, TurnCount> WetTurns{};
		std::size_t TurnPlace = 0;
		/** The line of the level where its sky ends: as far above the water as the view is high. */
		int32 SkyEnd = 0;

		/** The colours as they should be, those a fade goes to or comes back from, and those on the screen. */
		FColourSet Live{};
		FColourSet Other{};
		FColourSet Screen{};
		bool bFades = false;
		/** Of the step before; now and then two follow each other that are both odd or both even. */
		bool bWasOdd = false;
		int16 WaterBefore = 0;
	};
}
