#include "Editor/Ui/Ui.h"

#include <algorithm>

namespace Carrotus::Editor
{
	namespace
	{
		bool Holds(const FBox& Box, int32 X, int32 Y)
		{
			return X >= Box.X && X < Box.X + Box.Width && Y >= Box.Y && Y < Box.Y + Box.Height;
		}
	}

	void FScroll::Show(int32 Top, int32 Height, int32 Page)
	{
		At = std::max(std::min(At, Top), Top + Height - Page);
	}

	void FUi::Begin()
	{
		++Steps;
		bBlocked = false;
		bWritesIsThere = false;
		HintShown.clear();
	}

	void FUi::End()
	{
		if (!bWritesIsThere)
		{
			// It has gone out of sight.
			Writes.clear();
		}
		constexpr int32 StepsUntilHint = 45;
		constexpr int32 Below = 14;
		HintSteps = !HintShown.empty() && HintBox == HintBefore ? HintSteps + 1 : 0;
		HintBefore = HintBox;
		if (Input.IsHeld(EPress::Main) || Input.IsHeld(EPress::Other))
		{
			HintSteps = 0;
		}
		if (HintSteps >= StepsUntilHint)
		{
			const int32 Width = Paint.WidthOf(HintShown) + 8;
			const FBox& Whole = Paint.Whole();
			const int32 X = std::clamp(Input.X(), 2, std::max(2, Whole.Width - Width - 2));
			const int32 Y = Input.Y() + Below + LineHeight + 4 > Whole.Height ? Input.Y() - LineHeight - 8 : Input.Y() + Below;
			const FBox Box{X, Y, Width, LineHeight + 4};
			Paint.Fill(Box, Shade::Black);
			Paint.Fill({Box.X + 1, Box.Y + 1, Box.Width - 2, Box.Height - 2}, Shade::Cream);
			Paint.Write(HintShown, Box.X + 4, Box.Y + 4, Shade::Black);
		}
		if (Input.IsByController())
		{
			Paint.Icon(EIcon::Pointer, Input.X(), Input.Y());
		}
		if (!Input.IsHeld(EPress::Main))
		{
			PressedBox.reset();
		}
		if (!Input.IsHeld(EPress::Main) && !Input.IsHeld(EPress::Other) && !Input.IsHeld(EPress::Middle))
		{
			Held.clear();
		}
	}

	bool FUi::IsOver(const FBox& Box) const
	{
		return !bBlocked && Held.empty() && Input.IsThere() && Carrotus::Editor::Holds(Common(Box, Paint.Window()), Input.X(), Input.Y());
	}

	void FUi::Bevel(const FBox& Box, uint8 Face, uint8 Upper, uint8 Lower)
	{
		// Without its corners it looks round.
		Paint.Fill({Box.X + 1, Box.Y, Box.Width - 2, Box.Height}, Shade::Black);
		Paint.Fill({Box.X, Box.Y + 1, Box.Width, Box.Height - 2}, Shade::Black);
		Paint.Fill({Box.X + 1, Box.Y + 1, Box.Width - 2, Box.Height - 2}, Face);
		Paint.Fill({Box.X + 1, Box.Y + 1, Box.Width - 2, 1}, Upper);
		Paint.Fill({Box.X + 1, Box.Y + 2, 1, Box.Height - 3}, Upper);
		Paint.Fill({Box.X + 2, Box.Y + Box.Height - 2, Box.Width - 3, 1}, Lower);
		Paint.Fill({Box.X + Box.Width - 2, Box.Y + 2, 1, Box.Height - 4}, Lower);
	}

	void FUi::Panel(const FBox& Box) { Bevel(Box, Shade::Panel, Shade::PanelLight, Shade::PanelDark); }

	void FUi::Field(const FBox& Box)
	{
		Paint.Fill(Box, Shade::Field);
		Paint.Fill({Box.X, Box.Y, Box.Width, 1}, Shade::Black);
		Paint.Fill({Box.X, Box.Y, 1, Box.Height}, Shade::Black);
		Paint.Fill({Box.X, Box.Y + Box.Height - 1, Box.Width, 1}, Shade::PanelLight);
		Paint.Fill({Box.X + Box.Width - 1, Box.Y, 1, Box.Height}, Shade::PanelLight);
	}

	void FUi::Text(std::string_view Words, int32 X, int32 Y, uint8 Number) { Paint.Write(Words, X, Y, Number); }

	void FUi::TextInMiddle(std::string_view Words, const FBox& Box, uint8 Number)
	{
		constexpr int32 HeightOfCapitals = 7;
		const std::string Shown = Paint.Fitting(Words, Box.Width);
		Paint.Write(Shown, Box.X + (Box.Width - Paint.WidthOf(Shown)) / 2, Box.Y + (Box.Height - HeightOfCapitals) / 2, Number);
	}

