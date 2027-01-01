#include "Guests/OtherEpisodes.h"

#include "Episodes/EpisodeWays.h"
#include "Episodes/LevelBuild.h"
#include "Jazz1/Menus/MenuArt.h"
#include "Jazz1/Menus/PlanetPicture.h"
#include "Jazz1/Picture/Shades.h"
#include "Jazz2/Shell/EpisodeList.h"
#include "Jazz2/Shell/PlaceInGame.h"
#include "Library/GameFolder.h"
#include "SecondGameFiles.h"

#include <algorithm>

namespace Carrotus
{
	namespace
	{
		/** The first game's names are all in capitals. */
		std::string InSmallLetters(std::string Name)
		{
			bool bBeginsWord = true;
			for (char& Letter : Name)
			{
				const bool bIsCapital = Letter >= 'A' && Letter <= 'Z';
				Letter = bIsCapital && !bBeginsWord ? static_cast<char>(Letter + 'a' - 'A') : Letter;
				bBeginsWord = Letter == ' ';
			}
			return Name;
		}

		void AddFirstGames(const FInstalledEdition& Installed, std::vector<FOtherEpisode>& Episodes)
		{
			const FGameFolder Folder = Installed.Files();
			const TResult<std::vector<uint8>> Program = Folder.Read(Installed.Program.filename().string());
			TResult<Jazz1::FMenuArt> Read = Program ? Jazz1::LoadMenuArt(Folder, Program.Value()) : TResult<Jazz1::FMenuArt>(Program.Error());
			if (!Read)
			{
				return;
			}
			Jazz1::FMenuArt& Art = Read.Value();
			const FColourSet Colours = Jazz1::InFullShades(Art.Pictures.EpisodeColours);
			for (std::size_t Number = 0; Number < Art.Episodes.size(); ++Number)
			{
				if (Art.Episodes[Number].bIsThere)
				{
					Episodes.push_back({Installed.Edition, std::to_string(Number), InSmallLetters(Art.Words.Episodes[Number]),
						{Jazz1::FMenuPictures::EpisodeWidth, Jazz1::FMenuPictures::EpisodeHeight, std::move(Art.Pictures.Episodes[Number]), Colours}});
				}
			}
		}

		void AddSecondGames(const FInstalledEdition& Installed, const IShellHost& Host, std::vector<FOtherEpisode>& Episodes)
		{
			const FGameFolder Folder = Installed.Files();
			const TResult<FColourSet> Colours = Guests::ReadMenuColours(Folder);
			if (!Colours)
			{
				return;
			}
			const Jazz2::FFinishedEpisodes Finished = Jazz2::ReadFinishedEpisodes(Host.KeptBy(Installed.Edition, Jazz2::FKeptFiles::EpisodesFile));
			std::vector<Jazz2::FEpisode> Own = Jazz2::ReadEpisodes(Folder, Installed.Edition == EEdition::ChristmasChronicles, Finished);
			for (std::size_t Index = 0; Index < Own.size(); ++Index)
			{
				Jazz2::FEpisodeFile& Content = Own[Index].Content;
				if (!Own[Index].bIsHome)
				{
					const bool bIsLocked = !Jazz2::IsOpen(Own, Index);
					Episodes.push_back({Installed.Edition, Own[Index].File, Jazz2::PlainName(Content.Name),
						{Content.Picture.Width, Content.Picture.Height, std::move(Content.Picture.Pixels), Colours.Value()}, bIsLocked});
				}
			}
		}
	}

	namespace
	{
		/** One of the first game's stands for itself by its planet. */
		std::optional<FColouredPicture> PlanetOf(const FInstalledEdition& Installed, std::string_view Level)
		{
			const std::optional<Episodes::FFirstPlace> Place = Episodes::FirstPlaceOf(Level);
			const std::optional<Jazz1::FPlanet> Planet = Place ? Jazz1::LoadPlanet(Installed.Files(), Place->World) : std::nullopt;
			return Planet ? std::optional(Jazz1::PictureOf(*Planet)) : std::nullopt;
		}

		/** One of the second's by the episode it is of. */
		std::optional<FColouredPicture> EpisodeOf(const FInstalledEdition& Installed, std::string_view Level)
		{
			const FGameFolder Folder = Installed.Files();
			const TResult<FColourSet> Colours = Guests::ReadMenuColours(Folder);
			std::vector<Jazz2::FEpisode> All = Jazz2::ReadEpisodes(Folder, Installed.Edition == EEdition::ChristmasChronicles, {});
			const auto Found = std::ranges::find_if(All, [&](const Jazz2::FEpisode& Episode) { return !Episode.bIsHome && Jazz2::LevelsUntil(Folder, Episode.Content.FirstLevel, Level) != 0; });
			if (!Colours || All.empty())
			{
				return std::nullopt;
			}
			Jazz2::FEpisodePicture& Picture = (Found != All.end() ? *Found : All.front()).Content.Picture;
			return FColouredPicture{Picture.Width, Picture.Height, std::move(Picture.Pixels), Colours.Value()};
		}

		FColouredPicture PictureOf(const IShellHost& Host, const Episodes::FOwnEpisode& Episode)
		{
			constexpr int32 Width = Jazz1::FMenuPictures::EpisodeWidth;
			constexpr int32 Height = Jazz1::FMenuPictures::EpisodeHeight;
			const std::optional<Episodes::FGameLevel> Where = Episode.PlanetOf(0);
			const std::optional<FInstalledEdition> Installed = Where ? Host.Installed(Where->Edition) : std::nullopt;
			std::optional<FColouredPicture> Picture = !Installed ? std::nullopt
				: EditionOf(Where->Edition).Game == EGame::Jazz1 ? PlanetOf(*Installed, Where->File)
																 : EpisodeOf(*Installed, Where->File);
			return Picture ? std::move(*Picture) : FColouredPicture{Width, Height, std::vector<uint8>(static_cast<std::size_t>(Width * Height)), {}};
		}
	}

	std::vector<FOtherEpisode> ReadMoreEpisodes(const IShellHost& Host, EGame Menus)
	{
		std::vector<FOtherEpisode> More;
		for (const Episodes::FOwnEpisode& Episode : Episodes::FindEpisodes(Host.PlayersFolder(), Host.Settings().ModOptions))
		{
			const std::optional<EEdition> From = Episode.Game == Menus ? Episode.BuiltFrom() : std::nullopt;
			if (From && Host.Installed(*From))
			{
				More.push_back({*From, Episodes::NameOf(Episode), Episode.Name, PictureOf(Host, Episode), false, Episode.Author});
			}
		}
		return More;
	}

	std::vector<FOtherEpisode> ReadOtherEpisodes(const IShellHost& Host)
	{
		std::vector<FOtherEpisode> Episodes;
		for (const EEdition Edition : Host.OtherGames())
		{
			const std::optional<FInstalledEdition> Installed = Host.Installed(Edition);
			if (Installed && EditionOf(Edition).Game == EGame::Jazz1)
			{
				AddFirstGames(*Installed, Episodes);
			}
			else if (Installed)
			{
				AddSecondGames(*Installed, Host, Episodes);
			}
		}
		return Episodes;
	}
}
