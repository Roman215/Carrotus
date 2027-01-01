#include "MenuPages.h"

#include <array>

namespace Carrotus::Jazz2
{
	namespace
	{
		struct FHelpLine
		{
			/** The key's name, and what it does. */
			int32 Key;
			int32 Text;
		};
		constexpr std::array<FHelpLine, 5> Lines{{{240, 147}, {227, 148}, {231, 149}, {232, 150}, {235, 153}}};
	}

	TScript<> RunHelpPage(FMenus& Menus)
	{
		constexpr int32 AnglePerTick = 16;
		FMenuStage& Stage = Menus.Stage;
		Stage.BeginPage();
		for (EMenuKey Key = EMenuKey::None; Key != EMenuKey::Enter && Key != EMenuKey::Escape; Key = Menus.TakeKey())
		{
			Stage.BeginPicture();
			Stage.BeginLetters();
			Stage.WriteHeader(Menus.Text(MenuText::Help));
			FLetters(Stage.OnScreen(), EFont::MenuLarge, Stage.NextKey()).WriteCircling(FTextPlace::Right(0, Stage.Height() / 16), Stage.Clock.Ticks() * AnglePerTick, FMenuStage::Gentle, Menus.Text(MenuText::Help));
			for (int32 Line = 0; Line < static_cast<int32>(Lines.size()); ++Line)
			{
				const FHelpLine& Shown = Lines[static_cast<std::size_t>(Line)];
				const int32 Y = Stage.Height() / 4 + Line * (Stage.Height() / 8);
				Stage.Write(FTextPlace::Left(Stage.Width() / 16, Y), Menus.Text(Shown.Key));
				Stage.Write(FTextPlace::Left(Stage.Width() / 2, Y), Menus.Text(Shown.Text));
			}
			Stage.EndLetters();
			Stage.EndPicture({LogoLamp});
			co_await FNextStep{};
		}
	}
}
