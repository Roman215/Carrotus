#include "LinesPage.h"
#include "SettingPages.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** Where the player is: on one of the two lines, or in the list between them. */
		struct FLanguageCursor
		{
			bool bOnDone = false;
			bool bInList = false;
			int32 Language = 0;
		};

		void Draw(FMenus& Menus, const std::vector<FGameFiles::FSpoken>& Languages, const FLanguageCursor& Cursor)
		{
			FMenuStage& Stage = Menus.Stage;
			const auto LineY = [&Stage](bool bDone) { return Stage.Height() / 4 + (bDone ? Stage.Height() * 10 / 16 : 0); };
			const auto RowOf = [&Stage](int32 Language) { return Stage.Height() / 3 + Language * (Stage.Height() / 16); };
			Stage.BeginPicture();
			Stage.BeginLetters();
			Stage.WriteHeader(Menus.Text(Cursor.bInList || Cursor.bOnDone ? MenuText::SelectLanguage : MenuText::EnterToChange));
			for (const bool bDone : {false, true})
			{
				Stage.WriteLine(FTextPlace::Left(Stage.NamesX(), LineY(bDone)), Menus.Text(bDone ? MenuText::Done : MenuText::InstalledLanguages),
					bDone == Cursor.bOnDone, FMenuStage::Gentle);
			}
			for (int32 Index = 0; Index < static_cast<int32>(Languages.size()); ++Index)
			{
				const FGameFiles::FSpoken& Each = Languages[static_cast<std::size_t>(Index)];
				const FTextPlace Place = FTextPlace::Left(Stage.Width() / 3, RowOf(Index));
				if (Index == Cursor.Language)
				{
					Stage.WriteChosen(Place, Each.Name, FMenuStage::Gentle);
				}
				else
				{
					Stage.WriteGrey(Place, Each.Name);
				}
			}
			Stage.EndLetters();
			Stage.EndPicture({LogoLamp, Cursor.bInList ? Stage.LampAt(Stage.Width() * 2 / 5, RowOf(Cursor.Language)) : Stage.LampAt(Stage.Width() / 4, LineY(Cursor.bOnDone))});
		}
	}

	TScript<> RunLanguages(FMenus& Menus)
	{
		const std::vector<FGameFiles::FSpoken> Languages = Menus.Files.Languages();
		const auto Spoken = [&]
		{
			const auto Found = std::ranges::find(Languages, Menus.Files.Language, &FGameFiles::FSpoken::File);
			return Found == Languages.end() ? 0 : static_cast<int32>(Found - Languages.begin());
		};
		FLanguageCursor Cursor{.Language = Spoken()};
		Menus.Stage.BeginPage();
		while (true)
		{
			Draw(Menus, Languages, Cursor);
			co_await FNextStep{};
			const EMenuKey Key = Menus.TakeKey();
			if (Cursor.bInList)
			{
				Cursor.Language = LineAfter(Key, Cursor.Language, static_cast<int32>(Languages.size()));
				if (Key == EMenuKey::Enter)
				{
					const std::string& File = Languages[static_cast<std::size_t>(Cursor.Language)].File;
					if (!Menus.Files.Speak(File))
					{
						ChangeSettings(Menus, [&File](FPlayerSettings& Settings) { Settings.SecondGame.Language = File; });
					}
				}
				if (Key == EMenuKey::Enter || Key == EMenuKey::Escape)
				{
					Cursor = {.bOnDone = true, .Language = Spoken()};
				}
				continue;
			}
			if (Key == EMenuKey::Escape || (Key == EMenuKey::Enter && Cursor.bOnDone))
			{
				co_return;
			}
			Cursor.bInList = Key == EMenuKey::Enter && !Languages.empty();
			Cursor.bOnDone = Key == EMenuKey::Up || Key == EMenuKey::Down ? !Cursor.bOnDone : Cursor.bOnDone;
		}
	}
}
