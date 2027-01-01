#include "Editor/Ui/Dialogs.h"

#include <algorithm>
#include <cctype>

namespace Carrotus::Editor
{
	namespace
	{
		constexpr int32 Edge = 8;
		constexpr int32 HeadHeight = 18;
		constexpr int32 RowHeight = 15;

		FBox InMiddle(FUi& Ui, int32 Width, int32 Height)
		{
			const FBox& Whole = Ui.Painter().Whole();
			const int32 Fits = std::min(Height, Whole.Height - 8);
			return {(Whole.Width - Width) / 2, (Whole.Height - Fits) / 2, Width, Fits};
		}

		bool HasIn(std::string_view Text, std::string_view Sought)
		{
			const auto Same = [](char A, char B) { return std::tolower(static_cast<unsigned char>(A)) == std::tolower(static_cast<unsigned char>(B)); };
			return std::ranges::search(Text, Sought, Same).begin() != Text.end() || Sought.empty();
		}
	}

	FBox BeginDialog(FUi& Ui, std::string_view Title, int32 Width, int32 Height)
	{
		FUiPainter& Painter = Ui.Painter();
		Painter.Tint(Painter.Whole(), Shade::Black, 2);
		const FBox Box = InMiddle(Ui, Width, Height);
		Ui.Panel(Box);
		Painter.Fill({Box.X + 2, Box.Y + 2, Box.Width - 4, HeadHeight - 3}, Shade::OrangeDark);
		Painter.WriteShaded(Title, Box.X + Edge, Box.Y + 6, Shade::White);
		return {Box.X + Edge, Box.Y + HeadHeight + 4, Box.Width - 2 * Edge, Box.Height - HeadHeight - 4 - Edge};
	}

	void FListDialog::Open(int32 Purpose, std::string InTitle, std::vector<FLine> InLines, int32 InChosen)
	{
		bIsOpen = bIsNew = true;
		AskedFor = Purpose;
		Title = std::move(InTitle);
		Lines = std::move(InLines);
		Chosen = InChosen;
		Sought.clear();
		Scroll = {};
	}

	bool FListDialog::Fits(const FLine& Line) const
	{
		return Line.bIsHead ? Sought.empty() : HasIn(Line.Text, Sought) || HasIn(Line.Beside, Sought);
	}

