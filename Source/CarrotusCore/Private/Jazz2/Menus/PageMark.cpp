#include "PageMark.h"

#include "Jazz2/Picture/ViewContext.h"
#include "Shell/PortMark.h"
#include "Shell/UpdateCheck.h"
#include "ZoomedLetters.h"

namespace Carrotus::Jazz2
{
	FMenuLamp PutPortMark(FMenus& Menus, FUpdateCheck& Updates, uint32 Key, int32 Taken)
	{
		constexpr int32 FromEdge = 8;
		constexpr int32 LineBelow = 6;
		constexpr int32 NewsBelow = 12;
		constexpr int32 Shadow = 4;
		constexpr int32 AnglePerTick = 8;
		static const FColouredPicture Mark = PortMarkFor(EGame::Jazz2);
		const FDrawContext& Screen = Menus.Stage.OnScreen();
		const int32 Steps = Menus.Stage.Clock.Ticks();
		const FSheetPicture Picture = Screen.Images.AddOfStep(Mark.Width, Mark.Height, Mark.Pixels, 0);
		const std::string Line = LineOfPortMark(Updates);
		const bool bHasNews = !Updates.Newer().empty();
		const int32 X = Screen.Window.Width - FromEdge - Mark.Width;
		for (const bool bShadow : {true, false})
		{
			FFrameItem& Item = Screen.Add(ViewLayer::Screen, Picture);
			Item.X = (X + (bShadow ? Shadow : 0)) * Pixel;
			Item.Y = (Taken + (bShadow ? Shadow : 0)) * Pixel;
			if (bShadow)
			{
				CastShadow(Screen, Item);
			}
			else
			{
				Item.Ink.Colours = Screen.Colours.FindOther(bHasNews ? Shining(Mark.Colours, Steps) : Mark.Colours);
			}
		}
		// News are as large and in as many colours as what the page is about.
		const FTextPlace Below = FTextPlace::Right(FromEdge, Taken + Mark.Height + (bHasNews ? NewsBelow : LineBelow));
		FLetters(Screen, bHasNews ? EFont::MenuLarge : EFont::MenuSmall, Key).WriteCircling(Below, Steps * AnglePerTick, FMenuStage::Gentle, (bHasNews ? "#" : "") + Line);
		return {X + Mark.Width / 2, Taken + Mark.Height / 2, FMenuLamp::EKind::Spot, 2};
	}
}
