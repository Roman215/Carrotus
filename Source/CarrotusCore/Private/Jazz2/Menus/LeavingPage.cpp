#include "LeavingPicture.h"
#include "MenuPages.h"
#include "WholePicture.h"

namespace Carrotus::Jazz2
{
	TScript<> RunLeavingPage(FMenus& Menus)
	{
		FMenuStage& Stage = Menus.Stage;
		TResult<FLeavingPicture> Leaving = FLeavingPicture::Read(Menus.Files.Data, Menus.Files.Tables);
		if (!Leaving)
		{
			co_return;
		}
		FWholePicture OnStage;
		const int32 Since = Stage.Clock.Milliseconds();
		std::optional<int32> LeftAt;
		while (!LeftAt || Stage.Clock.Milliseconds() - *LeftAt < FLeavingPicture::LeavesFor)
		{
			const int32 Now = Stage.Clock.Milliseconds();
			const EMenuKey Key = Menus.Keys.Take();
			if (!LeftAt && (Key == EMenuKey::Enter || Key == EMenuKey::Escape))
			{
				LeftAt = Now;
				Menus.Sound.FadeOut();
			}
			const FScreenPicture& Picture = Leaving.Value().Show(Now - Since, LeftAt ? Now - *LeftAt : 0);
			OnStage.Set(Picture.Width, Picture.Height, Picture.Pixels, Picture.Colours);
			OnStage.Begin(Stage);
			Stage.EndPlain();
			co_await FNextStep{};
		}
	}
}
