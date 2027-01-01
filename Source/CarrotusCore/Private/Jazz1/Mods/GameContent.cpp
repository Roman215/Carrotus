#include "Jazz1/Mods/GameContent.h"

#include "HeardContent.h"
#include "Jazz1/Mods/GameArt.h"
#include "Library/GameLibrary.h"
#include "Mods/OtherSounds.h"
#include "Mods/PictureNames.h"
#include "SpriteNames.h"

#include <algorithm>
#include <array>
#include <iterator>
#include <set>

namespace Carrotus::Jazz1
{
	namespace
	{
		using FFolder = std::shared_ptr<const FGameFolder>;

		template <typename T>
		void Append(std::vector<T>& To, std::vector<T> More)
		{
			std::ranges::move(More, std::back_inserter(To));
		}

		/** "000-diamondus", for people to find it by. */
		std::string TitleOf(const FGameFolder& Folder, std::string_view Ending)
		{
			if (!IsWorld(Ending))
			{
				return std::string(Ending);
			}
			const std::optional<FPlanet> Planet = LoadPlanet(Folder, std::stoi(std::string(Ending)));
			return std::string(Ending) + (Planet && !Planet->Name.empty() ? "-" + Mods::SmallName(Planet->Name) : "");
		}

		/** Puts a world's title where its number stands, after the first part of a name. */
		template <typename TNamed>
		void Entitle(std::vector<TNamed>& Named, std::string_view Ending, const std::string& Title)
		{
			for (TNamed& Each : Named)
			{
				const std::size_t Start = Each.Name.find('/') + 1;
				Each.Name.replace(Start, Ending.size(), Title);
			}
		}

		Mods::FContent WorldOf(const FGameFolder& Folder, const std::string& Ending)
		{
			struct FRead
			{
				FBlocks Blocks;
				std::optional<FPlanet> Planet;
			};
			const auto Read = std::make_shared<FRead>();
			Mods::FContent Content;
			Content.Behind = Read;
			const TResult<FBlocks> Blocks = LoadBlocks(Folder, Ending);
			if (Blocks)
			{
				Read->Blocks = Blocks.Value();
				Append(Content.Pictures, PicturesOf(Read->Blocks, Ending, Read->Blocks.Colours));
				Append(Content.Palettes, PalettesOf(Read->Blocks, Ending));
			}
			if (IsWorld(Ending))
			{
				const int32 World = std::stoi(Ending);
				if (TResult<FSpriteSet> Set = LoadSprites(Folder, World))
				{
					const FColourSet Colours = Blocks ? Blocks->Colours : ColoursOfAllWorlds(Folder);
					Append(Content.Pictures, PicturesOfWorld(Set.Value(), World, Colours, Colours));
				}
				Read->Planet = LoadPlanet(Folder, World);
				if (Read->Planet)
				{
					Append(Content.Pictures, PicturesOf(*Read->Planet, World, Read->Planet->Colours));
					Append(Content.Palettes, PalettesOf(*Read->Planet, World));
				}
			}
			const std::string Title = TitleOf(Folder, Ending);
			Entitle(Content.Pictures, Ending, Title);
			Entitle(Content.Palettes, Ending, Title);
			return Content;
		}

		/** The game's own sprites, each from the first world that has it, and the letters; or of them only Jazz. */
		Mods::FContent SharedSprites(const FGameFolder& Folder, bool bOnlyJazz)
		{
			const FColourSet Colours = ColoursOfAllWorlds(Folder);
			Mods::FContent Content;
			std::set<std::string> Seen;
			for (const std::string& World : EndingsOf(Folder, "sprites."))
			{
				TResult<FSpriteSet> Set = LoadSprites(Folder, std::stoi(World));
				for (std::size_t Number = 0; Set && bOnlyJazz && Number < Set->Sprites.size(); ++Number)
				{
					if (!ShowsJazz(Number))
					{
						Set->Sprites[Number].Pixels.clear();
					}
				}
				for (Mods::FGamePicture& Picture : Set ? PicturesOfAll(Set.Value(), Colours, Colours) : FPictureList())
				{
					if (Seen.insert(Picture.Name).second)
					{
						Content.Pictures.push_back(std::move(Picture));
					}
				}
			}
			return Content;
		}

		Mods::FContent PanelAndMenus(const FGameFolder& Folder)
		{
			Mods::FContent Content;
			if (TResult<FPanelPictures> Panel = LoadPanelPictures(Folder))
			{
				const FColourSet Colours = ColoursOfAllWorlds(Folder);
				Content.Pictures = PicturesOf(Panel.Value(), Colours, Colours);
			}
			if (TResult<FMenuPictures> Read = LoadMenuPictures(Folder))
			{
				const auto Menu = std::make_shared<FMenuPictures>(std::move(Read.Value()));
				Content.Behind = Menu;
				Append(Content.Pictures, PicturesOf(*Menu, *Menu));
				Content.Palettes = PalettesOf(*Menu);
			}
			for (const std::string& File : Folder.Names(".0fn"))
			{
				if (TResult<FFont> Font = LoadFont(Folder, File))
				{
					Append(Content.Pictures, PicturesOf(Font.Value(), File));
				}
			}
			return Content;
		}

