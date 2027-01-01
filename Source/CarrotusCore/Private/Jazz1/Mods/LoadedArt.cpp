#include "Jazz1/Mods/GameArt.h"

#include "HeardContent.h"
#include "Library/GameFolder.h"
#include "Mods/ModFiles.h"
#include "Mods/PictureNames.h"

#include <array>

namespace Carrotus::Jazz1
{
	namespace
	{
		template <typename TRead, typename TReader>
		TResult<TRead> ReadFile(const FGameFolder& Folder, std::string_view Name, TReader Reader)
		{
			TResult<std::vector<uint8>> Bytes = Folder.Read(Name);
			if (!Bytes)
			{
				return Bytes.Error();
			}
			TResult<TRead> Read = Reader(std::move(Bytes.Value()));
			return Read ? std::move(Read) : TResult<TRead>(MakeError(std::string(Name) + ": " + Read.Error().Message));
		}

		/** Every world has the colours of the game's own sprites, letters and panel at the same numbers, all but the shade: the first there is will do. */
		std::string CommonWorld(const FGameFolder& Folder)
		{
			const std::vector<std::string> Worlds = EndingsOf(Folder, "blocks.");
			return Worlds.empty() ? std::string() : Worlds.front();
		}

		/** The colours of a file of blocks as the game has them, and as they are now. */
		struct FTwoColours
		{
			FColourSet Own;
			FColourSet Now;
		};

		FTwoColours ColoursOfBlocks(const FGameFolder& Folder, std::string_view Ending)
		{
			TResult<FBlocks> Blocks = ReadFile<FBlocks>(Folder, "BLOCKS." + std::string(Ending), ReadBlocks);
			if (!Blocks)
			{
				return {};
			}
			const FColourSet Own = Blocks->Colours;
			Folder.Mods()->PutOver(PalettesOf(Blocks.Value(), Ending));
			return {Own, Blocks->Colours};
		}
	}

	FColourSet ColoursOfAllWorlds(const FGameFolder& Folder)
	{
		const TResult<FBlocks> Blocks = ReadFile<FBlocks>(Folder, "BLOCKS." + CommonWorld(Folder), ReadBlocks);
		return Blocks ? Blocks->Colours : FColourSet{};
	}

	FColourSet ColoursOfBonusStages(const FGameFolder& Folder)
	{
		const TResult<FBonusMap> First = ReadFile<FBonusMap>(Folder, "BONUSMAP.000", ReadBonusMap);
		const TResult<FBonusGround> Ground = First ? ReadFile<FBonusGround>(Folder, First->Ground + ".000", ReadBonusGround) : TResult<FBonusGround>(First.Error());
		return Ground ? Ground->Colours : FColourSet{};
	}

	std::string BlocksOf(const FLevel& Level, int32 World)
	{
		constexpr std::string_view WorldsOwn = "999";
		return Level.BlocksEnding == WorldsOwn ? WorldNumber(World) : Level.BlocksEnding;
	}

	TResult<FBlocks> LoadBlocks(const FGameFolder& Folder, std::string_view Ending)
	{
		TResult<FBlocks> Blocks = ReadFile<FBlocks>(Folder, "BLOCKS." + std::string(Ending), ReadBlocks);
		if (Blocks && Folder.Mods() != nullptr)
		{
			const FColourSet Own = Blocks->Colours;
			Folder.Mods()->PutOver(PalettesOf(Blocks.Value(), Ending));
			Folder.Mods()->PutOver(PicturesOf(Blocks.Value(), Ending, Own));
		}
		return Blocks;
	}

	TResult<FSpriteSet> LoadSprites(const FGameFolder& Folder, int32 World)
	{
		const std::array<std::string, 3> Names{"MAINCHAR.000", "FONTS.000", "SPRITES." + WorldNumber(World)};
		std::array<std::vector<uint8>, Names.size()> Files;
		for (std::size_t Index = 0; Index < Names.size(); ++Index)
		{
			TResult<std::vector<uint8>> File = Folder.Read(Names[Index]);
			if (!File)
			{
				return File.Error();
			}
			Files[Index] = std::move(File.Value());
		}
		TResult<FSpriteSet> Set = ReadSprites(Files[0], Files[1], Files[2]);
		const Mods::FModFiles* const Mods = Folder.Mods();
		if (!Set || Mods == nullptr || !Mods->HasUnder("pictures/sprites"))
		{
			return Set;
		}
		if (const std::string Ending = WorldNumber(World); Mods->HasUnder("pictures/sprites/" + Ending))
		{
			const FTwoColours Colours = ColoursOfBlocks(Folder, Ending);
			Mods->PutOver(PicturesOfWorld(Set.Value(), World, Colours.Now, Colours.Own));
		}
		const FTwoColours Common = ColoursOfBlocks(Folder, CommonWorld(Folder));
		Mods->PutOver(PicturesOfAll(Set.Value(), Common.Now, Common.Own));
		return Set;
	}

