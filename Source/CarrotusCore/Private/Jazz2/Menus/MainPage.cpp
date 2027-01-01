#include "MenuPages.h"
#include "PageMark.h"

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr std::array<int32, 5> Texts{MenuText::NewGame, MenuText::LoadGame, MenuText::HighScores, MenuText::Options, MenuText::Quit};

		/** The program's version, and what else it has to say of itself. */
		void WriteCorners(const FMenuStage& Stage, uint32 Key, uint32 HeadlineKey, const FProgramTables& Tables)
		{
			constexpr int32 AnglePerTick = 8;
			constexpr int32 AboveEdge = 6;
			constexpr int32 HeadlineY = 14;
			const FDrawContext& Screen = Stage.OnScreen();
			const int32 Angle = Stage.Clock.Ticks() * AnglePerTick;
			FLetters(Screen, EFont::MenuSmall, Key).WriteCircling(FTextPlace::Left(0, Screen.Window.Height - AboveEdge), Angle, FMenuStage::Gentle, Tables.Version);
			FLetters(Screen, EFont::MenuSmall, HeadlineKey).WriteCircling(FTextPlace::Right(0, HeadlineY), Angle, FMenuStage::Gentle, Tables.Headline);
		}

		void Draw(FMenus& Menus, int32 Chosen)
		{
			FMenuStage& Stage = Menus.Stage;
			const auto PlaceOf = [&Stage](int32 Line) { return FTextPlace::Middle(0, Stage.Height() * 60 / 200 + Line * (Stage.Height() * 22 / 200)); };
			Stage.BeginPicture();
			Stage.BeginLetters();
			Stage.WriteHeader(Menus.Text(MenuText::MainMenu));
			for (int32 Line = 0; Line < static_cast<int32>(Texts.size()); ++Line)
			{
				Stage.WriteLine(PlaceOf(Line), Menus.Text(Texts[static_cast<std::size_t>(Line)]), Line == Chosen);
			}
			// Letters that change places do so among those of the lines.
			const bool bStandsStill = Stage.Way() == FFlyingLetters::EWay::Swapped;
			const uint32 Key = Stage.NextKey();
			const uint32 HeadlineKey = Stage.NextKey();
			const FMenuLamp OnLine = Stage.LampAt(Stage.Width() / 2, PlaceOf(Chosen).Y);
			std::optional<FMenuLamp> OnMark;
			const auto WriteOthers = [&]
			{
				constexpr int32 HeadlineRows = 24;
				WriteCorners(Stage, Key, HeadlineKey, Menus.Files.Tables);
				if (FUpdateCheck* const Updates = Menus.Host.Updates())
				{
					OnMark = PutPortMark(Menus, *Updates, Stage.NextKey(), Menus.Files.Tables.Headline.empty() ? 4 : HeadlineRows);
				}
			};
			if (!bStandsStill)
			{
				WriteOthers();
			}
			Stage.EndLetters();
			if (bStandsStill)
			{
				WriteOthers();
			}
			OnMark ? Stage.EndPicture({LogoLamp, *OnMark, OnLine}) : Stage.EndPicture({LogoLamp, OnLine});
		}
	}

	TScript<EMainChoice> RunMainPage(FMenus& Menus, int32& Line, bool bMayBeLeftAlone)
	{
		constexpr int32 LeftAloneAfter = 20 * FMenuClock::TicksPerSecond;
		Menus.Stage.ResetLight();
		Menus.Stage.BeginPage();
		Menus.Keys.Forget();
		int32 LastTouched = Menus.Stage.Clock.Ticks();
		while (true)
		{
			// This page alone looks at the keys before it is drawn, and so is seen once more after the choice.
			const EMenuKey Key = Menus.TakeKey();
			const int32 Now = Menus.Stage.Clock.Ticks();
			Line = Key == EMenuKey::Escape ? static_cast<int32>(EMainChoice::Quit) : LineAfter(Key, Line, static_cast<int32>(Texts.size()));
			LastTouched = Key == EMenuKey::None ? LastTouched : Now;
			Draw(Menus, Line);
			co_await FNextStep{};
			if (Key == EMenuKey::Enter)
			{
				co_return static_cast<EMainChoice>(Line);
			}
			if (bMayBeLeftAlone && Now - LastTouched > LeftAloneAfter)
			{
				co_return EMainChoice::LeftAlone;
			}
		}
	}
}