		Mods::FContent BonusStages(const FGameFolder& Folder)
		{
			Mods::FContent Content;
			std::set<std::string> Names;
			for (const std::string& Ending : EndingsOf(Folder, "bonusmap."))
			{
				const TResult<std::vector<uint8>> File = Folder.Read("bonusmap." + Ending);
				const TResult<FBonusMap> Map = File ? ReadBonusMap(File.Value()) : TResult<FBonusMap>(File.Error());
				if (Map)
				{
					Names.insert(Mods::SmallName(Map->Ground));
				}
			}
			const auto Grounds = std::make_shared<std::vector<FBonusGround>>();
			Content.Behind = Grounds;
			Grounds->reserve(Names.size());
			for (const std::string& Name : Names)
			{
				if (TResult<FBonusGround> Read = LoadBonusGround(Folder, Name))
				{
					FBonusGround& Ground = Grounds->emplace_back(std::move(Read.Value()));
					Append(Content.Pictures, PicturesOf(Ground, Name, Ground.Colours));
					Append(Content.Palettes, PalettesOf(Ground, Name));
				}
			}
			if (TResult<FBonusSprites> Sprites = LoadBonusSprites(Folder))
			{
				Append(Content.Pictures, PicturesOf(Sprites.Value(), ColoursOfBonusStages(Folder)));
			}
			return Content;
		}

		Mods::FContent SceneOf(const FGameFolder& Folder, const std::string& File)
		{
			Mods::FContent Content;
			if (TResult<FScene> Read = LoadScene(Folder, File))
			{
				const auto Scene = std::make_shared<FScene>(std::move(Read.Value()));
				Content.Behind = Scene;
				Content.Pictures = PicturesOf(*Scene, File, *Scene);
				Content.Palettes = PalettesOf(*Scene, File);
				FSceneWords Words(*Scene);
				if (const std::vector<Mods::FNamedWord> Named = Words.Named(); !Named.empty())
				{
					Content.Others.push_back(WordsFile("scenes/" + Mods::SmallName(File), Named));
				}
			}
			return Content;
		}
	}

	std::vector<Mods::FContentPart> ContentOf(const FInstalledEdition& Installed)
	{
		const FFolder Folder = std::make_shared<const FGameFolder>(Installed.Folder());
		std::vector<Mods::FContentPart> Parts;
		const auto Add = [&Parts](Mods::FContentPart Read) { Parts.push_back(Mods::OnlyToRead(std::move(Read))); };
		std::set<std::string> Endings;
		for (const std::string_view File : {"sprites.", "blocks."})
		{
			std::ranges::for_each(EndingsOf(*Folder, File), [&Endings](const std::string& Ending) { Endings.insert(Ending); });
		}
		for (const std::string& Ending : Endings)
		{
			Add([Folder, Ending] { return WorldOf(*Folder, Ending); });
		}
		Add([Folder] { return SharedSprites(*Folder, false); });
		Add([Folder] { return PanelAndMenus(*Folder); });
		Add([Folder] { return BonusStages(*Folder); });
		Add([Folder] { return SoundContent(*Folder); });
		Add([Folder] { return SongContent(*Folder); });
		Add([Folder, Program = Installed.Program.filename().string()] { return ProgramWords(*Folder, Program); });
		Add([Folder] { return PlanetWords(*Folder); });
		for (const std::string& File : Folder->Names(".0sc"))
		{
			Add([Folder, File] { return SceneOf(*Folder, File); });
		}
		return Parts;
	}

	std::vector<Mods::FContentPart> CharacterContent(const FInstalledEdition& Installed)
	{
		const FFolder Folder = std::make_shared<const FGameFolder>(Installed.Folder());
		return {Mods::OnlyToRead([Folder] { return SharedSprites(*Folder, true); }),
			Mods::OnlyToRead([Folder] {
				Mods::FContent Content = PanelAndMenus(*Folder);
				std::erase_if(Content.Pictures, [](const Mods::FGamePicture& Each) { return Each.Name != "panel/panel" && Each.Name != "menu/difficulties"; });
				Content.Palettes.clear();
				return Content;
			}),
			Mods::OnlyToRead([Folder] {
				Mods::FContent Content;
				if (TResult<FBonusSprites> Sprites = LoadBonusSprites(*Folder))
				{
					Sprites->Sprites.resize(std::min(Sprites->Sprites.size(), StagePicturesOfJazz));
					Content.Pictures = PicturesOf(Sprites.Value(), ColoursOfBonusStages(*Folder));
				}
				return Content;
			}),
			[Folder] {
				constexpr std::array<std::string_view, 6> Voice{"JUMPA11", "OW", "WAIT_12", "UPLOOP11", "YUM1", "YEAHOO"};
				const auto IsHis = [&Voice](const Mods::FContentFile& File) {
					return std::ranges::any_of(Voice, [&File](std::string_view Name) { return File.Path == Mods::SoundPath(Mods::SoundFileName(Name)); });
				};
				Mods::FContent Content = SoundContent(*Folder);
				std::erase_if(Content.Others, [&IsHis](const Mods::FContentFile& File) { return !IsHis(File); });
				return Content;
			}};
	}
}