	TResult<FPanelPictures> LoadPanelPictures(const FGameFolder& Folder)
	{
		TResult<FPanelPictures> Panel = ReadFile<FPanelPictures>(Folder, "PANEL.000", ReadPanelPictures);
		if (Panel && Folder.Mods() != nullptr && Folder.Mods()->HasUnder("pictures/panel"))
		{
			const FTwoColours Colours = ColoursOfBlocks(Folder, CommonWorld(Folder));
			Folder.Mods()->PutOver(PicturesOf(Panel.Value(), Colours.Now, Colours.Own));
		}
		return Panel;
	}

	TResult<FMenuPictures> LoadMenuPictures(const FGameFolder& Folder)
	{
		TResult<FMenuPictures> Menu = ReadFile<FMenuPictures>(Folder, "MENU.000", ReadMenuPictures);
		if (Menu && Folder.Mods() != nullptr)
		{
			const FMenuPictures Own = Menu.Value();
			Folder.Mods()->PutOver(PalettesOf(Menu.Value()));
			Folder.Mods()->PutOver(PicturesOf(Menu.Value(), Own));
		}
		return Menu;
	}

	TResult<FFont> LoadFont(const FGameFolder& Folder, std::string_view File)
	{
		TResult<FFont> Font = ReadFile<FFont>(Folder, File, ReadFont);
		if (Font && Folder.Mods() != nullptr)
		{
			Folder.Mods()->PutOver(PicturesOf(Font.Value(), File));
		}
		return Font;
	}

	std::optional<FPlanet> LoadPlanet(const FGameFolder& Folder, int32 World)
	{
		TResult<FPlanet> Planet = ReadFile<FPlanet>(Folder, PlanetFile(World), ReadPlanet);
		if (Planet && Folder.Mods() != nullptr)
		{
			const FColourSet Own = Planet->Colours;
			Folder.Mods()->PutOver(PalettesOf(Planet.Value(), World));
			Folder.Mods()->PutOver(PicturesOf(Planet.Value(), World, Own));
			Mods::PutOver(*Folder.Mods(), "planets", std::array{Mods::FNamedWord{WorldNumber(World), &Planet->Name}});
		}
		return Planet ? std::optional(std::move(Planet.Value())) : std::nullopt;
	}

	TResult<FBonusGround> LoadBonusGround(const FGameFolder& Folder, std::string_view Name)
	{
		TResult<FBonusGround> Ground = ReadFile<FBonusGround>(Folder, std::string(Name) + ".000", ReadBonusGround);
		if (Ground && Folder.Mods() != nullptr)
		{
			const FColourSet Own = Ground->Colours;
			Folder.Mods()->PutOver(PalettesOf(Ground.Value(), Name));
			Folder.Mods()->PutOver(PicturesOf(Ground.Value(), Name, Own));
		}
		return Ground;
	}

	TResult<FBonusSprites> LoadBonusSprites(const FGameFolder& Folder)
	{
		TResult<FBonusSprites> Sprites = ReadFile<FBonusSprites>(Folder, "BONUS.000", ReadBonusSprites);
		if (Sprites && Folder.Mods() != nullptr && Folder.Mods()->HasUnder("pictures/bonus/sprites"))
		{
			Folder.Mods()->PutOver(PicturesOf(Sprites.Value(), ColoursOfBonusStages(Folder)));
		}
		return Sprites;
	}

	TResult<FScene> LoadScene(const FGameFolder& Folder, std::string_view File)
	{
		TResult<FScene> Scene = ReadFile<FScene>(Folder, File, ReadScene);
		if (Scene && Folder.Mods() != nullptr)
		{
			const FScene Own = Scene.Value();
			Folder.Mods()->PutOver(PalettesOf(Scene.Value(), File));
			Folder.Mods()->PutOver(PicturesOf(Scene.Value(), File, Own));
			if (Folder.Mods()->HasUnder("words/scenes"))
			{
				FSceneWords Words(Scene.Value());
				Mods::PutOver(*Folder.Mods(), "scenes/" + Mods::SmallName(File), Words.Named());
				Words.PutInto(Scene.Value());
			}
		}
		return Scene;
	}
}
