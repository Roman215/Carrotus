#pragma once

#include "Editor/Ui/Ui.h"
#include "Presentation/ImageSheet.h"

namespace Carrotus::Editor
{
	/** One of the editor's pages with the pictures it is painted from. */
	class FEditorPage
	{
	public:
		FEditorPage(FFrame& Frame, FUiInput& Input) : Painter(Frame, Images), Ui(Painter, Input) {}
		virtual ~FEditorPage() = default;
		FEditorPage(const FEditorPage&) = delete;
		FEditorPage& operator=(const FEditorPage&) = delete;

		const FImageSheet& Sheet() const { return Pictures; }
		/** Shows a line for a while, such as what went wrong. */
		void Tell(std::string InNews, bool bIsTrouble = false);
		bool IsWriting() const { return Ui.IsWriting(); }

	protected:
		void BeginStep(FDisplaySize Area, const FStepInput& Input);
		void EndStep();
		/** A field for a text that is kept elsewhere: true once the player has made it another, which Is becomes then. */
		bool EditText(std::string_view Name, const FBox& Box, std::string& Is, std::size_t Longest);

		FImageSheet Pictures;
		FUiImages Images{Pictures};
		FUiPainter Painter;
		FUi Ui;

	private:
		/** What is being written, until the player is done with it. */
		std::string Written;
		std::string News;
		bool bNewsIsTrouble = false;
		int32 NewsSteps = 0;
	};
}
