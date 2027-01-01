#include "Jazz2/Mods/GameArt.h"

#include "Jazz2/Menus/MenuStage.h"
#include "Jazz2/Mods/GameSounds.h"
#include "Jazz2/Mods/ScreenArt.h"
#include "Jazz2/Play/PlayWorld.h"
#include "Library/GameFolder.h"
#include "Mods/ModFiles.h"
#include "Mods/PictureNames.h"

#include <algorithm>
#include <memory>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** Any tileset has the colours that figures are painted in. */
		constexpr std::string_view Painted = "Castle1.j2t";
		constexpr std::string_view DataFile = "Data.j2d";
		constexpr std::string_view AskingPicture = "Picture.Continue";

		/** Those above are each tileset's own, and so are a few below. Nothing has the first, which some drawing takes for none. */
		Mods::FColourNumbers ColoursOfFigures()
		{
			constexpr std::size_t FirstOfTileset = 0x60;
			Mods::FColourNumbers Numbers = Mods::NumbersBelow(FirstOfTileset);
			for (const std::size_t Differs : {0x00, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x38, 0x39, 0x3a})
			{
				Numbers.reset(Differs);
			}
			return Numbers;
		}

		TResult<FDataLibrary> ReadData(const FGameFolder& Folder)
		{
			TResult<std::vector<uint8>> File = Folder.Read(DataFile);
			return File ? FDataLibrary::Open(std::move(File.Value())) : TResult<FDataLibrary>(File.Error());
		}

		bool ChangesData(const Mods::FModFiles* Mods)
		{
			return Mods != nullptr && (Mods->HasUnder("pictures/screens") || Mods->HasUnder("pictures/menu") || Mods->HasUnder("palettes"));
		}
	}

	TResult<FColourSet> ReadFigureColours(const FGameFolder& Folder)
	{
		const TResult<std::vector<uint8>> File = Folder.Read(Painted);
		const TResult<FTileset> Tileset = File ? ReadTileset(File.Value()) : TResult<FTileset>(File.Error());
		return Tileset ? TResult<FColourSet>(Tileset.Value().Colours) : TResult<FColourSet>(Tileset.Error());
	}

	TResult<FSetsColours> FSetsColours::Read(const FGameFolder& Folder)
	{
		const TResult<FColourSet> Figures = ReadFigureColours(Folder);
		const TResult<FDataLibrary> Own = ReadData(Folder);
		const TResult<FDataLibrary> Now = LoadData(Folder);
		if (!Figures || !Own || !Now)
		{
			return !Figures ? Figures.Error() : !Own ? Own.Error() : Now.Error();
		}
		FSetsColours Colours;
		Colours.Figures = {Figures.Value(), Figures.Value(), ColoursOfFigures()};
		const auto ColoursIn = [](const FDataLibrary& Data) { return ReadColours(Data, FMenuArt::ColoursName); };
		const auto AskingIn = [](const FDataLibrary& Data) {
			const TResult<FScreenPicture> Picture = ReadPicture(Data, AskingPicture);
			return Picture ? TResult<FColourSet>(Picture->Colours) : TResult<FColourSet>(Picture.Error());
		};
		const auto Take = [&](auto Find, FSetColours& To) -> std::optional<FError> {
			const TResult<FColourSet> Before = Find(Own.Value());
			const TResult<FColourSet> After = Find(Now.Value());
			if (!Before || !After)
			{
				return !Before ? Before.Error() : After.Error();
			}
			To = {After.Value(), Before.Value(), ~Mods::NumbersBelow(1)};
			return std::nullopt;
		};
		for (const std::optional<FError>& Failed : {Take(ColoursIn, Colours.Menus), Take(AskingIn, Colours.Asking)})
		{
			if (Failed)
			{
				return *Failed;
			}
		}
		return Colours;
	}

	const FSetColours& FSetsColours::Of(int32 Set) const
	{
		switch (Set)
		{
		case AnimationSet::MenuPictures:
		case AnimationSet::MenuFont:
			return Menus;
		case AnimationSet::Continue:
			return Asking;
		default:
			return Figures;
		}
	}

	TResult<FAnimationLibrary> LoadAnimations(const FGameFolder& Folder)
	{
		TResult<std::vector<uint8>> File = Folder.Read("Anims.j2a");
		TResult<FAnimationLibrary> Library = File ? FAnimationLibrary::Open(std::move(File.Value())) : TResult<FAnimationLibrary>(File.Error());
		if (!Library || Folder.Mods() == nullptr || (!Folder.Mods()->HasUnder("pictures/sprites") && !Folder.Mods()->HasUnder(Mods::Folder::Sounds)))
		{
			return Library;
		}
		const TResult<FSetsColours> Colours = FSetsColours::Read(Folder);
		if (!Colours)
		{
			return Colours.Error();
		}
		Library->ChangeWith([Folder, Colours = Colours.Value()](int32 Number, std::shared_ptr<const FAnimationSet> Own) {
			const Mods::FModFiles& Mods = *Folder.Mods();
			const bool bHasPictures = Mods.HasUnder("pictures/sprites/" + NameOfSet(Number));
			const bool bHasSounds = Mods.HasUnder(std::string(Mods::Folder::Sounds) + "/" + NameOfSet(Number));
			if (!bHasPictures && !bHasSounds)
			{
				return Own;
			}
			const auto Changed = std::make_shared<FAnimationSet>(*Own);
			if (bHasPictures)
			{
				Mods.PutOver(PicturesOf(*Changed, Number, Colours.Of(Number)));
			}
			if (bHasSounds)
			{
				PutSoundsOver(Mods, Number, *Changed);
			}
			Changed->Own = std::move(Own);
			return std::shared_ptr<const FAnimationSet>(Changed);
		});
		return Library;
	}

	TResult<FDataLibrary> LoadData(const FGameFolder& Folder)
	{
		TResult<FDataLibrary> Data = ReadData(Folder);
		if (Data && ChangesData(Folder.Mods()))
		{
			FScreenArt Art = FScreenArt::Read(Data.Value());
			Folder.Mods()->PutOver(PalettesOf(Art));
			Folder.Mods()->PutOver(PicturesOf(Art));
			Art.PutInto(Data.Value());
		}
		return Data;
	}

	TResult<FTileset> LoadTileset(const FGameFolder& Folder, std::string_view File)
	{
		const TResult<std::vector<uint8>> Bytes = Folder.Read(File);
		TResult<FTileset> Tileset = Bytes ? ReadTileset(Bytes.Value()) : TResult<FTileset>(Bytes.Error());
		if (Tileset && Folder.Mods() != nullptr)
		{
			const FColourSet Own = Tileset->Colours;
			Folder.Mods()->PutOver(PalettesOf(Tileset.Value(), File));
			if (Folder.Mods()->HasUnder("pictures/tilesets"))
			{
				Folder.Mods()->PutOver(PicturesOf(Tileset.Value(), File, Own));
			}
		}
		return Tileset;
	}

	TResult<FEpisodeFile> LoadEpisodeFile(const FGameFolder& Folder, std::string_view File)
	{
		const TResult<std::vector<uint8>> Bytes = Folder.Read(File);
		TResult<FEpisodeFile> Episode = Bytes ? ReadEpisodeFile(Bytes.Value()) : TResult<FEpisodeFile>(Bytes.Error());
		if (Episode && Folder.Mods() != nullptr && Folder.Mods()->HasUnder("pictures/episodes/" + Mods::SmallName(File)))
		{
			if (const TResult<FSetsColours> Colours = FSetsColours::Read(Folder))
			{
				Folder.Mods()->PutOver(PicturesOf(Episode.Value(), File, Colours->Of(AnimationSet::MenuPictures)));
			}
		}
		return Episode;
	}
}