	std::optional<int32> FListDialog::Step(FUi& Ui)
	{
		constexpr int32 Width = 340;
		constexpr int32 MostRows = 20;
		constexpr int32 FieldHeight = 18;
		constexpr std::size_t FewLines = 12;
		// Few lines are seen at a glance and not sought in.
		const bool bCanSeek = Lines.size() > FewLines;
		bool bTakesFirst = false;
		const int32 Above = bCanSeek ? FieldHeight + 4 : 0;
		const int32 Height = HeadHeight + 4 + Above + std::min(static_cast<int32>(Lines.size()), MostRows) * RowHeight + 4 + FUi::ButtonHeight + 4 + Edge;
		const FBox Box = BeginDialog(Ui, Title, Width, Height);
		if (bCanSeek)
		{
			const std::string Before = Sought;
			if (bIsNew)
			{
				Ui.WriteIn("sought", Sought);
			}
			constexpr std::size_t Longest = 40;
			Ui.Painter().Icon(EIcon::Pick, Box.X, Box.Y + 1);
			// The field keeps the keys of who writes in it to itself.
			const bool bLeaves = Ui.Hand().IsKeyPressed("Escape");
			const bool bEnters = Ui.Hand().IsKeyPressed("Enter");
			const bool bIsDone = Ui.TextField("sought", {Box.X + 20, Box.Y, Box.Width - 20, FieldHeight}, Sought, Longest);
			if (bIsDone && bLeaves && Before.empty())
			{
				bIsOpen = false;
			}
			bTakesFirst = bIsDone && bEnters && !Sought.empty();
			Scroll = Sought != Before ? FScroll{} : Scroll;
		}
		std::vector<int32> Shown;
		for (std::size_t Index = 0; Index < Lines.size(); ++Index)
		{
			if (Fits(Lines[Index]))
			{
				Shown.push_back(static_cast<int32>(Index));
			}
		}
		const FBox Field{Box.X, Box.Y + Above, Box.Width, Box.Height - Above - FUi::ButtonHeight - 6};
		if (bIsNew && Chosen != None)
		{
			Scroll.At = (Chosen - 3) * RowHeight;
		}
		Ui.Field(Field);
		const FBox Rows = Ui.ScrollArea("list", {Field.X + 1, Field.Y + 1, Field.Width - 2, Field.Height - 2}, Scroll, static_cast<int32>(Shown.size()) * RowHeight, RowHeight * 3);
		std::optional<int32> Answer = bTakesFirst && !Shown.empty() ? std::optional(Shown.front()) : std::nullopt;
		Ui.Painter().Push(Rows);
		for (std::size_t Place = 0; Place < Shown.size(); ++Place)
		{
			const FBox Row{Rows.X, Rows.Y + static_cast<int32>(Place) * RowHeight - Scroll.At, Rows.Width, RowHeight};
			if (Row.Y + RowHeight <= Rows.Y || Row.Y >= Rows.Y + Rows.Height)
			{
				continue;
			}
			const FLine& Line = Lines[static_cast<std::size_t>(Shown[Place])];
			const bool bIsOver = !Line.bIsHead && Ui.IsOver(Row);
			if (Line.bIsHead || bIsOver || Shown[Place] == Chosen)
			{
				Ui.Painter().Fill(Row, Line.bIsHead ? Shade::PanelDark : bIsOver ? Shade::Orange : Shade::OrangeDark);
			}
			const int32 Beside = Line.Beside.empty() ? 0 : Ui.Painter().WidthOf(Line.Beside) + 8;
			Ui.Text(Ui.Painter().Fitting(Line.Text, Row.Width - Beside - 8), Row.X + 4, Row.Y + 4, Line.bIsHead ? Shade::OrangeLight : Shade::White);
			Ui.Text(Line.Beside, Row.X + Row.Width - Beside + 4, Row.Y + 4, bIsOver ? Shade::White : Shade::Middle);
			if (bIsOver && Ui.IsClicked(Row))
			{
				Answer = Shown[Place];
			}
		}
		Ui.Painter().Pop();
		constexpr int32 ButtonWidth = 80;
		const FBox Leave{Box.X + Box.Width - ButtonWidth, Box.Y + Box.Height - FUi::ButtonHeight, ButtonWidth, FUi::ButtonHeight};
		if (Ui.Button(Leave, {.Text = "Cancel"}) || (!Ui.IsWriting() && Ui.Hand().IsKeyPressed("Escape")) || Answer)
		{
			bIsOpen = false;
		}
		bIsNew = false;
		if (!bIsOpen)
		{
			Ui.StopWriting();
			Ui.Hand().ForgetKeys();
		}
		return Answer;
	}

	void FQuestionDialog::Open(int32 Purpose, std::string InTitle, std::string InText, std::string InYes, ETone InTone)
	{
		bIsOpen = true;
		AskedFor = Purpose;
		Title = std::move(InTitle);
		Text = std::move(InText);
		Yes = std::move(InYes);
		Tone = InTone;
	}

	bool FQuestionDialog::Step(FUi& Ui)
	{
		constexpr int32 Width = 320;
		constexpr int32 Height = 112;
		constexpr int32 ButtonWidth = 110;
		const FBox Box = BeginDialog(Ui, Title, Width, Height);
		Ui.Lines(Text, {Box.X, Box.Y + 2, Box.Width, Box.Height});
		const int32 Y = Box.Y + Box.Height - FUi::ButtonHeight;
		const bool bIsYes = Ui.Button({Box.X, Y, ButtonWidth, FUi::ButtonHeight}, {.Text = Yes, .Tone = Tone});
		const bool bIsNo = Ui.Button({Box.X + Box.Width - ButtonWidth, Y, ButtonWidth, FUi::ButtonHeight}, {.Text = "Cancel"}) || Ui.Hand().IsKeyPressed("Escape");
		if (bIsYes || bIsNo)
		{
			bIsOpen = false;
			Ui.Hand().ForgetKeys();
		}
		return bIsYes;
	}
}
