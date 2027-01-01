#include "BreakingPicture.h"
#include "MenuPages.h"
#include "ScaledPictures.h"

namespace Carrotus::Jazz2
{
	TScript<std::optional<int32>> ChooseDifficulty(FMenus& Menus, FWho Who)
	{
		constexpr int32 Count = 3;
		constexpr int32 Medium = 1;
		constexpr int32 FullLight = 32;
		FMenuStage& Stage = Menus.Stage;
		const int32 Own = Menus.Own.NumberOf(Who.Own);
		const FCard* const Card = Own != 0 ? &Menus.Own.CardOf(Own) : nullptr;
		const bool bFirstJazz = Card == nullptr && Who.Character == Character::FirstJazz;
		const int32 Pictures = MenuPicturesOf(Who.Character).value_or(FMenuPictures{}).Difficulties;
		const auto FrameOf = [&](int32 Difficulty) { return bFirstJazz ? Stage.FrameOfFirstJazz(FFirstJazz::Portraits, Difficulty) : Stage.FrameOf(Pictures, Difficulty); };
		const auto FromCard = [&](int32 Difficulty) -> const FPlainPicture& { return Card->Difficulties.Pictures[static_cast<std::size_t>(Difficulty)]; };
		const auto PictureFor = [&](int32 Difficulty) { return Card != nullptr ? FromCard(Difficulty) : PictureOf(Stage.OnPage(), FrameOf(Difficulty)); };
		const auto Show = [&](int32 Difficulty) {
			const int32 X = Stage.Width() / 3;
			const int32 Y = Stage.Height() * 3 / 4;
			return Card != nullptr ? ShowScaled(Stage.OnPage(), FromCard(Difficulty), X, Y, AsPainted) : ShowScaled(Stage.OnPage(), FrameOf(Difficulty), X, Y, AsPainted);
		};
		FBreakingPicture Breaking;
		int32 Chosen = Medium;
		Stage.BeginPage();
		while (true)
		{
			const auto PlaceOf = [&Stage](int32 Line) { return FTextPlace::Middle(Stage.Width() / 4, Stage.Height() * 4 / 10 + Line * (Stage.Height() / 6)); };
			Stage.BeginPicture();
			Stage.BeginLetters();
			Stage.WriteHeader(Menus.Text(MenuText::ChooseDifficulty));
			for (int32 Line = 0; Line < Count; ++Line)
			{
				Stage.WriteLine(PlaceOf(Line), Menus.Text(MenuText::Easy + Line), Line == Chosen);
			}
			if (Chosen != Menus.DifficultyShown)
			{
				Breaking.Begin(PictureFor(Menus.DifficultyShown), PictureFor(Chosen), Stage.Luck, Menus.Host.Seed());
				Menus.DifficultyShown = Chosen;
			}
			FFrameItem* const Shown = Breaking.IsMoving() ? Breaking.Step(Stage.OnPage()) : Show(Chosen);
			if (Shown != nullptr && (bFirstJazz || Card != nullptr))
			{
				FPictureColours& Colours = Stage.OnPage().Colours;
				Shown->Ink.Colours = bFirstJazz ? Colours.Find(EColours::FirstJazzPortrait, FullLight) : Colours.FindOther(Card->ColoursOf(Card->Difficulties));
			}
			Stage.EndLetters();
			Stage.EndPicture({LogoLamp, Stage.LampAt(Stage.Width() * 3 / 4, PlaceOf(Chosen).Y)});
			co_await FNextStep{};
			const EMenuKey Key = Menus.TakeKey();
			Chosen = LineAfter(Key, Chosen, Count);
			if (Key == EMenuKey::Enter || Key == EMenuKey::Escape)
			{
				co_return Key == EMenuKey::Enter ? std::optional(Chosen) : std::nullopt;
			}
		}
	}
}
