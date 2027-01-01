#include "PanelFace.h"

#include "Jazz1/Picture/SmallPortrait.h"
#include "Jazz2/Play/PlayerState.h"
#include "Presentation/ImageSheet.h"

#include <algorithm>
#include <string_view>

namespace Carrotus::Guests
{
	namespace
	{
		using FDrawing = std::array<std::string_view, 14>;

		struct FPaint
		{
			char Letter;
			uint8 Number;
		};

		/** What a letter of a drawing stands for among the colours that figures have in all of the second game's levels. */
		constexpr FPaint FacePaints[] = {
			{'L', 0x11},
			{'g', 0x12},
			{'G', 0x14},
			{'A', 0x16},
			{'r', 0x18},
			{'R', 0x1b},
			{'C', 0x1e},
			{'E', 0x1f},
			{'b', 0x24},
			{'y', 0x28},
			{'Z', 0x29},
			{'O', 0x2a},
			{'T', 0x2c},
			{'F', 0x2e},
			{'p', 0x30},
			{'m', 0x33},
			{'M', 0x35},
			{'o', 0x3c},
			{'D', 0x3e},
			{'k', 0x3f},
			{'w', 0x40},
			{'B', 0x46},
			{'v', 0x59},
			{'V', 0x5d},
			{'H', 0x5e},
			{'I', 0x5f},
		};
		/** The light that falls on the panel's own face from the upper left, in the panel's colours. */
		constexpr FPaint EdgePaints[] = {
			{'*', 5},
			{'+', 7},
			{'-', 13},
		};
		/** The panel where nothing is painted on it. */
		constexpr uint8 Plate = 12;

		constexpr FDrawing Jazz{
			"..+****+.+****+..",
			"..+AggA*+*AggA+..",
			"..+AgmGA*AgmGA...",
			".+*+AgmGBgmGA+...",
			"+*C*CrrrrrrRE*+..",
			"+CrCrrrrrrrRRE+..",
			"+CrRgwwggwwgGA*+.",
			"+*CRLwbkgwbkGGA+.",
			"+CrRLwbkLwbkGGA..",
			"+ERkgLLLLLkkGA-..",
			"-+E+AGLLLwwGA-...",
			".---+ABBBBBA-....",
			"....--------.....",
			".................",
		};

		constexpr FDrawing Spaz{
			".+*****+.+*****+.",
			".+CrrrC*+*CrrrC..",
			".-+CrmRE*CrmRC+..",
			"..+CrmMRCrmMRE...",
			".+*CCrrrrrrRE*+..",
			".+CrrrrrrrrrRE+..",
			".+*BwwwrrwwwRE*+.",
			"+*FrwwkrrwwkRBB*+",
			"+BOZwwkOOwwkZOOB.",
			"+*BOOZZkkZZOOBB+.",
			"+BOBBTOwwOTBBOB..",
			"-+B-+CBBBBC-+B-..",
			".--.-------.--...",
			".................",
		};

		constexpr FDrawing Lori{
			"....+*****+*****+",
			"...+*DyyyD*DyyyD+",
			"...+DyppoBDyppoB.",
			"...+DypoBDyppoB-.",
			"..+*DyyoyyyyoB*+.",
			".+*DyyyyyyyyyoB+.",
			"+*Bykkkyyyykkkk*+",
			"+HvBwwkkyywwkkoB+",
			"+IVywwkkyywwkkoB.",
			"+DyDyyyyppyyyoB-.",
			"+DyyyoyywwyooB-..",
			"-+DDDBDDBBDBB-...",
			".------------....",
			".................",
		};

		const FDrawing* DrawingOf(int32 Character)
		{
			switch (Character)
			{
			case Jazz2::Character::Jazz:
				return &Jazz;
			case Jazz2::Character::Spaz:
				return &Spaz;
			case Jazz2::Character::Lori:
				return &Lori;
			default:
				return nullptr;
			}
		}

