#include "Jazz1/Menus/MenuArt.h"

#include "Jazz1/Mods/GameArt.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr std::array<int16, FMenuArt::BonusEpisode> FirstWorlds{0, 3, 6, 9, 12, 15, 30, 33, 36, 50};
		constexpr int16 BonusStagesPerEpisode = 3;
		constexpr std::array<int16, FMenuArt::BonusEpisode> LastWorlds{18, 19, 20, 21, 22, 23, 39, 40, 41, 52};

		std::string FileOf(std::string_view Name, int32 World)
		{
			const std::string Number = std::to_string(World);
			return std::string(Name) + std::string(3 - Number.size(), '0') + Number;
		}
	}

	TResult<FMenuArt> LoadMenuArt(const FGameFolder& Folder, std::span<const uint8> Program)
	{
		FMenuArt Art;
		TResult<FMenuWords> Words = ReadMenuWords(Program);
		if (!Words)
		{
			return Words.Error();
		}
		Art.Words = std::move(Words.Value());
		PutWordsOver(Folder, Art.Words);
		TResult<FMenuPictures> Pictures = LoadMenuPictures(Folder);
		if (!Pictures)
		{
			return Pictures.Error();
		}
		Art.Pictures = std::move(Pictures.Value());
		TResult<FFont> Font = LoadFont(Folder, "FONTMN2.0FN");
		TResult<FFont> TravelFont = LoadFont(Folder, "FONTMN1.0FN");
		if (!Font || !TravelFont)
		{
			return Font ? TravelFont.Error() : Font.Error();
		}
		Art.Font = std::move(Font.Value());
		Art.TravelFont = std::move(TravelFont.Value());
		for (std::size_t Index = 0; Index < FirstWorlds.size(); ++Index)
		{
			const int16 World = FirstWorlds[Index];
			Art.Episodes[Index] = {World, static_cast<int16>(Index * BonusStagesPerEpisode), LastWorlds[Index],
				Folder.Has(FileOf("LEVEL0.", World)) && Folder.Has(FileOf("SPRITES.", World))};
		}
		Art.Episodes[FMenuArt::BonusEpisode].bIsThere = Folder.Has("BONUS.000");
		return Art;
	}
}
