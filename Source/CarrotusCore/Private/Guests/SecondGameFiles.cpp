#include "SecondGameFiles.h"

#include "Jazz2/Menus/MenuStage.h"
#include "Jazz2/Mods/GameArt.h"
#include "Jazz2/Mods/GameSounds.h"
#include "Jazz2/Mods/Look.h"
#include "Jazz2/Play/PlayerState.h"

namespace Carrotus::Guests
{
	FColourSet InSixtyFourShades(FColourSet Colours)
	{
		for (FColour& Colour : Colours)
		{
			for (uint8& Part : Colour)
			{
				Part >>= 2;
			}
		}
		return Colours;
	}

	TRead<Jazz2::FAnimationSet> FSecondGameFiles::SetWith(const Jazz2::FLook* Look, int32 Number) const
	{
		std::shared_ptr<const Jazz2::FAnimationSet> Own = Look != nullptr ? Look->Find(Number) : nullptr;
		return Own != nullptr ? TRead<Jazz2::FAnimationSet>(std::move(Own)) : Library.ReadSet(Number);
	}

	FColourSet FSecondGameFiles::ColoursWith(const Jazz2::FLook* Look) const
	{
		if (Look == nullptr)
		{
			return Colours;
		}
		const FColourSet Own = InSixtyFourShades(Look->Colours.Seen());
		FColourSet All = Colours;
		for (std::size_t Number = 0; Number < All.size(); ++Number)
		{
			All[Number] = Look->Colours.AtNumbers()[Number] ? Own[Number] : All[Number];
		}
		return All;
	}

	TResult<FColourSet> ReadMenuColours(const FGameFolder& SecondGame)
	{
		const TResult<Jazz2::FDataLibrary> Data = Jazz2::LoadData(SecondGame);
		return Data ? Jazz2::ReadColours(Data.Value(), Jazz2::FMenuArt::ColoursName) : TResult<FColourSet>(Data.Error());
	}

	TResult<Jazz2::FLanguageFile> ReadWords(const FInstalledEdition& SecondGame, std::string_view Language)
	{
		constexpr std::string_view English = "English";
		constexpr std::string_view Ending = ".j2s";
		const FGameFolder Folder = SecondGame.Files();
		return Jazz2::LoadLanguage(Folder, Language.empty() || !Folder.Has(std::string(Language).append(Ending)) ? English : Language);
	}

	TResult<FSecondGameFiles> ReadSecondGame(const FInstalledEdition& SecondGame)
	{
		const FGameFolder Folder = SecondGame.Files();
		const TResult<std::vector<uint8>> Program = Folder.Read(SecondGame.Program.filename().string());
		if (!Program)
		{
			return Program.Error();
		}
		TResult<Jazz2::FProgramTables> Tables = Jazz2::ReadProgramTables(Program.Value());
		if (!Tables)
		{
			return Tables.Error();
		}
		const TResult<FColourSet> Colours = Jazz2::ReadFigureColours(Folder);
		if (!Colours)
		{
			return Colours.Error();
		}
		TResult<Jazz2::FAnimationLibrary> Library = Jazz2::LoadAnimations(Folder);
		if (!Library)
		{
			return Library.Error();
		}
		return FSecondGameFiles{std::move(Tables.Value()), std::move(Library.Value()), InSixtyFourShades(Colours.Value())};
	}

	int32 CharacterOf(Jazz1::EHero Hero)
	{
		switch (Hero)
		{
		case Jazz1::EHero::Spaz:
			return Jazz2::Character::Spaz;
		case Jazz1::EHero::Lori:
			return Jazz2::Character::Lori;
		case Jazz1::EHero::SecondJazz:
			return Jazz2::Character::Jazz;
		default:
			return Jazz2::Character::FirstJazz;
		}
	}
}
