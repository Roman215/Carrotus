#pragma once

#include "CoreMinimal.h"

class SBorder;
class STextBlock;
class SWidget;

/** A message the port shows over its viewport: the whole of it, its text, and the text under its buttons, which can change. */
struct FGameNotice
{
	TSharedRef<SBorder> Widget;
	TSharedRef<STextBlock> Text;
	/** With buttons, the text under them. */
	TSharedPtr<STextBlock> Below;
	/** The buttons, side by side; the first takes the focus. */
	TArray<TSharedRef<SWidget>> Buttons;
};

/** A button under a notice's text: its words, and what pressing it does. */
struct FNoticeButton
{
	FText Label;
	TFunction<void()> Pressed;
};

/** White text on black in place of the game's picture; with buttons, the buttons side by side under the text and more text
 * under them. */
CARROTUS_API FGameNotice MakeGameNotice(const FText& Text, TArray<FNoticeButton> Buttons = {});
