#include "Editor/Ui/UiPainter.h"

#include "Editor/Ui/EditorArt.h"
#include "Foundation/Inflate.h"

#include <algorithm>

namespace Carrotus::Editor
{
	namespace
	{
		constexpr int32 LettersAcross = 16;
		constexpr int32 IconsAcross = 8;
		constexpr FBox LettersSize{0, 0, LettersAcross * FUiImages::LetterWidth, 6 * FUiImages::LetterHeight};
		constexpr FBox IconsSize{0, 0, IconsAcross * IconSize, 5 * IconSize};
		/** The editor has about so many rows, whatever the display has. */
		constexpr int32 Rows = 480;

		std::vector<uint8> PixelsOf(std::span<const uint8> Packed, const FBox& Size)
		{
			const auto Count = static_cast<std::size_t>(Size.Width * Size.Height);
			TResult<std::vector<uint8>> Pixels = Inflate(Packed, Count);
			return Pixels ? std::move(Pixels.Value()) : std::vector<uint8>(Count);
		}
	}

	FUiImages::FUiImages(FImageSheet& Sheet)
	{
		for (std::size_t Number = 0; Number < EditorArt.Colours.size() / 3; ++Number)
		{
			Shades[Number] = {EditorArt.Colours[Number * 3], EditorArt.Colours[Number * 3 + 1], EditorArt.Colours[Number * 3 + 2]};
		}
		const std::vector<uint8> Letters = PixelsOf(EditorArt.Letters, LettersSize);
		constexpr int32 WidthOfBlank = 4;
		for (std::size_t Letter = 0; Letter < LetterCount; ++Letter)
		{
			const auto At = static_cast<int32>(Letter);
			int32 Last = WidthOfBlank - 2;
			for (int32 Place = 0; Place < LetterWidth * LetterHeight; ++Place)
			{
				const int32 X = At % LettersAcross * LetterWidth + Place % LetterWidth;
				const int32 Y = At / LettersAcross * LetterHeight + Place / LetterWidth;
				const bool bIsSeen = Letters[static_cast<std::size_t>(Y * LettersSize.Width + X)] != Shade::Clear;
				Last = bIsSeen ? std::max(Widths[Letter] == 0 ? 0 : Last, Place % LetterWidth) : Last;
				Widths[Letter] = bIsSeen ? 1 : Widths[Letter];
			}
			Widths[Letter] = Last + 2;
		}
		LettersImage = Sheet.Add(LettersSize.Width, LettersSize.Height, Letters);
		IconsImage = Sheet.Add(IconsSize.Width, IconsSize.Height, PixelsOf(EditorArt.Icons, IconsSize));
	}

	std::size_t FUiImages::PlaceOf(char Letter)
	{
		constexpr char Unknown = '?';
		return static_cast<std::size_t>((Letter >= ' ' && Letter <= '~' ? Letter : Unknown) - ' ');
	}

	int32 FUiImages::WidthOf(std::string_view Text) const
	{
		int32 Width = 0;
		for (const char Letter : Text)
		{
			Width += WidthOf(Letter);
		}
		return std::max(Width - 1, 0);
	}

	void FUiPainter::Begin(FDisplaySize Area)
	{
		ScaleOfUi = std::max(1, (Area.Height + Rows / 2) / Rows);
		Room = {0, 0, (Area.Width + ScaleOfUi - 1) / ScaleOfUi, (Area.Height + ScaleOfUi - 1) / ScaleOfUi};
		Frame.Clear();
		Frame.Width = Area.Width;
		Frame.Height = Area.Height;
		Frame.Colours.front() = Images.Colours();
		Windows.clear();
		Open(Room, ScaleOfUi, 0, 0);
	}

	void FUiPainter::UseColours(std::size_t Set, const FColourSet& Colours)
	{
		Frame.Colours.resize(std::max(Frame.Colours.size(), Set + 1));
		Frame.Colours[Set] = Colours;
	}

	void FUiPainter::Open(const FBox& Window, int32 OwnScale, int32 X, int32 Y)
	{
		const FBox Seen = Windows.empty() ? Window : Common(Windows.back().Box, Window);
		// A step can have no more of them than a number of a layer tells apart.
		constexpr std::size_t MostLayers = 250;
		if (Frame.Layers.size() < MostLayers)
		{
			FFrameLayer& Layer = Frame.Layers.emplace_back();
			Layer.Window = {Seen.X * ScaleOfUi, Seen.Y * ScaleOfUi, Seen.Width * ScaleOfUi, Seen.Height * ScaleOfUi};
			Layer.Scale = {OwnScale, OwnScale};
			Layer.X = X + (Seen.X - Window.X) * ScaleOfUi / OwnScale;
			Layer.Y = Y + (Seen.Y - Window.Y) * ScaleOfUi / OwnScale;
		}
		Windows.push_back({Seen, static_cast<uint8>(Frame.Layers.size() - 1)});
	}