		uint8 NumberOf(char Letter, std::span<const FPaint> Paints)
		{
			const auto Paint = std::ranges::find(Paints, Letter, &FPaint::Letter);
			return Paint != Paints.end() ? Paint->Number : 0;
		}
	}

	void FPanelFace::Take(const Jazz1::FGuestPortrait& Portrait, const FColourSet& Colours)
	{
		if (!Portrait.IsThere())
		{
			return;
		}
		// With room for the light around it.
		constexpr int32 MostAcross = Width - 2;
		constexpr int32 MostDown = Height - 2;
		const Jazz1::FGuestPortrait Small = MakeSmaller(Portrait, Colours, std::clamp(MostAcross * Portrait.Height / Portrait.Width, 1, MostDown));
		const int32 Left = (Width - Small.Width) / 2;
		const int32 Top = (Height - Small.Height) / 2;
		const auto At = [&](int32 X, int32 Y) -> uint8
		{
			const bool bIsIn = X >= Left && X < Left + Small.Width && Y >= Top && Y < Top + Small.Height;
			return bIsIn && Small.At(X - Left, Y - Top) != Small.Clear ? Small.At(X - Left, Y - Top) : uint8{0};
		};
		const auto LightAt = [&](int32 X, int32 Y)
		{
			const bool bIsLit = At(X + 1, Y) != 0 || At(X, Y + 1) != 0;
			const bool bIsDark = At(X - 1, Y) != 0 || At(X, Y - 1) != 0;
			return bIsLit ? '*' : At(X + 1, Y + 1) != 0 ? '+' : bIsDark ? '-' : '.';
		};
		Painted.assign(2, {});
		for (int32 Place = 0; Place < Width * Height; ++Place)
		{
			const int32 X = Place % Width;
			const int32 Y = Place / Width;
			Painted[0][static_cast<std::size_t>(Place)] = At(X, Y);
			Painted[1][static_cast<std::size_t>(Place)] = At(X, Y) == 0 ? NumberOf(LightAt(X, Y), EdgePaints) : uint8{0};
		}
	}

	void FPanelFace::Take(std::span<const uint8> OnPanel, std::size_t Further)
	{
		Painted.assign(2, {});
		std::ranges::transform(OnPanel.first(std::min(OnPanel.size(), Painted[0].size())), Painted[0].begin(), [Further](uint8 Number) { return static_cast<uint8>(Number + Further); });
	}

	void FPanelFace::PutOn(FImageSheet& Sheet)
	{
		std::vector<FPixels> Shown = Painted;
		if (const FDrawing* Drawing = DrawingOf(Character); Shown.empty() && Drawing != nullptr)
		{
			Shown.resize(2);
			for (std::size_t Place = 0; Place < Shown[0].size(); ++Place)
			{
				const char Letter = (*Drawing)[Place / Width][Place % Width];
				Shown[0][Place] = NumberOf(Letter, FacePaints);
				Shown[1][Place] = NumberOf(Letter, EdgePaints);
			}
		}
		if (!Shown.empty())
		{
			Face = Sheet.Add(Width, Height, Shown[0]);
			Edge = Sheet.Add(Width, Height, Shown[1]);
		}
	}

	void FPanelFace::Show(uint8 FaceColours, uint8 PanelColours, std::vector<FFrameItem>& Items) const
	{
		if (Face == FFrameItem::None)
		{
			return;
		}
		FFrameItem& Behind = Items.emplace_back();
		Behind.Kind = EFrameItem::Fill;
		Behind.Ink = FInk::Solid(Plate);
		Behind.Ink.Colours = PanelColours;
		Behind.Source = {0, 0, Width, Height};
		for (const int32 Image : {Edge, Face})
		{
			FFrameItem& Item = Items.emplace_back();
			Item.Image = Image;
			Item.Ink = FInk::Clearing(0);
			Item.Ink.Colours = Image == Face ? FaceColours : PanelColours;
			Item.Source = {0, 0, Width, Height};
		}
	}
}
