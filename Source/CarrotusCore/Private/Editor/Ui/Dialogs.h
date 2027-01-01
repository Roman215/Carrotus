#pragma once

#include "Editor/Ui/Ui.h"

#include <optional>
#include <string>
#include <vector>

namespace Carrotus::Editor
{
	/** A panel in the middle, before everything else: what is painted after this lies in it. Says where its inside is. */
	FBox BeginDialog(FUi& Ui, std::string_view Title, int32 Width, int32 Height);

	/** A list from which one line is chosen, and which can be searched by writing. */
	class FListDialog
	{
	public:
		struct FLine
		{
			std::string Text;
			/** At the right edge, for what else there is to know. */
			std::string Beside;
			/** Stands above those that follow and cannot be chosen. */
			bool bIsHead = false;
		};

		/** Purpose tells whoever opened it what the answer is to. */
		void Open(int32 Purpose, std::string Title, std::vector<FLine> Lines, int32 Chosen = None);
		bool IsOpen() const { return bIsOpen; }
		int32 Purpose() const { return AskedFor; }
		/** Which line was chosen in this step: it closes then, or by Escape or a press beside it. */
		std::optional<int32> Step(FUi& Ui);

		static constexpr int32 None = -1;

	private:
		bool Fits(const FLine& Line) const;

		bool bIsOpen = false;
		int32 AskedFor = 0;
		std::string Title;
		std::vector<FLine> Lines;
		int32 Chosen = None;
		std::string Sought;
		FScroll Scroll;
		bool bIsNew = false;
	};

	/** A question with a yes. */
	class FQuestionDialog
	{
	public:
		void Open(int32 Purpose, std::string Title, std::string Text, std::string Yes, ETone Tone = ETone::Danger);
		bool IsOpen() const { return bIsOpen; }
		int32 Purpose() const { return AskedFor; }
		/** Whether it was answered in this step with yes; closes with any answer. */
		bool Step(FUi& Ui);

	private:
		bool bIsOpen = false;
		int32 AskedFor = 0;
		std::string Title;
		std::string Text;
		std::string Yes;
		ETone Tone = ETone::Danger;
	};
}