	int32 FUi::Lines(std::string_view Words, const FBox& Box, uint8 Number)
	{
		int32 Y = Box.Y;
		while (!Words.empty())
		{
			std::size_t End = Words.size();
			std::size_t Next = End;
			if (const std::size_t Break = Words.find('\n'); Break != std::string_view::npos)
			{
				End = Break;
				Next = Break + 1;
			}
			while (Paint.WidthOf(Words.substr(0, End)) > Box.Width)
			{
				const std::size_t Blank = Words.substr(0, End).rfind(' ');
				End = Blank != std::string_view::npos && Blank > 0 ? Blank : End - 1;
				Next = Words[End] == ' ' ? End + 1 : End;
			}
			Paint.Write(Words.substr(0, End), Box.X, Y, Number);
			Words.remove_prefix(Next);
			Y += LineHeight;
		}
		return Y;
	}

	void FUi::Hint(const FBox& Box, std::string_view Words)
	{
		if (!Words.empty() && IsOver(Box))
		{
			HintShown = Words;
			HintBox = Box;
		}
	}

	bool FUi::Button(const FBox& Box, const FButtonLook& Look)
	{
		const bool bOver = Look.bEnabled && IsOver(Box);
		const bool bOwn = PressedBox == Box;
		if (bOver && Input.IsPressed(EPress::Main))
		{
			PressedBox = Box;
		}
		const bool bIsDown = bOver && Input.IsHeld(EPress::Main) && PressedBox == Box;
		Hint(Box, Look.Hint);

		uint8 Face = Shade::Button;
		uint8 Upper = Shade::ButtonLight;
		uint8 Lower = Shade::ButtonDark;
		if (!Look.bEnabled)
		{
			Face = Upper = Lower = Shade::PanelLight;
		}
		else if (Look.bOn)
		{
			Face = Shade::Orange;
			Upper = Shade::OrangeLight;
			Lower = Shade::OrangeDark;
		}
		else if (Look.Tone == ETone::Go)
		{
			Face = Shade::Green;
			Upper = Shade::GreenLight;
			Lower = Shade::GreenDark;
		}
		else if (Look.Tone == ETone::Danger)
		{
			Face = Shade::Red;
			Upper = Shade::RedLight;
			Lower = Shade::RedDark;
		}
		else if (bOver)
		{
			Face = Shade::ButtonOver;
		}
		const bool bIsFlat = Look.Tone == ETone::Flat && !bOver && !Look.bOn;
		if (!bIsFlat)
		{
			bIsDown ? Bevel(Box, Lower, Lower, Face) : Bevel(Box, Face, bOver ? Shade::White : Upper, Lower);
		}

		const int32 Sinks = bIsDown ? 1 : 0;
		const uint8 Words = !Look.bEnabled ? Shade::Dark : Look.bOn || Look.Tone == ETone::Go || Look.Tone == ETone::Danger || bOver ? Shade::White : Shade::Light;
		constexpr int32 Between = 3;
		const int32 IconWidth = Look.Icon != EIcon::None ? IconSize : 0;
		const int32 Room = Box.Width - 4 - IconWidth - (IconWidth > 0 && !Look.Text.empty() ? Between : 0);
		const std::string Shown = Paint.Fitting(Look.Text, Room);
		const int32 Width = IconWidth + (Shown.empty() ? 0 : Paint.WidthOf(Shown) + (IconWidth > 0 ? Between : 0));
		int32 X = Box.X + (Box.Width - Width) / 2;
		Paint.Icon(Look.Icon, X, Box.Y + (Box.Height - IconSize) / 2 + Sinks, !Look.bEnabled);
		X += IconWidth > 0 ? IconWidth + Between : 0;
		if (!Shown.empty())
		{
			const int32 Y = Box.Y + (Box.Height - 7) / 2 + Sinks;
			Words == Shade::White ? Paint.WriteShaded(Shown, X, Y, Words) : Paint.Write(Shown, X, Y, Words);
		}
		return bOver && bOwn && Input.IsLifted(EPress::Main);
	}

	bool FUi::ButtonAt(int32& X, int32 Y, const FButtonLook& Look)
	{
		const int32 Width = (Look.Icon != EIcon::None ? IconSize + 4 : 8) + (Look.Text.empty() ? 0 : Paint.WidthOf(Look.Text) + (Look.Icon != EIcon::None ? 7 : 4));
		const FBox Box{X, Y, Width, ButtonHeight};
		X += Width + 2;
		return Button(Box, Look);
	}

	int32 FUi::Stepper(const FBox& Box, int32 Value, int32 Least, int32 Most, std::string_view Shown)
	{
		const int32 Side = Box.Height;
		const FBox Between{Box.X + Side + 1, Box.Y, Box.Width - 2 * Side - 2, Box.Height};
		const int32 Step = Input.HasShift() ? 10 : 1;
		int32 Now = Value;
		if (Button({Box.X, Box.Y, Side, Side}, {.Icon = EIcon::Minus, .bEnabled = Value > Least}))
		{
			Now -= Step;
		}
		if (Button({Box.X + Box.Width - Side, Box.Y, Side, Side}, {.Icon = EIcon::Plus, .bEnabled = Value < Most}))
		{
			Now += Step;
		}
		Field(Between);
		TextInMiddle(Shown.empty() ? std::string_view(std::to_string(Value)) : Shown, Between, Shade::White);
		if (IsOver(Between) && Input.Wheel() != 0)
		{
			Now -= Input.Wheel() * Step;
			Input.ForgetWheel();
		}
		return std::clamp(Now, Least, Most);
	}

