#include "Mods/GamePicture.h"

#include "Mods/Png.h"

#include <algorithm>
#include <array>
#include <iterator>
#include <limits>
#include <unordered_map>

namespace Carrotus::Mods
{
	namespace
	{
		constexpr uint8 HalfClear = 128;
		constexpr std::size_t MostNumbers = 256;
		constexpr int32 PaletteSide = 16;

		/** Finds the number whose colour comes nearest to one, as the eye weighs red, green and blue. */
		class FNearest
		{
		public:
			FNearest(const FColourSet& InColours, const FColourNumbers& InNumbers) : Colours(InColours), Numbers(InNumbers) {}

			int16 To(const FColour& Wanted)
			{
				const uint32 Key = static_cast<uint32>(Wanted[0]) << 16 | static_cast<uint32>(Wanted[1]) << 8 | Wanted[2];
				const auto [Place, bNew] = Known.try_emplace(Key);
				if (bNew)
				{
					int32 Least = std::numeric_limits<int32>::max();
					for (std::size_t Number = 0; Number < Colours.size(); ++Number)
					{
						if (const int32 Apart = Distance(Wanted, Colours[Number]); Numbers[Number] && Apart < Least)
						{
							Least = Apart;
							Place->second = static_cast<int16>(Number);
						}
					}
				}
				return Place->second;
			}

		private:
			static int32 Distance(const FColour& One, const FColour& Other)
			{
				constexpr std::array<int32, 3> Weights{3, 6, 1};
				int32 Sum = 0;
				for (std::size_t Part = 0; Part < Weights.size(); ++Part)
				{
					const int32 Apart = One[Part] - Other[Part];
					Sum += Weights[Part] * Apart * Apart;
				}
				return Sum;
			}

			const FColourSet& Colours;
			FColourNumbers Numbers;
			std::unordered_map<uint32, int16> Known;
		};

		std::string SizeText(int32 Width, int32 Height) { return std::to_string(Width) + " x " + std::to_string(Height); }

		FError WrongSize(const FGamePicture& Picture, const FPng& Given)
		{
			const std::string Cells = Picture.Growth == EGrowth::None ? "" : ", or another size that is " + SizeText(Picture.Across, Picture.Down) + " equal cells";
			return MakeError("it is " + SizeText(Given.Width, Given.Height) + " pixels, and has to be " + SizeText(Picture.Width, Picture.Height) + Cells);
		}

		/** With a palette where one of 256 colours is left for what is clear, and for Beside. */
		std::vector<uint8> Write(int32 Width, int32 Height, std::span<const int16> Pixels, const FColourSet& Colours, std::span<const FColour> Beside)
		{
			std::array<bool, MostNumbers> bUsed{};
			for (const int16 Pixel : Pixels)
			{
				if (Pixel >= 0 && static_cast<std::size_t>(Pixel) < MostNumbers)
				{
					bUsed[static_cast<std::size_t>(Pixel)] = true;
				}
			}
			// Clear is one number more than those beside; each takes the place of one no pixel has.
			std::vector<uint8> Free;
			for (std::size_t Number = MostNumbers; Number-- > 0 && Free.size() < Beside.size() + 1;)
			{
				if (!bUsed[Number])
				{
					Free.push_back(static_cast<uint8>(Number));
				}
			}
			const bool bHasClear = std::ranges::any_of(Pixels, [](int16 Pixel) { return Pixel < 0 || static_cast<std::size_t>(Pixel) >= MostNumbers; });
			if (bHasClear && Free.size() < Beside.size() + 1)
			{
				FPng Coloured{Width, Height, {}, {}};
				std::ranges::transform(Pixels, std::back_inserter(Coloured.Pixels), [&](int16 Pixel) {
					const auto Number = static_cast<std::size_t>(Pixel);
					return Pixel < 0 ? FPngColour{{}, 0} : Number >= MostNumbers ? FPngColour{Beside[Number - MostNumbers]} : FPngColour{Colours[Number]};
				});
				return WritePng(Coloured);
			}
			FNumberedPicture Numbered{Width, Height, {}, {}};
			for (const FColour& Colour : Colours)
			{
				Numbered.Colours.push_back({Colour});
			}
			if (bHasClear)
			{
				Numbered.Colours[Free[0]] = {{}, 0};
				for (std::size_t Index = 0; Index < Beside.size(); ++Index)
				{
					Numbered.Colours[Free[Index + 1]] = {Beside[Index]};
				}
			}
			std::ranges::transform(Pixels, std::back_inserter(Numbered.Pixels), [&](int16 Pixel) {
				const auto Number = static_cast<std::size_t>(Pixel);
				return Pixel < 0 ? Free[0] : Number >= MostNumbers ? Free[Number - MostNumbers + 1] : static_cast<uint8>(Pixel);
			});
			return WritePng(Numbered);
		}
	}

