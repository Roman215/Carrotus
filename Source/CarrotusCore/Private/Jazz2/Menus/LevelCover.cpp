#include "LevelCover.h"

#include "Jazz2/Picture/ShieldPictures.h"
#include "Jazz2/Play/StepContext.h"

#include <algorithm>
#include <array>

namespace Carrotus::Jazz2
{
	namespace
	{
		struct FItem
		{
			int32 Text;
			ELevelAnswer Answer;
		};
		constexpr std::array<FItem, 5> Items{{{MenuText::NewGameItem, ELevelAnswer::NewGame}, {MenuText::LoadGameItem, ELevelAnswer::LoadGame},
			{MenuText::SaveGameItem, ELevelAnswer::SaveGame}, {MenuText::OptionsItem, ELevelAnswer::Options}, {MenuText::QuitItem, ELevelAnswer::MainMenu}}};

		constexpr int32 PaneSide = 170;

		std::string InCapitals(std::string Text)
		{
			for (char& Letter : Text)
			{
				Letter = Letter >= 'a' && Letter <= 'z' ? static_cast<char>(Letter - 'a' + 'A') : Letter;
			}
			return Text;
		}
	}

	FLevelCover::FLevelCover(FMenus& InMenus) : Menus(InMenus), Waves(FShieldPictures::MakeWaves()) {}

	void FLevelCover::OpenMenu()
	{
		Shown = EShown::Menu;
		Line = 0;
		Menus.Keys.Forget();
	}

	void FLevelCover::Ask(ELevelAnswer About)
	{
		Shown = EShown::Question;
		Asked = About;
		bYes = false;
	}

	ELevelAnswer FLevelCover::Step() { return Shown == EShown::Menu ? StepMenu() : StepQuestion(); }

	ELevelAnswer FLevelCover::StepMenu()
	{
		const EMenuKey Key = Menus.TakeKey();
		Line = LineAfter(Key, Line, static_cast<int32>(Items.size()));
		if (Key != EMenuKey::Enter && Key != EMenuKey::Escape)
		{
			return ELevelAnswer::None;
		}
		Shown = EShown::Nothing;
		const ELevelAnswer Answer = Key == EMenuKey::Enter ? Items[static_cast<std::size_t>(Line)].Answer : ELevelAnswer::None;
		if (Answer == ELevelAnswer::NewGame || Answer == ELevelAnswer::MainMenu)
		{
			Ask(Answer);
			return ELevelAnswer::None;
		}
		return Answer;
	}

	ELevelAnswer FLevelCover::StepQuestion()
	{
		const EMenuKey Key = Menus.Keys.Take();
		bYes = Key == EMenuKey::Left || Key == EMenuKey::Yes || (bYes && Key != EMenuKey::Right);
		if (Key == EMenuKey::Escape || Key == EMenuKey::No)
		{
			Shown = EShown::Nothing;
			return ELevelAnswer::None;
		}
		if (Key != EMenuKey::Enter && Key != EMenuKey::Yes)
		{
			return ELevelAnswer::None;
		}
		Menus.StartKeySound();
		Shown = EShown::Nothing;
		return bYes ? Asked : ELevelAnswer::None;
	}

	void FLevelCover::Draw(const FDrawContext& Screen) const
	{
		constexpr int32 AnglePerTick = 8;
		constexpr int32 Calm = 0x2000;
		if (Shown == EShown::Menu)
		{
			DrawMenu(Screen);
			DrawPane(Screen);
		}
		else if (Shown == EShown::Question)
		{
			DrawQuestion(Screen);
		}
		else
		{
			FLetters(Screen, EFont::Large).WriteWaving(FTextPlace::Middle(0, Screen.Window.Height / 2), Menus.Stage.Clock.Ticks() * AnglePerTick, Calm, Menus.Text(MenuText::Pause));
		}
	}

	void FLevelCover::DrawMenu(const FDrawContext& Screen) const
	{
		constexpr int32 LineApart = 20;
		constexpr int32 BarWidth = 150;
		constexpr int32 ChosenColour = -0x18;
		constexpr int32 TitleAnimation = 3;
		const int32 X = Screen.Window.Width / 2;
		const int32 Y = Screen.Window.Height / 2;
		FFrameItem& Bar = Screen.AddFill(ViewLayer::Screen, FInk::Solid(0), BarWidth, LineApart);
		Bar.X = (X - 70) * Pixel;
		Bar.Y = (Y - 31 + Line * LineApart) * Pixel;
		const int32 Title = Screen.Bank.Animation(Screen.Bank.First(AnimationSet::Font) + TitleAnimation).FirstFrame;
		FFrameItem& Name = Screen.Add(ViewLayer::Screen, Screen.Images.Sprite(Title));
		Name.X = (X - 60) * Pixel;
		Name.Y = (Y - 77) * Pixel;
		const FLetters Letters(Screen, EFont::Large);
		for (int32 Index = 0; Index < static_cast<int32>(Items.size()); ++Index)
		{
			const FTextPlace Place = FTextPlace::Left(X - 70, Y - 20 + Index * LineApart);
			const std::string& Text = Menus.Text(Items[static_cast<std::size_t>(Index)].Text);
			Index == Line ? Letters.WriteColoured(Place, ChosenColour, Text) : Letters.Write(Place, Text);
		}
	}