	void FUi::WriteIn(std::string_view Name, std::string_view Value)
	{
		Writes = Name;
		bWritesIsThere = true;
		Before = Value;
		Cursor = Value.size();
	}

	bool FUi::TextField(std::string_view Name, const FBox& Box, std::string& Value, std::size_t Longest)
	{
		const bool bOver = IsOver(Box);
		bool bIsDone = false;
		bWritesIsThere = bWritesIsThere || Writes == Name;
		if (Writes.empty() && WritesNext == Name)
		{
			WritesNext.clear();
			WriteIn(Name, Value);
		}
		else if (bOver && Input.IsPressed(EPress::Main) && Writes.empty())
		{
			WriteIn(Name, Value);
		}
		else if (bOver && Input.IsPressed(EPress::Main) && Writes != Name)
		{
			WritesNext = Name;
		}
		else if (Writes == Name && !bBlocked)
		{
			Cursor = std::min(Cursor, Value.size());
			for (const char Letter : Input.Typed())
			{
				if (Letter == FStepInput::Backspace)
				{
					if (Cursor > 0)
					{
						Value.erase(--Cursor, 1);
					}
				}
				else if (Letter >= ' ' && Letter <= '~' && Value.size() < Longest)
				{
					Value.insert(Cursor++, 1, Letter);
				}
			}
			if (Input.IsKeyPressed("Delete") && Cursor < Value.size())
			{
				Value.erase(Cursor, 1);
			}
			Cursor -= Input.IsKeyPressed("Left") && Cursor > 0 ? 1 : 0;
			Cursor += Input.IsKeyPressed("Right") && Cursor < Value.size() ? 1 : 0;
			Cursor = Input.IsKeyPressed("Home") ? 0 : Input.IsKeyPressed("End") ? Value.size() : Cursor;
			const bool bLeavesIt = Input.IsKeyPressed("Escape");
			if (bLeavesIt)
			{
				Value = Before;
			}
			if (bLeavesIt || Input.IsKeyPressed("Enter") || (Input.IsPressed(EPress::Main) && !bOver))
			{
				Writes.clear();
				bIsDone = true;
			}
			Input.ForgetKeys();
		}
		Field(Box);
		const int32 Y = Box.Y + (Box.Height - 7) / 2;
		Paint.Push({Box.X + 3, Box.Y, Box.Width - 6, Box.Height});
		const int32 ToCursor = Writes == Name ? Paint.WidthOf(std::string_view(Value).substr(0, Cursor)) + 1 : 0;
		const int32 Left = Box.X + 4 - std::max(ToCursor - (Box.Width - 12), 0);
		Paint.Write(Value, Left, Y, Shade::White);
		constexpr int32 Blinks = 32;
		if (Writes == Name && Steps % (2 * Blinks) < Blinks)
		{
			Paint.Fill({Left + ToCursor, Y - 1, 1, 9}, Shade::OrangeLight);
		}
		Paint.Pop();
		if (Writes == Name || bOver)
		{
			Paint.Outline(Box, Writes == Name ? Shade::Orange : Shade::ButtonLight);
		}
		return bIsDone;
	}

	FBox FUi::ScrollArea(std::string_view Name, const FBox& Box, FScroll& Scroll, int32 Height, int32 Step)
	{
		const int32 Last = std::max(Height - Box.Height, 0);
		if (IsOver(Box) && Input.Wheel() != 0 && !Input.HasControl())
		{
			Scroll.At += Input.Wheel() * Step;
			Input.ForgetWheel();
		}
		const FBox Bar{Box.X + Box.Width - BarWidth, Box.Y, BarWidth, Box.Height};
		if (Last > 0)
		{
			const int32 Size = std::max(Box.Height * Box.Height / Height, 16);
			if (!bBlocked && IsClicked(Bar))
			{
				Hold(Name);
			}
			if (Holds(Name))
			{
				Scroll.At = (Input.Y() - Bar.Y - Size / 2) * Last / std::max(Bar.Height - Size, 1);
			}
			Scroll.At = std::clamp(Scroll.At, 0, Last);
			Field(Bar);
			Bevel({Bar.X, Bar.Y + Scroll.At * (Bar.Height - Size) / Last, Bar.Width, Size}, Holds(Name) ? Shade::Orange : Shade::Button, Shade::ButtonLight, Shade::ButtonDark);
		}
		Scroll.At = std::clamp(Scroll.At, 0, Last);
		return {Box.X, Box.Y, Box.Width - (Last > 0 ? BarWidth + 1 : 0), Box.Height};
	}
}