	namespace
	{
		FColour InFile(const FGamePalette& Palette, std::size_t Number)
		{
			FColour Colour = (*Palette.Colours)[Number];
			for (uint8& Part : Colour)
			{
				Part = Palette.bInSixtyFour ? static_cast<uint8>(Part << 2 | Part >> 4) : Part;
			}
			return Colour;
		}
	}

	FColourNumbers NumbersIn(std::span<const int16> Pixels)
	{
		FColourNumbers Numbers;
		for (const int16 Pixel : Pixels)
		{
			if (Pixel != FGamePicture::Clear)
			{
				Numbers.set(static_cast<std::size_t>(Pixel));
			}
		}
		return Numbers;
	}

	std::vector<uint8> WriteFile(const FGamePicture& Picture)
	{
		return Write(Picture.Width, Picture.Height, Picture.Pixels, Picture.OwnColours, {});
	}

	std::optional<std::vector<uint8>> WriteChanges(const FGamePicture& Was, const FGamePicture& Is)
	{
		constexpr auto ClearedNumber = static_cast<int16>(MostNumbers);
		const std::optional<FGamePicture> Before = InSize(Was, Is.Width, Is.Height);
		if (!Before)
		{
			return std::nullopt;
		}
		std::vector<int16> Changes(Is.Pixels.size(), FGamePicture::Clear);
		// A picture that only grew has nothing to show but its size.
		bool bAny = Was.Width != Is.Width || Was.Height != Is.Height;
		for (std::size_t At = 0; At < Changes.size(); ++At)
		{
			if (Is.Pixels[At] != Before->Pixels[At])
			{
				Changes[At] = Is.Pixels[At] == FGamePicture::Clear ? ClearedNumber : Is.Pixels[At];
				bAny = true;
			}
		}
		return bAny ? std::optional(Write(Is.Width, Is.Height, Changes, Is.Colours, std::span(&ClearsInChanges, 1))) : std::nullopt;
	}

	std::optional<FGamePicture> InSize(const FGamePicture& Picture, int32 Width, int32 Height)
	{
		if (Picture.Width == Width && Picture.Height == Height)
		{
			return Picture;
		}
		if (Picture.Growth == EGrowth::None || Width % Picture.Across != 0 || Height % Picture.Down != 0)
		{
			return std::nullopt;
		}
		FGamePicture Sized = Picture;
		Sized.Width = Width;
		Sized.Height = Height;
		Sized.Pixels.assign(static_cast<std::size_t>(Width) * static_cast<std::size_t>(Height), FGamePicture::Clear);
		const bool bAboutMiddle = Picture.Growth == EGrowth::AboutMiddle;
		const int32 Aside = bAboutMiddle ? Sized.CellWidth() / 2 - Picture.CellWidth() / 2 : 0;
		const int32 Below = bAboutMiddle ? Sized.CellHeight() / 2 - Picture.CellHeight() / 2 : 0;
		for (int32 Y = 0; Y < Picture.Height; ++Y)
		{
			const int32 ToY = Y % Picture.CellHeight() + Below;
			for (int32 X = 0; X < Picture.Width; ++X)
			{
				const int32 ToX = X % Picture.CellWidth() + Aside;
				if (ToX >= 0 && ToX < Sized.CellWidth() && ToY >= 0 && ToY < Sized.CellHeight())
				{
					const int32 InSizedY = Y / Picture.CellHeight() * Sized.CellHeight() + ToY;
					const int32 InSizedX = X / Picture.CellWidth() * Sized.CellWidth() + ToX;
					Sized.Pixels[static_cast<std::size_t>(InSizedY * Width + InSizedX)] = Picture.Pixels[static_cast<std::size_t>(Y * Picture.Width + X)];
				}
			}
		}
		return Sized;
	}

