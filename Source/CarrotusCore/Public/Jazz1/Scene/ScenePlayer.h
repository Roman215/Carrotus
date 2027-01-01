#pragma once

#include "Foundation/Colour.h"
#include "Library/GameFolder.h"

#include <memory>
#include <span>
#include <string_view>

namespace Carrotus::Jazz1
{
	/** The keys a scene looks at. */
	namespace SceneKey
	{
		inline constexpr uint16 Escape = 0x0001;
		inline constexpr uint16 Up = 0x0002;
		inline constexpr uint16 Left = 0x0004;
		inline constexpr uint16 PageUp = 0x0008;
		inline constexpr uint16 Space = 0x0010;
		inline constexpr uint16 Down = 0x0020;
		inline constexpr uint16 Right = 0x0040;
		inline constexpr uint16 PageDown = 0x0080;
		inline constexpr uint16 Enter = 0x0100;
		inline constexpr uint16 N = 0x0200;
		inline constexpr uint16 Y = 0x0400;
		/** A yes as well: it lies where other keyboards have the Y. */
		inline constexpr uint16 Z = 0x0800;
	}

	struct FSceneInput
	{
		/** Went down since the step before. A keyboard that repeats a held key presses it again and turns page after page. */
		uint16 Pressed = 0;
		/** Down in this step, those that went up again since the step before among them. */
		uint16 Held = 0;
	};

	/**
	 * Shows one of the game's scenes: a story, a logo, the instructions, an ending. A step is one picture of the original's
	 * screen. What the original did between two of them, reading and drawing a page, takes no time here.
	 */
	class FScenePlayer
	{
	public:
		static constexpr int32 Width = 320;
		static constexpr int32 Height = 200;

		/** Levels name scenes that never came with the game; the original goes on without them. */
		CARROTUSCORE_API static bool IsThere(const FGameFolder& Folder, std::string_view Name);
		/**
		 * Opens a scene by its file's name, with or without the ending. While a tune plays that the menu or an earlier scene
		 * has started and none has ended, those of this scene do not start.
		 */
		CARROTUSCORE_API static TResult<FScenePlayer> Open(const FGameFolder& Folder, std::string_view Name, bool bMusicPlays);

		CARROTUSCORE_API FScenePlayer(FScenePlayer&&) noexcept;
		CARROTUSCORE_API FScenePlayer& operator=(FScenePlayer&&) noexcept;
		CARROTUSCORE_API ~FScenePlayer();

		CARROTUSCORE_API void Step(const FSceneInput& Input);

		/** The numbers of the screen's pixels, row by row. */
		CARROTUSCORE_API std::span<const uint8> Pixels() const;
		/** Whether the latest step may have changed them. */
		CARROTUSCORE_API bool HavePixelsChanged() const;
		/** What the numbers look like, in 256 shades. */
		CARROTUSCORE_API FColourSet Colours() const;
		/** What the latest step asks of the music, one after another: the file of a tune to start, or nothing to end what plays. */
		CARROTUSCORE_API std::span<const std::string_view> Music() const;

		/** Over, it shows its last picture until something else is shown. */
		CARROTUSCORE_API bool IsOver() const;
		/** What the player said, where the scene asks whether to go on. */
		CARROTUSCORE_API bool HasSaidYes() const;
		/** Whether music goes on after the scene; the next one wants to know. */
		CARROTUSCORE_API bool DoesMusicPlay() const;

	private:
		struct FState;
		explicit FScenePlayer(std::unique_ptr<FState> InState);

		std::unique_ptr<FState> State;
	};
}