	void FUiPainter::Push(const FBox& Window)
	{
		Open(Window, ScaleOfUi, Window.X, Window.Y);
	}

	void FUiPainter::Push(const FBox& Window, int32 OwnScale, int32 X, int32 Y)
	{
		Open(Window, OwnScale, X, Y);
	}

	void FUiPainter::Pop()
	{
		Windows.pop_back();
	}

	FFrameItem& FUiPainter::Add(EFrameItem Kind, const FInk& Ink, int32 X, int32 Y)
	{
		FFrameItem& Item = Frame.Items.emplace_back();
		Item.Kind = Kind;
		Item.Layer = Windows.back().Layer;
		Item.Ink = Ink;
		Item.X = X;
		Item.Y = Y;
		return Item;
	}

	void FUiPainter::Fill(const FBox& Box, uint8 Number, uint8 Colours)
	{
		FInk Ink = FInk::Solid(Number);
		Ink.Colours = Colours;
		Add(EFrameItem::Fill, Ink, Box.X, Box.Y).Source = {0, 0, Box.Width, Box.Height};
	}

	void FUiPainter::Tint(const FBox& Box, uint8 Number, uint8 Quarters)
	{
		FInk Ink = FInk::Solid(Number);
		Ink.Own = Quarters;
		Ink.Below = static_cast<uint8>(FInk::AllQuarters - Quarters);
		Add(EFrameItem::Fill, Ink, Box.X, Box.Y).Source = {0, 0, Box.Width, Box.Height};
	}

	void FUiPainter::Outline(const FBox& Box, uint8 Number)
	{
		Fill({Box.X, Box.Y, Box.Width, 1}, Number);
		Fill({Box.X, Box.Y + Box.Height - 1, Box.Width, 1}, Number);
		Fill({Box.X, Box.Y + 1, 1, Box.Height - 2}, Number);
		Fill({Box.X + Box.Width - 1, Box.Y + 1, 1, Box.Height - 2}, Number);
	}

	void FUiPainter::Image(int32 Image, int32 X, int32 Y, const FInk& Ink, const FBox& Source, bool bMirrored)
	{
		if (Image == FFrameItem::None)
		{
			return;
		}
		FFrameItem& Item = Add(EFrameItem::Image, Ink, X, Y);
		Item.Image = Image;
		Item.Source = Source;
		Item.bMirrored = bMirrored;
	}

	void FUiPainter::Icon(EIcon Icon, int32 X, int32 Y, bool bFaint)
	{
		if (Icon == EIcon::None)
		{
			return;
		}
		const auto Number = static_cast<int32>(Icon);
		FInk Ink = FInk::Clearing(Shade::Clear);
		Ink.Own = bFaint ? 1 : FInk::AllQuarters;
		Ink.Below = static_cast<uint8>(FInk::AllQuarters - Ink.Own);
		Image(Images.Icons(), X, Y, Ink, {Number % IconsAcross * IconSize, Number / IconsAcross * IconSize, IconSize, IconSize});
	}

	void FUiPainter::Write(std::string_view Text, int32 X, int32 Y, uint8 Number)
	{
		FInk Ink = FInk::Clearing(Shade::Clear);
		Ink.Keep = 0;
		Ink.Set = Number;
		for (const char Letter : Text)
		{
			const auto Place = static_cast<int32>(FUiImages::PlaceOf(Letter));
			const int32 Width = Images.WidthOf(Letter);
			if (Letter != ' ')
			{
				Image(Images.Letters(), X, Y, Ink,
					{Place % LettersAcross * FUiImages::LetterWidth, Place / LettersAcross * FUiImages::LetterHeight, Width - 1, FUiImages::LetterHeight});
			}
			X += Width;
		}
	}

	void FUiPainter::WriteShaded(std::string_view Text, int32 X, int32 Y, uint8 Number)
	{
		Write(Text, X + 1, Y + 1, Shade::Black);
		Write(Text, X, Y, Number);
	}

	std::string FUiPainter::Fitting(std::string_view Text, int32 Width) const
	{
		constexpr std::string_view Dots = "..";
		if (WidthOf(Text) <= Width)
		{
			return std::string(Text);
		}
		while (!Text.empty() && WidthOf(Text) + 1 + WidthOf(Dots) > Width)
		{
			Text.remove_suffix(1);
		}
		return Text.empty() ? std::string() : std::string(Text) + std::string(Dots);
	}
}
