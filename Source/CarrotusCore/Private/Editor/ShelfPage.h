#pragma once

#include "Editor/EditorPage.h"
#include "Editor/GameEpisodes.h"
#include "Editor/PlanetImages.h"
#include "Editor/Ui/Dialogs.h"

namespace Carrotus::Editor
{
	/** Where an episode is chosen to work on: the player's own, others', and all of the games'. */
	class FShelfPage final : public FEditorPage
	{
	public:
		FShelfPage(FFrame& Frame, FUiInput& Input, FDesk& InDesk, IShellHost& InHost);

		/** False once the player leaves the editor. What they open is on the desk then. */
		bool Step(FDisplaySize Area, const FStepInput& Input);

	private:
		struct FCard
		{
			std::string Name;
			std::string Below;
			EGame Game = EGame::Jazz1;
			std::optional<Episodes::FGameLevel> Where;
			/** One of a player's, or one of a game's. */
			std::optional<Episodes::FOwnEpisode> Own;
			std::optional<FGameEpisode> OfGame;
			/** It can be changed where it lies. */
			bool bIsPlayers = false;
		};
		struct FPart
		{
			std::string Title;
			std::vector<FCard> Cards;
		};

		void Gather();
		int32 StepPart(FPart& Part, bool bIsFirst, const FBox& Box, int32 Y);
		void StepCard(FCard& Card, const FBox& Box);
		void OpenCard(const FCard& Card);

		FDesk& Desk;
		IShellHost& Host;
		FPlanetImages Planets;
		std::vector<FPart> Parts;
		/** How high all of it was in the step before. */
		int32 Height = 0;
		FListDialog List;
	};
}
