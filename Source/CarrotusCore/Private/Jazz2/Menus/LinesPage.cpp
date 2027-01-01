#include "LinesPage.h"

namespace Carrotus::Jazz2
{
	namespace
	{
		void Draw(FMenus& Menus, const FLinesPage& Page, int32 Chosen)
		{
			FMenuStage& Stage = Menus.Stage;
			Stage.BeginPicture();
			Stage.BeginLetters();
			Stage.WriteHeader(Page.Header);
			Stage.WriteHeadline(Page.Headline);
			for (int32 Line = 0; Line < static_cast<int32>(Page.Lines.size()); ++Line)
			{
				const std::string& Text = Page.Lines[static_cast<std::size_t>(Line)];
				if (Line == Page.OnlyOne.value_or(Line))
				{
					Stage.WriteLine(Page.PlaceOf(Line), Text, Line == Chosen, Page.Calm);
				}
				else
				{
					Stage.WriteGrey(Page.PlaceOf(Line), Text);
				}
			}
			if (Page.DrawChosen)
			{
				Page.DrawChosen(Chosen);
			}
			Stage.EndLetters();
			if (Page.Lamp)
			{
				Stage.EndPicture({LogoLamp, Stage.LampAt(Page.Lamp->X, Page.PlaceOf(Chosen).Y, Page.Lamp->Kind, Page.Lamp->Size)});
			}
			else
			{
				Stage.EndPicture({LogoLamp});
			}
		}
	}

	TScript<std::optional<int32>> ChooseLine(FMenus& Menus, std::function<FLinesPage()> Make, int32 Chosen)
	{
		Menus.Stage.BeginPage();
		while (true)
		{
			const FLinesPage Page = Make();
			Draw(Menus, Page, Chosen);
			co_await FNextStep{};
			const EMenuKey Key = Menus.TakeKey();
			Chosen = LineAfter(Key, Chosen, static_cast<int32>(Page.Lines.size()));
			if (Key == EMenuKey::Enter && Chosen != Page.OnlyOne.value_or(Chosen))
			{
				Chosen = *Page.OnlyOne;
			}
			else if (Key == EMenuKey::Enter || Key == EMenuKey::Escape)
			{
				co_return Key == EMenuKey::Enter ? std::optional(Chosen) : std::nullopt;
			}
		}
	}

	TScript<> ShowNotice(FMenus& Menus, std::string Header, std::vector<std::string> Lines)
	{
		const auto OnlyOne = static_cast<int32>(Lines.size());
		Lines.push_back("OK");
		co_await ChooseLine(Menus,
			[&Menus, &Header, &Lines, OnlyOne]
			{
				FLinesPage Page;
				Page.Header = Header;
				Page.Headline = Header;
				Page.Lines = Lines;
				Page.First = FTextPlace::Middle(0, Menus.Stage.Height() / 3);
				Page.Apart = Menus.Stage.Height() / 8;
				Page.Lamp = FMenuLamp{Menus.Stage.Width() / 2, 0};
				Page.OnlyOne = OnlyOne;
				return Page;
			},
			OnlyOne);
	}
}
