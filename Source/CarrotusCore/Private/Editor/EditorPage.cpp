#include "Editor/EditorPage.h"

namespace Carrotus::Editor
{
	void FEditorPage::Tell(std::string InNews, bool bIsTrouble)
	{
		constexpr int32 ShownFor = 240;
		constexpr int32 TroubleFor = 900;
		News = std::move(InNews);
		bNewsIsTrouble = bIsTrouble;
		NewsSteps = bIsTrouble ? TroubleFor : ShownFor;
	}

	void FEditorPage::BeginStep(FDisplaySize Area, const FStepInput& Input)
	{
		Painter.Begin(Area);
		Ui.Hand().Take(Input, Painter.Scale(), Painter.Whole());
		Ui.Begin();
	}

	bool FEditorPage::EditText(std::string_view Name, const FBox& Box, std::string& Is, std::size_t Longest)
	{
		std::string Now = Ui.IsWriting(Name) ? Written : Is;
		const bool bIsDone = Ui.TextField(Name, Box, Now, Longest);
		if (Ui.IsWriting(Name))
		{
			Written = Now;
		}
		if (!bIsDone || Now == Is)
		{
			return false;
		}
		Is = std::move(Now);
		return true;
	}

	void FEditorPage::EndStep()
	{
		if (NewsSteps > 0)
		{
			--NewsSteps;
			const FBox& Whole = Painter.Whole();
			const std::string Shown = Painter.Fitting(News, Whole.Width - 40);
			const int32 Width = Painter.WidthOf(Shown) + 20;
			const FBox Box{(Whole.Width - Width) / 2, Whole.Height - 52, Width, 20};
			Painter.Fill(Box, Shade::Black);
			Painter.Fill({Box.X + 1, Box.Y + 1, Box.Width - 2, Box.Height - 2}, bNewsIsTrouble ? Shade::RedDark : Shade::GreenDark);
			Painter.WriteShaded(Shown, Box.X + 10, Box.Y + 7, Shade::White);
		}
		Ui.End();
	}
}
