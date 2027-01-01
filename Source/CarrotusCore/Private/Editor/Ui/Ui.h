#pragma once

#include "Editor/Ui/UiInput.h"
#include "Editor/Ui/UiPainter.h"

#include <optional>
#include <string>
#include <string_view>

namespace Carrotus::Editor
{
	enum class ETone : uint8
	{
		Plain,
		/** For what the player most likely wants next. */
		Go,
		Danger,
		/** Lies flat until the pointer is over it. */
		Flat,
	};

	struct FButtonLook
	{
		EIcon Icon = EIcon::None;
		std::string_view Text;
		/** Appears beside the pointer once it has rested there. */
		std::string_view Hint;
		bool bOn = false;
		bool bEnabled = true;
		ETone Tone = ETone::Plain;
	};

	/** How far down a list has been moved. */
	struct FScroll
	{
		int32 At = 0;

		/** So much further that a line is in sight. */
		void Show(int32 Top, int32 Height, int32 Page);
	};

	/**
	 * The parts a page of the editor is made of. A page is painted anew in every step, and each part says at once what the player has
	 * just done with it.
	 */
	class FUi
	{
	public:
		static constexpr int32 LineHeight = 11;
		static constexpr int32 ButtonHeight = 20;
		static constexpr int32 BarWidth = 9;

		FUi(FUiPainter& InPainter, FUiInput& InInput) : Paint(InPainter), Input(InInput) {}

		void Begin();
		/** Paints what lies over all else: a hint, and the pointer where the system shows none. */
		void End();
		/** What is painted while it is on answers to nothing: something lies in front of it. */
		void SetBlocked(bool bIs) { bBlocked = bIs; }
		bool IsBlocked() const { return bBlocked; }

		/** The pointer is there, and nothing else has hold of it. */
		bool IsOver(const FBox& Box) const;
		bool IsClicked(const FBox& Box, EPress Press = EPress::Main) const { return IsOver(Box) && Input.IsPressed(Press); }

		void Panel(const FBox& Box);
		/** Lies deeper than its panel. */
		void Field(const FBox& Box);
		void Text(std::string_view Text, int32 X, int32 Y, uint8 Number = Shade::Light);
		void TextInMiddle(std::string_view Text, const FBox& Box, uint8 Number = Shade::Light);
		/** In lines as wide as the box; the row after the last. */
		int32 Lines(std::string_view Text, const FBox& Box, uint8 Number = Shade::Light);
		/** Shows a hint for whatever is there. */
		void Hint(const FBox& Box, std::string_view Words);

		/** Let go over it after it was pressed there. */
		bool Button(const FBox& Box, const FButtonLook& Look);
		/** As wide as its words need; X goes on behind it. */
		bool ButtonAt(int32& X, int32 Y, const FButtonLook& Look);
		/** A number with a button to either side; the wheel turns it as well. */
		int32 Stepper(const FBox& Box, int32 Value, int32 Least, int32 Most, std::string_view Shown = {});
		/** Writes into Value; true once the player is done with it, whether it is otherwise now or not. */
		bool TextField(std::string_view Name, const FBox& Box, std::string& Value, std::size_t Longest);
		bool IsWriting() const { return !Writes.empty(); }
		bool IsWriting(std::string_view Name) const { return Writes == Name; }
		/** The field is written into from the next step on. */
		void WriteIn(std::string_view Name, std::string_view Value);
		void StopWriting() { Writes.clear(); }
		/** Follows the wheel over Box, and the bar at its right edge where there is more than fits. The box without the bar. */
		FBox ScrollArea(std::string_view Name, const FBox& Box, FScroll& Scroll, int32 Height, int32 Step = 24);

		/** The one thing that has hold of the pointer until its button is let go. */
		bool Holds(std::string_view Name) const { return Held == Name; }
		void Hold(std::string_view Name) { Held = Name; }

		FUiPainter& Painter() { return Paint; }
		const FUiInput& Hand() const { return Input; }
		FUiInput& Hand() { return Input; }
		/** Steps since the editor began, for what blinks. */
		int32 Clock() const { return Steps; }

	private:
		void Bevel(const FBox& Box, uint8 Face, uint8 Upper, uint8 Lower);

		FUiPainter& Paint;
		FUiInput& Input;
		bool bBlocked = false;
		std::string Held;
		/** Where a button was pressed that has not been let go. */
		std::optional<FBox> PressedBox;
		std::string Writes;
		/** It has been painted in this step; and the field that was pressed before it was done. */
		bool bWritesIsThere = false;
		std::string WritesNext;
		std::size_t Cursor = 0;
		std::string Before;
		int32 Steps = 0;

		std::string HintShown;
		FBox HintBox;
		FBox HintBefore;
		int32 HintSteps = 0;
	};
}
