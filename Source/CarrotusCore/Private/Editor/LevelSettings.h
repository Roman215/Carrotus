#pragma once

#include "Editor/OpenLevel.h"
#include "Editor/Ui/Dialogs.h"

namespace Carrotus::Editor
{
	/** What can be said of a level as a whole, in a dialog of its own. */
	class FLevelSettingsDialog
	{
	public:
		void Open(const FOpenLevel& Level);
		bool IsOpen() const { return bIsOpen; }
		/** Changes the level once the player is done with it, all at once. */
		void Step(FUi& Ui, FOpenLevel& Level, const FSurroundings& Around);

	private:
		enum EList : int32
		{
			Song,
			Next,
			Secret,
		};

		void StepLists(FUi& Ui, const FSurroundings& Around);
		void OpenLevels(EList List, const FSurroundings& Around);
		void StepFirst(FUi& Ui, const FBox& Box);
		void StepSecond(FUi& Ui, const FBox& Box, const FDrawing& Drawing);

		bool bIsOpen = false;
		FLevelSettings Now;
		/** The size of the layer the player is at. */
		std::size_t Layer = 0;
		int32 Width = 0;
		int32 Height = 0;
		std::size_t Text = 0;
		FListDialog List;
	};
}
