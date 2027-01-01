#include "Jazz2/Formats/LevelFile.h"
#include "Jazz2/Shell/EpisodeList.h"
#include "PicturesPage.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		struct FStage
		{
			FSeenLevel Seen;
			/** Its file and its name. */
			std::string EpisodeFile;
			std::string Episode;
			std::string Name;
		};

		/** The levels of one episode the player has seen, on the way through it; what lies beside the way comes last. */
		void AddEpisode(const FGameFiles& Files, const FEpisode& Episode, std::vector<FSeenLevel> Left, std::vector<FStage>& Stages)
		{
			constexpr int32 MostLevels = 30;
			const auto Add = [&](std::string_view Level)
			{
				const auto Found = std::ranges::find(Left, LevelKey(Level), &FSeenLevel::Level);
				if (Found != Left.end())
				{
					Stages.push_back({*Found, Episode.File, PlainName(Episode.Content.Name), PlainName(NameOfLevel(Files, Level))});
					Left.erase(Found);
				}
			};
			std::string Next = Episode.Content.FirstLevel;
			Add(BeginningOf(Next, 0));
			for (int32 Number = 0; Number < MostLevels && !Left.empty() && !Next.empty(); ++Number)
			{
				Add(Next);
				const TResult<std::vector<uint8>> Bytes = Files.Folder.Read(WithEnding(Next, ".j2l"));
				const TResult<FLevelFile> Level = Bytes ? ReadLevelFile(Bytes.Value()) : TResult<FLevelFile>(Bytes.Error());
				Add(Level ? Level->SecretLevel : std::string());
				Next = Level ? Level->NextLevel : std::string();
			}
			for (const FSeenLevel& Beside : std::vector(Left))
			{
				Add(Beside.Level);
			}
		}

		std::vector<FStage> ReadStages(const FMenus& Menus)
		{
			std::vector<FStage> Stages;
			for (const FEpisode& Episode : ReadEpisodes(Menus.Files, Menus.Kept))
			{
				std::vector<FSeenLevel> Seen = Menus.Kept.SeenLevels();
				std::erase_if(Seen, [&](const FSeenLevel& Level) { return Level.Episode != LevelKey(Episode.File) || !Menus.Files.Folder.Has(WithEnding(Level.Level, ".j2l")); });
				if (!Seen.empty())
				{
					AddEpisode(Menus.Files, Episode, std::move(Seen), Stages);
				}
			}
			return Stages;
		}
	}

	TScript<std::optional<FChosenEpisode>> ChooseStage(FMenus& Menus)
	{
		const std::vector<FStage> Stages = ReadStages(Menus);
		if (Stages.empty())
		{
			co_return std::nullopt;
		}
		const FSeenLevel& Latest = *Menus.Kept.LatestSeen();
		std::vector<std::optional<FColouredPicture>> Views;
		std::ranges::transform(Stages, std::back_inserter(Views), [&Menus](const FStage& Stage) { return Menus.Kept.ViewOf(Stage.Seen.Level); });
		std::vector<FPictureLine> Lines;
		std::size_t First = 0;
		for (std::size_t Index = 0; Index < Stages.size(); ++Index)
		{
			const FStage& Stage = Stages[Index];
			Lines.push_back({Stage.Name, Stage.Episode, Views[Index] ? &*Views[Index] : nullptr});
			First = Stage.Seen.Level == Latest.Level && Stage.Seen.Episode == Latest.Episode ? Index : First;
		}
		const std::optional<std::size_t> Place = co_await ChoosePicture(Menus, Menus.Text(MenuText::SelectLevel), std::move(Lines), First);
		if (!Place)
		{
			co_return std::nullopt;
		}
		const FStage& Chosen = Stages[*Place];
		co_return FChosenEpisode{.File = Chosen.EpisodeFile, .Level = Chosen.Seen.Level, .LeftLevel = Chosen.Seen.LeftLevel, .bIsStage = true};
	}
}
