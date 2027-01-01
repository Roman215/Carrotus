#include "Jazz2/Formats/LevelFile.h"
#include "MenuPages.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 SeenLevels = 8;

		struct FOwnLevel
		{
			std::string File;
			/** As the disk has it, without its ending. */
			std::string Shown;
			std::string Name;
		};

		std::string ShownName(const FGameFolder& Folder, std::string_view File)
		{
			const std::u8string Name = Folder.Find(File).stem().u8string();
			return {Name.begin(), Name.end()};
		}

		/** It came with the game, but nothing in it leads there, and the original could not load it. */
		constexpr std::string_view ForgottenLevel = "arace2";

		/** Those that did not come with the game, and the forgotten one. */
		std::vector<FOwnLevel> ReadOwnLevels(const FGameFiles& Files)
		{
			const FGameFolder& Folder = Files.Folder;
			std::vector<FOwnLevel> Levels;
			for (const std::string& File : Folder.Names(".j2l"))
			{
				const std::string Key = LevelKey(File);
				if (Key != ForgottenLevel && std::ranges::any_of(Files.Tables.GameLevels, [&Key](const std::string& Level) { return LevelKey(Level) == Key; }))
				{
					continue;
				}
				const TResult<std::vector<uint8>> Bytes = Folder.Read(File);
				const TResult<FLevelHeading> Heading = Bytes ? ReadLevelHeading(Bytes.Value()) : TResult<FLevelHeading>(Bytes.Error());
				if (Heading && !Heading->bIsHidden)
				{
					Levels.push_back({File, ShownName(Folder, File), Heading->Name});
				}
			}
			return Levels;
		}

		void Draw(FMenus& Menus, const std::vector<FOwnLevel>& Levels, int32 Chosen, int32 First)
		{
			FMenuStage& Stage = Menus.Stage;
			const auto RowOf = [&](int32 Index) { return Stage.Height() / 4 + (Index - First) * (Stage.Height() / 12); };
			Stage.BeginPicture();
			Stage.BeginLetters();
			Stage.WriteHeader(Menus.Text(MenuText::SelectLevel));
			Stage.WriteHeadline(Menus.Text(MenuText::SelectLevel));
			if (Levels.empty())
			{
				Stage.Write(FTextPlace::Middle(0, Stage.Height() / 2), Menus.Text(MenuText::NoOwnLevels));
				Stage.EndLetters();
				Stage.EndPicture({LogoLamp, Stage.LampAt(Stage.Width() / 2, Stage.Height() / 2)});
				return;
			}
			for (int32 Index = First; Index < std::min(First + SeenLevels, static_cast<int32>(Levels.size())); ++Index)
			{
				const FOwnLevel& Level = Levels[static_cast<std::size_t>(Index)];
				const int32 Y = RowOf(Index);
				const bool bIsChosen = Index == Chosen;
				Stage.Write(FTextPlace::Middle(Stage.Width() / 32 - Stage.Width() / 2, Y), std::to_string(Index + 1));
				Stage.WriteLine(FTextPlace::Left(Stage.Width() / 14, Y), (bIsChosen ? "#" : "") + Level.Shown, bIsChosen);
				Stage.Write(FTextPlace::Left(Stage.Width() / 3, Y), Level.Name);
			}
			Stage.EndLetters();
			Stage.EndPicture({LogoLamp, Stage.LampAt(Stage.Width() / 8, RowOf(Chosen))});
		}
	}

	TScript<std::optional<std::string>> ChooseOwnLevel(FMenus& Menus)
	{
		const std::vector<FOwnLevel> Levels = ReadOwnLevels(Menus.Files);
		const int32 Last = std::max(static_cast<int32>(Levels.size()) - 1, 0);
		int32 Chosen = 0;
		int32 First = 0;
		Menus.Stage.BeginPage();
		while (true)
		{
			Draw(Menus, Levels, Chosen, First);
			co_await FNextStep{};
			const EMenuKey Key = Menus.TakeKey();
			switch (Key)
			{
			case EMenuKey::Enter:
				co_return Levels.empty() ? std::nullopt : std::optional(Levels[static_cast<std::size_t>(Chosen)].File);
			case EMenuKey::Escape:
				co_return std::nullopt;
			case EMenuKey::Home:
				Chosen = First = 0;
				break;
			case EMenuKey::End:
				Chosen = Last;
				First = std::max(Last + 1 - SeenLevels, 0);
				break;
			default:
				Chosen += Key == EMenuKey::Up ? -1 : Key == EMenuKey::Down ? 1 : Key == EMenuKey::PageUp ? -SeenLevels : Key == EMenuKey::PageDown ? SeenLevels : 0;
				break;
			}
			Chosen = std::clamp(Chosen, 0, Last);
			if (Chosen < First)
			{
				First = std::max(Chosen - SeenLevels + 1, 0);
			}
			else if (Chosen > First + SeenLevels - 1)
			{
				First = Chosen;
			}
		}
	}
}
