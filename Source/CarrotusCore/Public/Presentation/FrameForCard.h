#pragma once

#include "Presentation/FrameLayout.h"
#include "Presentation/FrameShown.h"

#include <array>
#include <optional>
#include <vector>

namespace Carrotus
{
	/** Numbers side by side, as the card's programs read them. */
	using FInts2 = std::array<int32, 2>;
	using FInts3 = std::array<int32, 3>;
	using FInts4 = std::array<int32, 4>;
	using FFloats2 = std::array<float, 2>;
	using FFloats4 = std::array<float, 4>;

	/** An FFrameFloor whose rows are counted from its first one. */
	struct FFloorForCard
	{
		FInts2 Map{};
		/** Where the tiles side by side begin, and how far they go. */
		FInts3 Tiles{};
		int32 FirstRow = 0;
		float Horizon = 0;
		FFloats2 Place{};
		FFloats2 SeenAt{};
		FFloats2 Ahead{};
		FFloats2 Aside{};
		int32 Known = 0;
		int32 Every = 1;
		FFloats4 Shadow{};
	};

	/** A view of a frame with all its rows found. */
	struct FViewForCard
	{
		/** In pixels of the display, from the frame's corner. */
		FBox Window;

		std::vector<FInts4> GroundRows;
		FInts2 GroundPlace{};
		FInts3 GroundFar{};
		/** What of its picture lies under the middle of the view, and the column and row where that is seen. */
		FFloats2 GroundMiddle{};
		FFloats2 GroundSeenAt{};
		float GroundSway = 0;

		std::optional<FFloorForCard> Floor;

		bool bHasBackdrop = false;
		FInts2 BackdropPlace{};
		FInts2 BackdropStep{};

		/** The window's height where there is no water. */
		int32 WaterSurface = 0;
		std::vector<uint32> WaterRows;
		uint32 WaterColours = 0;

		std::vector<uint32> LightCorners;
		int32 LightAcross = 0;

		bool HasGround() const { return !GroundRows.empty(); }
		/** Its picture goes through water or light. */
		bool IsChanged() const { return !WaterRows.empty() || !LightCorners.empty(); }
	};

	/** A frame laid out, with all that a graphics card has to be told to draw it. */
	struct FFrameForCard
	{
		/** Quads one after the other that are drawn in one call, or a single one that bends what is below it. */
		struct FRun
		{
			int32 First = 0;
			int32 Count = 0;
			bool bBends = false;
			/** What a bending one may look at, in pixels of the display from the frame's corner. */
			FBox SeenThrough;
		};

		CARROTUSCORE_API FFrameForCard(const FFrameLayout& Layout, const FFrame& Frame, const FImageSheet& Sheet, FPixelScale InScale, const FPictureLook& InLook);

		FPictureLook Look;
		/** What lies behind everything is looked up for each pixel of the display. */
		bool bIsFineBehind = false;
		/** In pixels of the display. */
		FInts2 Size{};
		FPixelScale Scale;
		static constexpr int32 MostOwnScales = 4;
		/** How large the pixels are of what is drawn over the level in others than its own, such as signs and a panel; nothing where there are none. */
		static constexpr FPixelScale NoScale{0, 0};
		std::array<FPixelScale, MostOwnScales> OwnScales{NoScale, NoScale, NoScale, NoScale};
		/** Three to a quad. */
		std::vector<FInts4> Quads;
		std::vector<uint32> Colours;
		std::vector<FViewForCard> Views;
		/** Glow and light of one of these stay out of the others, in pixels of the display from the frame's corner. */
		std::vector<FBox> LitWindows;
		/** Those that lie below what the views do to their pictures, and those that lie above it. */
		std::vector<FRun> Runs;
		std::vector<FRun> FrontRuns;

		/** Its picture is not drawn where it is seen: something bends what lies below it, or a view's picture goes through water or light. */
		CARROTUSCORE_API bool NeedsPicture() const;
		/** Its views leave some of it free. */
		CARROTUSCORE_API bool HasRoomBesideViews() const;
		/** Pixels of the game that are single pixels of the display have no steps to smooth. */
		CARROTUSCORE_API bool HasStepsToSmooth() const;
		/** How many lines a picture tube draws for a row of the game; none for a picture without one. */
		CARROTUSCORE_API int32 TubeLines() const;

	private:
		/** 0 for the frame's own pixels, or which of the others are so large, counted from 1. */
		int32 GridOf(FPixelScale Pixels);
	};

	/** How strong the glow and the light are, in FrameLookRules.ush's measure, and how far light goes as its picture is spread twice. */
	inline constexpr float GlowStrength = 1.25f;
	inline constexpr float LightStrength = 1.0f;
	inline constexpr FFloats2 LightReaches{0.85f, 1.7f};

	/** A lit window in a smaller picture of what shines: the pixels it covers there, and the middles of the first and the last that may be looked at. */
	struct FShrunkWindow
	{
		FBox Part;
		FFloats4 Bounds{};
	};
	CARROTUSCORE_API FShrunkWindow ShrinkWindow(const FBox& Window, const FInts2& FrameSize, const FInts2& Size);
	/** How far apart the places are that spreading looks at, as far in the game's pixels whatever their size. */
	struct FSpreadSteps
	{
		FFloats2 Across{};
		FFloats2 Down{};
	};
	CARROTUSCORE_API FSpreadSteps SpreadStepsFor(FPixelScale Scale, float Reach);
}
