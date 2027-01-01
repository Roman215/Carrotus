#pragma once

#include "Foundation/Colour.h"
#include "Foundation/Result.h"
#include "Jazz1/Formats/PackedPicture.h"

#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <variant>

namespace Carrotus::Jazz1
{
	/** What a page of a scene is drawn by, one after another. What concerns the texts holds from page to page. */
	namespace SceneOrder
	{
		struct FDrawPicture
		{
			int16 X = 0;
			int16 Y = 0;
			uint16 Picture = 0;
		};

		/** The first frame of an animation, whose others follow once the page is up. */
		struct FDrawFirstFrame
		{
			uint16 Animation = 0;
		};

		/** Where texts go: a line starts at the left edge, is centred between the edges or ends at the right one. */
		struct FSetWindow
		{
			int16 Left = 0;
			int16 Top = 0;
			int16 Right = 0;
			int16 Bottom = 0;
		};

		/** Darkens the window: each pixel takes the page's colour that comes closest to so many 256ths of its own. */
		struct FDarken
		{
			uint16 Share = 0;
		};

		struct FGoTo
		{
			int16 X = 0;
			int16 Y = 0;
		};

		struct FSetFont
		{
			uint16 Font = 0;
		};

		struct FSetTint
		{
			uint16 Tint = 0;
		};

		struct FSetShadow
		{
			bool bIsOn = false;
			uint8 Colour = 0;
		};

		struct FSetSpacing
		{
			int16 Spacing = 0;
		};

		enum class EAlignment : uint8
		{
			Left,
			Right,
			Centre,
		};

		struct FAlign
		{
			EAlignment Alignment = EAlignment::Left;
		};

		/** A line of text, as numbers of letters. */
		struct FWrite
		{
			/** Two numbers above all letters stand for the page's number and for how many there are. */
			static constexpr uint8 PageCount = 0x8a;
			static constexpr uint8 PageNumber = 0x8b;

			std::vector<uint8> Letters;
		};
	}

	using FSceneOrder = std::variant<SceneOrder::FDrawPicture, SceneOrder::FDrawFirstFrame, SceneOrder::FSetWindow, SceneOrder::FDarken,
		SceneOrder::FGoTo, SceneOrder::FSetFont, SceneOrder::FSetTint, SceneOrder::FSetShadow, SceneOrder::FSetSpacing,
		SceneOrder::FAlign, SceneOrder::FWrite>;

	/** How a page comes and goes. */
	enum class EScenePageChange : uint8
	{
		Fade,
		/** Comes through a circle that opens, goes in a fade. */
		Circle,
		Cut,
	};

	struct FScenePage
	{
		static constexpr int32 None = -1;

		std::vector<FSceneOrder> Orders;
		FColourSet Colours{};
		/** Holds for the pages after it too. */
		std::optional<EScenePageChange> Change;

		int32 Animation = None;
		/** An animation's next frame comes when more pictures than this have passed. */
		uint16 FrameWait = 0;

		/** The tune that starts with the page, if any, and whether music ends with it. */
		std::string Music;
		bool bEndsMusic = false;

		/** How long it stands; for ever where it is 0, or as long as its animation where the keys do not turn it. */
		uint8 Seconds = 0;
		bool bKeysTurn = true;
		/** Waits for a yes or a no. */
		bool bAsks = false;
		bool bIsLast = false;
	};

	enum class ESceneFrameCoding : uint8
	{
		/** Nothing changes. */
		Same,
		Packed,
		/** The whole picture, much of it taken from the row above. */
		Rows,
		/** What differs from the picture on the screen. */
		Changes,
	};

	/** A frame's place in the scene's file. */
	struct FSceneFrame
	{
		ESceneFrameCoding Coding = ESceneFrameCoding::Same;
		uint32 Start = 0;
		uint32 Size = 0;
	};

	struct FSceneAnimation
	{
		std::vector<FSceneFrame> Frames;
		/** The frame that follows the last one; none where the animation ends. */
		std::optional<std::size_t> Next;
	};

	/** A story, a logo, the instructions: pages the player goes through. */
	struct FScene
	{
		static constexpr std::size_t FontCount = 3;

		std::vector<FScenePage> Pages;
		std::vector<FPackedPicture> Pictures;
		std::vector<FSceneAnimation> Animations;
		/** The fonts its texts choose from, by the names of their files without the ending; an empty name where there is none. */
		std::array<std::string, FontCount> Fonts;
		/** The whole file, for the frames, which are unpacked as they are shown. */
		std::vector<uint8> Bytes;

		std::span<const uint8> Code(const FSceneFrame& Frame) const { return std::span(Bytes).subspan(Frame.Start, Frame.Size); }
	};

	/** The name of a scene's file, which the program and the levels give with or without its ending. */
	CARROTUSCORE_API std::string SceneFileName(std::string_view Name);
	/** Reads one of the files *.0SC. */
	CARROTUSCORE_API TResult<FScene> ReadScene(std::vector<uint8> Bytes);
}
