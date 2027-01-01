#pragma once

#include "Jazz2/Formats/EpisodeFile.h"
#include "Jazz2/Picture/DrawContext.h"
#include "Jazz2/Picture/PlainPicture.h"
#include "Presentation/ColouredPicture.h"

namespace Carrotus::Jazz2
{
	/**
	 * The menus' pictures are as large as the screen lets them be. A zoom of AsPainted is as wide as it was painted, and a fifth
	 * higher, on a screen of 480 rows.
	 */
	inline constexpr int32 AsPainted = 0x80;

	/** A picture by its number among those loaded, its own middle at X, Y; nothing where it is too small to be seen. */
	FFrameItem* ShowScaled(const FDrawContext& C, int32 Frame, int32 X, int32 Y, int32 Zoom);
	FFrameItem* ShowScaled(const FDrawContext& C, const FPlainPicture& Picture, int32 X, int32 Y, int32 Zoom);
	/** One of those that are loaded, by itself. */
	FPlainPicture PictureOf(const FDrawContext& C, int32 Frame);
	/** The same for a picture out of an episode's file. */
	FFrameItem* ShowScaled(const FDrawContext& C, const FEpisodePicture& Picture, int32 X, int32 Y, int32 Zoom);
	/** And for one in colours of its own; a smaller one twice as large. */
	void ShowScaled(const FDrawContext& C, const FColouredPicture& Picture, int32 X, int32 Y, int32 Zoom);
	/**
	 * The picture beside the episodes, whose middle is at Y, so many ticks after another was chosen: it grows from below while the one
	 * before shrinks upwards. Each is shown by a function that takes its Y and its zoom.
	 */
	template <typename TShowBefore, typename TShowNow>
	void ShowChange(int32 Since, int32 Y, TShowBefore&& ShowBefore, TShowNow&& ShowNow)
	{
		constexpr int32 Lasts = 0x3e;
		constexpr int32 Whole = 0x40;
		if (Since < 1 || Since > Lasts)
		{
			ShowNow(Y, AsPainted);
			return;
		}
		ShowBefore(Y - Since, (Whole - Since) * 2);
		ShowNow(Y - Since + Whole - 1, Since * 2);
	}
	/** Each pixel is mixed of the four it lies between. */
	void ShowSmooth(const FDrawContext& C, int32 Frame, int32 X, int32 Y, int32 Zoom);
}