	TResult<std::optional<std::vector<uint8>>> WriteChanges(const FGamePicture& Was, std::span<const uint8> Is)
	{
		TResult<FPng> Given = ReadPng(Is);
		if (!Given)
		{
			return Given.Error();
		}
		const std::optional<FGamePicture> Before = InSize(Was, Given->Width, Given->Height);
		if (!Before)
		{
			return WrongSize(Was, Given.Value());
		}
		bool bAny = Was.Width != Given->Width || Was.Height != Given->Height;
		FPng Changes{Given->Width, Given->Height, {}, {}};
		for (std::size_t At = 0; At < Before->Pixels.size(); ++At)
		{
			const auto& [Colour, Alpha] = Given->Pixels[At];
			const int16 Number = Before->Pixels[At];
			const bool bIsClear = Alpha < HalfClear;
			const auto Shows = [&](std::size_t Own) { return Was.OwnColours[Own] == Colour || Was.Colours[Own] == Colour; };
			const bool bSame = Number == FGamePicture::Clear ? bIsClear : !bIsClear && Shows(static_cast<std::size_t>(Number));
			Changes.Pixels.push_back(bSame ? FPngColour{{}, 0} : FPngColour{bIsClear ? ClearsInChanges : Colour});
			bAny = bAny || !bSame;
		}
		return bAny ? std::optional(WritePng(Changes)) : std::nullopt;
	}

	std::optional<FError> LayOver(FGamePicture& Picture, std::span<const uint8> File, bool bOnlyChanges)
	{
		const TResult<FPng> Given = ReadPng(File);
		if (!Given)
		{
			return Given.Error();
		}
		std::optional<FGamePicture> Laid = InSize(Picture, Given->Width, Given->Height);
		if (!Laid)
		{
			return WrongSize(Picture, Given.Value());
		}
		FNearest Nearest(Picture.Colours, Picture.Steady);
		const auto Shows = [&Picture](std::size_t Number, const FColour& Colour) { return Picture.OwnColours[Number] == Colour || Picture.Colours[Number] == Colour; };
		for (std::size_t At = 0; At < Laid->Pixels.size(); ++At)
		{
			const auto& [Colour, Alpha] = Given->Pixels[At];
			int16& Pixel = Laid->Pixels[At];
			if (Alpha < HalfClear)
			{
				Pixel = bOnlyChanges || !Picture.bCanBeClear ? Pixel : FGamePicture::Clear;
			}
			else if (bOnlyChanges && Colour == ClearsInChanges)
			{
				Pixel = FGamePicture::Clear;
			}
			else if (!Given->Numbers.empty() && (Picture.bTakesNumbers || Picture.Steady[Given->Numbers[At]]) && Shows(Given->Numbers[At], Colour))
			{
				Pixel = Given->Numbers[At];
			}
			else if (Pixel == FGamePicture::Clear || !Shows(static_cast<std::size_t>(Pixel), Colour))
			{
				Pixel = Nearest.To(Colour);
			}
		}
		Picture = std::move(*Laid);
		return std::nullopt;
	}

	std::vector<uint8> WriteFile(const FGamePalette& Palette)
	{
		FNumberedPicture Picture{PaletteSide, PaletteSide, {}, {}};
		for (std::size_t Number = 0; Number < Palette.Colours->size(); ++Number)
		{
			Picture.Pixels.push_back(static_cast<uint8>(Number));
			Picture.Colours.push_back({InFile(Palette, Number)});
		}
		return WritePng(Picture);
	}

	std::optional<std::vector<uint8>> WriteChanges(const FColourSet& Was, const FGamePalette& Is)
	{
		if (*Is.Colours == Was)
		{
			return std::nullopt;
		}
		FPng Picture{PaletteSide, PaletteSide, {}, {}};
		for (std::size_t Number = 0; Number < Was.size(); ++Number)
		{
			Picture.Pixels.push_back((*Is.Colours)[Number] == Was[Number] ? FPngColour{{}, 0} : FPngColour{InFile(Is, Number)});
		}
		return WritePng(Picture);
	}

	std::optional<FError> LayOver(const FGamePalette& Palette, std::span<const uint8> File)
	{
		const TResult<FPng> Given = ReadPng(File);
		if (!Given)
		{
			return Given.Error();
		}
		if (Given->Width != PaletteSide || Given->Height != PaletteSide)
		{
			return MakeError("it is " + SizeText(Given->Width, Given->Height) + " pixels, and has to be " + SizeText(PaletteSide, PaletteSide));
		}
		for (std::size_t Number = 0; Number < Palette.Colours->size(); ++Number)
		{
			if (Given->Pixels[Number].Alpha < HalfClear)
			{
				continue;
			}
			FColour Colour = Given->Pixels[Number].Colour;
			for (uint8& Part : Colour)
			{
				Part = Palette.bInSixtyFour ? Part >> 2 : Part;
			}
			(*Palette.Colours)[Number] = Colour;
		}
		return std::nullopt;
	}
}
