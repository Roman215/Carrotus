#include "Mods/PictureSheet.h"

#include <algorithm>

namespace Carrotus::Mods
{
	namespace
	{
		FGamePicture EmptySheet(std::string Name, const FSheetShape& Shape)
		{
			FGamePicture Sheet;
			Sheet.Name = std::move(Name);
			Sheet.Across = std::min(Shape.Across, Shape.Count);
			Sheet.Down = (Shape.Count + Sheet.Across - 1) / Sheet.Across;
			Sheet.Width = Sheet.Across * Shape.CellWidth;
			Sheet.Height = Sheet.Down * Shape.CellHeight;
			Sheet.Pixels.assign(static_cast<std::size_t>(Sheet.Width) * static_cast<std::size_t>(Sheet.Height), FGamePicture::Clear);
			return Sheet;
		}

		/** Do(place in the game, place on the sheet) for each pixel. */
		template <typename TDo>
		void EachPixel(const FSheetShape& Shape, int32 Width, int32 Across, TDo Do)
		{
			std::size_t InGame = 0;
			for (int32 Cell = 0; Cell < Shape.Count; ++Cell)
			{
				const int32 Left = Cell % Across * Shape.CellWidth;
				const int32 Top = Cell / Across * Shape.CellHeight;
				for (int32 Y = 0; Y < Shape.CellHeight; ++Y)
				{
					for (int32 X = 0; X < Shape.CellWidth; ++X)
					{
						Do(InGame++, static_cast<std::size_t>((Top + Y) * Width + Left + X));
					}
				}
			}
		}

		template <typename TPixel, typename TToFile, typename TToGame>
		FGamePicture MakeSheet(std::string Name, const FSheetShape& Shape, std::span<TPixel> Pixels, TToFile ToFile, TToGame ToGame)
		{
			FGamePicture Sheet = EmptySheet(std::move(Name), Shape);
			EachPixel(Shape, Sheet.Width, Sheet.Across, [&](std::size_t InGame, std::size_t OnSheet) { Sheet.Pixels[OnSheet] = ToFile(Pixels[InGame]); });
			Sheet.Put = [Shape, Pixels, ToGame](const FGamePicture& Changed) {
				EachPixel(Shape, Changed.Width, Changed.Across, [&](std::size_t InGame, std::size_t OnSheet) { Pixels[InGame] = ToGame(Changed.Pixels[OnSheet]); });
			};
			return Sheet;
		}
	}

	FGamePicture SheetOf(std::string Name, const FSheetShape& Shape, std::span<uint8> Pixels, std::optional<uint8> ClearNumber)
	{
		const auto ToFile = [ClearNumber](uint8 Pixel) { return ClearNumber == Pixel ? FGamePicture::Clear : int16{Pixel}; };
		const auto ToGame = [ClearNumber](int16 Pixel) { return Pixel == FGamePicture::Clear ? ClearNumber.value_or(uint8{0}) : static_cast<uint8>(Pixel); };
		FGamePicture Sheet = MakeSheet(std::move(Name), Shape, Pixels, ToFile, ToGame);
		Sheet.bCanBeClear = ClearNumber.has_value();
		return Sheet;
	}

	FGamePicture SheetOf(std::string Name, const FSheetShape& Shape, std::span<int16> Pixels)
	{
		const auto Same = [](int16 Pixel) { return Pixel; };
		return MakeSheet(std::move(Name), Shape, Pixels, Same, Same);
	}
}
