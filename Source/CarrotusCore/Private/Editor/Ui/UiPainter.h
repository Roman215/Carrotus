#pragma once

#include "Editor/Ui/Shade.h"
#include "Presentation/Frame.h"
#include "Settings/PlayerSettings.h"

#include <array>
#include <string>
#include <string_view>
#include <vector>

namespace Carrotus::Editor
{
	/** The editor's letters and icons on a sheet. */
	class FUiImages
	{
	public:
		static constexpr int32 LetterWidth = 8;
		static constexpr int32 LetterHeight = 10;

		explicit FUiImages(FImageSheet& Sheet);

		/** So far it is from the left edge of a letter to the next one's. */
		int32 WidthOf(char Letter) const { return Widths[PlaceOf(Letter)]; }
		int32 WidthOf(std::string_view Text) const;
		static std::size_t PlaceOf(char Letter);

		const FColourSet& Colours() const { return Shades; }
		int32 Letters() const { return LettersImage; }
		int32 Icons() const { return IconsImage; }

	private:
		static constexpr std::size_t LetterCount = 96;

		FColourSet Shades{};
		std::array<int32, LetterCount> Widths{};
		int32 LettersImage = FFrameItem::None;
		int32 IconsImage = FFrameItem::None;
	};

	/** Puts together the frame of a step: its places are pixels of the editor, each several of the display. */
	class FUiPainter
	{
	public:
		FUiPainter(FFrame& InFrame, const FUiImages& InImages) : Frame(InFrame), Images(InImages) {}

		/** An empty frame as large as the display's area. */
		void Begin(FDisplaySize Area);
		/** A page's own colours beside the editor's, which are set 0. */
		void UseColours(std::size_t Set, const FColourSet& Colours);
		/** What there is of the editor's pixels. */
		const FBox& Whole() const { return Room; }
		/** How many pixels of the display one of the editor's covers. */
		int32 Scale() const { return ScaleOfUi; }

		/** What comes until Pop is seen in this box alone. */
		void Push(const FBox& Window);
		/** The same with places and pixels of its own: the window's corner shows X and Y, and one of its pixels covers so many of the display. */
		void Push(const FBox& Window, int32 OwnScale, int32 X, int32 Y);
		void Pop();
		/** Of the window that is painted in now, in the editor's pixels. */
		const FBox& Window() const { return Windows.back().Box; }

		void Fill(const FBox& Box, uint8 Number, uint8 Colours = 0);
		/** Lets what is below show by so many quarters less. */
		void Tint(const FBox& Box, uint8 Number, uint8 Quarters = 2);
		/** The edges of a box. */
		void Outline(const FBox& Box, uint8 Number);
		void Image(int32 Image, int32 X, int32 Y, const FInk& Ink, const FBox& Source = {}, bool bMirrored = false);
		void Icon(EIcon Icon, int32 X, int32 Y, bool bFaint = false);
		/** Its first letter's upper left corner is at X and Y. */
		void Write(std::string_view Text, int32 X, int32 Y, uint8 Number);
		/** With a dark edge to its lower right, for places that are not the editor's own. */
		void WriteShaded(std::string_view Text, int32 X, int32 Y, uint8 Number);
		/** As much of a text as fits, with dots for what does not. */
		std::string Fitting(std::string_view Text, int32 Width) const;
		int32 WidthOf(std::string_view Text) const { return Images.WidthOf(Text); }

	private:
		struct FWindow
		{
			FBox Box;
			uint8 Layer = 0;
		};

		FFrameItem& Add(EFrameItem Kind, const FInk& Ink, int32 X, int32 Y);
		void Open(const FBox& Window, int32 OwnScale, int32 X, int32 Y);

		FFrame& Frame;
		const FUiImages& Images;
		FBox Room;
		int32 ScaleOfUi = 1;
		std::vector<FWindow> Windows;
	};
}