	/** Its edges wave, it bends what lies behind it by two layers of waves, and it is the brighter the more of them there is. */
	void FLevelCover::DrawPane(const FDrawContext& Screen) const
	{
		constexpr int32 Sheet = 160;
		constexpr int32 WavesSide = FShieldPictures::TextureSide;
		constexpr int32 WavesCount = WavesSide * WavesSide;
		constexpr int32 HeightsOfLight = 0x1f;
		const int32 Time = Menus.Stage.Clock.Ticks();
		std::array<int32, PaneSide> Edges;
		for (int32 Index = 0; Index < PaneSide; ++Index)
		{
			Edges[static_cast<std::size_t>(Index)] = Sine(4 * Time + 8 * Index) / 0x4000 + 4;
		}
		const auto IsInside = [&Edges](int32 Column, int32 Row)
		{
			constexpr int32 SureFrom = 8;
			constexpr int32 SureTo = 162;
			const int32 Left = Edges[static_cast<std::size_t>(Row)];
			const int32 Top = Edges[static_cast<std::size_t>(Column)];
			// The rows in the middle look at their left and right edges alone.
			return Row >= SureFrom && Row <= SureTo ? (Column >= SureFrom || Column > Left) && (Column < SureTo || Column <= Left + Sheet)
				: Column > Left && Column < Left + Sheet && Row > Top && Row < Top + Sheet;
		};
		const int32 First = Sine(4 * Time + 0x100) / 1024 * WavesSide + Sine(Time) / 1024;
		const int32 Second = Sine(2 * Time + 0x100) / 512 + Sine(Time) / 2048 * WavesSide;
		std::vector<uint8> Bends(static_cast<std::size_t>(2 * PaneSide * PaneSide));
		std::vector<uint8> Lights(static_cast<std::size_t>(PaneSide * PaneSide));
		for (int32 Row = 0; Row < PaneSide; ++Row)
		{
			for (int32 Column = 0; Column < PaneSide; ++Column)
			{
				if (!IsInside(Column, Row))
				{
					continue;
				}
				const int32 Place = Column + Row * WavesSide;
				const int32 Across = Waves[static_cast<std::size_t>(First + Place & (WavesCount - 1))];
				const int32 Down = Waves[static_cast<std::size_t>(Second + Place & (WavesCount - 1))];
				const int32 Light = Across + Down & HeightsOfLight;
				const std::size_t Bend = static_cast<std::size_t>(2 * PaneSide * Row + Column);
				Bends[Bend] = static_cast<uint8>(FFrameItem::BubbleCentre + Across / 4);
				Bends[Bend + PaneSide] = static_cast<uint8>(FFrameItem::BubbleCentre + Down / 4);
				Lights[static_cast<std::size_t>(PaneSide * Row + Column)] = static_cast<uint8>(std::min(Light, HeightsOfLight - Light));
			}
		}
		const auto Put = [&Screen](const FSheetPicture& Picture) -> FFrameItem&
		{
			FFrameItem& Item = Screen.Add(ViewLayer::Screen, Picture);
			Item.X = (Screen.Window.Width / 2 - 80) * Pixel;
			Item.Y = (Screen.Window.Height / 2 - 85) * Pixel;
			return Item;
		};
		Put(Screen.Images.AddOfStep(2 * PaneSide, PaneSide, Bends, 0)).Kind = EFrameItem::Pane;
		FSheetPicture Lit = Screen.Images.AddOfStep(PaneSide, PaneSide, Lights, 0);
		Lit.Ink.Colours = Screen.Colours.Find(EColours::Pane);
		Lit.Ink.Below = FInk::AllQuarters;
		Put(Lit);
	}

	void FLevelCover::DrawQuestion(const FDrawContext& Screen) const
	{
		constexpr int32 FromMiddle = 16;
		const int32 Y = Screen.Window.Height / 2;
		const int32 Aside = std::min(Screen.Window.Width, Screen.Window.Height * 4 / 3) / 8;
		FLetters(Screen, EFont::Large).Write(FTextPlace::Middle(0, Y - FromMiddle), Menus.Text(MenuText::AreYouSure));
		const auto WriteAnswer = [&](int32 X, int32 Text, bool bIsChosen)
		{
			const std::string& Answer = Menus.Text(Text);
			FLetters(Screen, bIsChosen ? EFont::Large : EFont::Small).Write(FTextPlace::Middle(X, Y + FromMiddle), bIsChosen ? InCapitals(Answer) : Answer);
		};
		WriteAnswer(-Aside, MenuText::Yes, bYes);
		WriteAnswer(Aside, MenuText::No, !bYes);
	}
}
