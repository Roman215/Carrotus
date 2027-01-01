#include "Jazz2/Mods/GameContent.h"

#include "Jazz2/Formats/ProgramTables.h"
#include "Jazz2/Mods/GameArt.h"
#include "Jazz2/Mods/GameSounds.h"
#include "Jazz2/Mods/Look.h"
#include "Jazz2/Mods/ScreenArt.h"
#include "Jazz2/Play/PlayWorld.h"
#include "Jazz2/Play/PlayerState.h"
#include "Library/GameLibrary.h"
#include "Mods/ModFiles.h"
#include "Mods/PictureNames.h"
#include "Mods/OtherSounds.h"

#include <algorithm>
#include <array>
#include <mutex>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** What all parts read from. The library keeps what it unpacks, and is asked by one at a time. */
		struct FSource
		{
			FGameFolder Folder;
			FProgramTables Tables;
			FAnimationLibrary Animations;
			FSetsColours Colours;
			std::mutex Lock;

			FSource(FGameFolder InFolder, FProgramTables InTables, FAnimationLibrary InAnimations, const FSetsColours& InColours)
				: Folder(std::move(InFolder)), Tables(std::move(InTables)), Animations(std::move(InAnimations)), Colours(InColours)
			{
			}

			std::shared_ptr<const FAnimationSet> SetOf(int32 Number)
			{
				const std::scoped_lock Locked(Lock);
				const TResult<std::shared_ptr<const FAnimationSet>> Set = Animations.ReadSet(Number);
				return Set ? Set.Value() : nullptr;
			}
		};

		std::shared_ptr<FSource> OpenSource(const FInstalledEdition& Installed)
		{
			const FGameFolder Folder(Installed.Folder());
			const TResult<std::vector<uint8>> Program = Folder.Read(Installed.Program.filename().string());
			const TResult<FProgramTables> Tables = Program ? ReadProgramTables(Program.Value()) : TResult<FProgramTables>(Program.Error());
			TResult<FAnimationLibrary> Animations = LoadAnimations(Folder);
			const TResult<FSetsColours> Colours = FSetsColours::Read(Folder);
			return Tables && Animations && Colours ? std::make_shared<FSource>(Folder, Tables.Value(), std::move(Animations.Value()), Colours.Value()) : nullptr;
		}

		Sound::FWave WaveOf(const FSample& Sample)
		{
			Sound::FWave Wave;
			Wave.Rate = Sample.Rate;
			Wave.Values = Sample.Values;
			if (Sample.bLoops)
			{
				Wave.Loop = {Sample.LoopStart, Sample.LoopEnd};
			}
			return Wave;
		}

		/** A set's pictures and sounds. */
		Mods::FContent SetContent(FSource& Source, int32 Number)
		{
			Mods::FContent Content;
			const std::shared_ptr<const FAnimationSet> Own = Source.SetOf(Number);
			if (Own == nullptr)
			{
				return Content;
			}
			FAnimationSet Set = *Own;
			Content.Pictures = PicturesOf(Set, Number, Source.Colours.Of(Number));
			for (std::size_t Index = 0; Index < Set.Samples.size(); ++Index)
			{
				if (const FSample& Sample = Set.Samples[Index]; !Sample.Values.empty() && Sample.Rate != 0)
				{
					Content.Others.push_back({Mods::SoundPath(NameOfSound(Number, Index)), Sound::WriteWave(WaveOf(Sample))});
				}
			}
			return Content;
		}

		/** Some of a set's pictures alone. */
		Mods::FContent PicturesAlone(FSource& Source, int32 Number, std::span<const int32> Only)
		{
			Mods::FContent Content;
			if (const std::shared_ptr<const FAnimationSet> Own = Source.SetOf(Number))
			{
				FAnimationSet Set = *Own;
				Content.Pictures = PicturesOf(Set, Number, Source.Colours.Of(Number), Only);
			}
			return Content;
		}

		Mods::FContent TilesetContent(const FSource& Source, const std::string& File)
		{
			Mods::FContent Content;
			if (TResult<FTileset> Read = LoadTileset(Source.Folder, File))
			{
				const auto Tileset = std::make_shared<FTileset>(std::move(Read.Value()));
				Content.Behind = Tileset;
				Content.Pictures = PicturesOf(*Tileset, File, Tileset->Colours);
				Content.Palettes = PalettesOf(*Tileset, File);
			}
			return Content;
		}

		Mods::FContent EpisodeContent(const FSource& Source, const std::string& File)
		{
			Mods::FContent Content;
			if (TResult<FEpisodeFile> Episode = LoadEpisodeFile(Source.Folder, File))
			{
				Content.Pictures = PicturesOf(Episode.Value(), File, Source.Colours.Of(AnimationSet::MenuPictures));
			}
			return Content;
		}

		/** Of the titles only the one that this edition shows. */
		Mods::FContent ScreenContent(const FSource& Source)
		{
			Mods::FContent Content;
			if (const TResult<FDataLibrary> Data = LoadData(Source.Folder))
			{
				const auto Art = std::make_shared<FScreenArt>(FScreenArt::Read(Data.Value()));
				std::erase_if(Art->Screens, [&Source](const FScreenArt::FScreen& Screen) {
					return Screen.Name.starts_with("title") && Mods::SmallName(Screen.Entry.substr(Screen.Entry.find('.') + 1)) != Mods::SmallName(Source.Tables.TitlePicture.substr(Source.Tables.TitlePicture.find('.') + 1));
				});
				Content.Behind = Art;
				Content.Pictures = PicturesOf(*Art);
				Content.Palettes = PalettesOf(*Art);
			}
			return Content;
		}

		Mods::FContent SongContent(const FSource& Source, const std::string& File)
		{
			const TResult<std::vector<uint8>> Bytes = Source.Folder.Read(File);
			Mods::FContent Content;
			if (Bytes)
			{
				Content.Others.push_back({std::string(Mods::Folder::Music) + "/" + File, Bytes.Value()});
			}
			return Content;
		}

		Mods::FContent WordContent(const FSource& Source, const std::string& File)
		{
			constexpr std::string_view Heading = "# What the game says, a line for each text. Lines that are left out stay as they are.\n";
			const std::string Language = Mods::SmallName(File);
			Mods::FContent Content;
			if (TResult<FLanguageFile> Words = LoadLanguage(Source.Folder, Language))
			{
				Content.Others.push_back({std::string(Mods::Folder::Words) + "/" + Language + ".txt", Mods::WriteWords(Heading, WordsOf(Words.Value()))});
			}
			return Content;
		}
	}

	std::vector<Mods::FContentPart> ContentOf(const FInstalledEdition& Installed)
	{
		std::vector<Mods::FContentPart> Parts;
		const std::shared_ptr<FSource> Source = OpenSource(Installed);
		if (Source == nullptr)
		{
			return Parts;
		}
		const FGameFolder& Folder = Source->Folder;
		const auto Add = [&Parts](Mods::FContentPart Read) { Parts.push_back(Mods::OnlyToRead(std::move(Read))); };
		for (int32 Number = 0; Number < Source->Animations.SetCount(); ++Number)
		{
			Add([Source, Number] { return SetContent(*Source, Number); });
		}
		for (const std::string& File : Folder.Names(".j2t"))
		{
			Add([Source, File] { return TilesetContent(*Source, File); });
		}
		for (const std::string& File : Folder.Names(".j2e"))
		{
			Add([Source, File] { return EpisodeContent(*Source, File); });
		}
		Add([Source] { return ScreenContent(*Source); });
		for (const std::string_view Ending : {".j2b", ".it", ".s3m", ".mod", ".xm", ".mtm", ".669", ".stm", ".ptm", ".far", ".ult"})
		{
			for (const std::string& File : Folder.Names(Ending))
			{
				Add([Source, File] { return SongContent(*Source, File); });
			}
		}
		for (const std::string& File : Folder.Names(".j2s"))
		{
			Add([Source, File] { return WordContent(*Source, File); });
		}
		return Parts;
	}

	std::vector<Mods::FContentPart> CharacterContent(const FInstalledEdition& Installed, int32 Character)
	{
		std::vector<Mods::FContentPart> Parts;
		const std::shared_ptr<FSource> Source = OpenSource(Installed);
		if (Source == nullptr)
		{
			return Parts;
		}
		for (const int32 Number : SetsOf(Character))
		{
			Parts.push_back(Mods::OnlyToRead([Source, Number] {
				Mods::FContent Content = SetContent(*Source, Number);
				// Lori's was made out of Jazz's: these two still show him, and are never seen.
				constexpr std::array<std::size_t, 2> Forgotten{0x3e, 0x3f};
				std::erase_if(Content.Pictures, [&](const Mods::FGamePicture& Each) {
					return Number == AnimationSet::Lori && std::ranges::any_of(Forgotten, [&](std::size_t Animation) { return Each.Name == NameOfPicture(Number, Animation); });
				});
				return Content;
			}));
		}
		Parts.push_back(Mods::OnlyToRead([Source, Character] { return PicturesAlone(*Source, AnimationSet::Explosions, std::array{FaceOf(Character)}); }));
		if (const std::optional<FMenuPictures> Its = MenuPicturesOf(Character))
		{
			Parts.push_back(Mods::OnlyToRead([Source, Its = *Its] { return PicturesAlone(*Source, AnimationSet::MenuPictures, std::array{Its.Turning, Its.Name, Its.Difficulties}); }));
		}
		return Parts;
	}
}
