#pragma once

#include "Editor/EditorPage.h"
#include "Editor/GameEpisodes.h"
#include "Editor/LevelSketch.h"
#include "Editor/PlanetImages.h"
#include "Editor/Ui/Dialogs.h"

namespace Carrotus::Editor
{
	/** An episode's worlds and levels, where each leads, and what is said of the whole. */
	class FEpisodePage final : public FEditorPage
	{
	public:
		enum class EWish : uint8
		{
			None,
			Leave,
			/** The level the desk names. */
			Open,
			Try,
			/** From its first level on, as in the menus. */
			Play,
		};

		FEpisodePage(FFrame& Frame, FUiInput& Input, FDesk& InDesk, IShellHost& InHost, FLevelSketcher& InSketcher);

		EWish Step(FDisplaySize Area, const FStepInput& Input);

	private:
		using FPlace = Episodes::FOwnEpisode::FPlace;

		/** What a list was opened for. */
		enum EList : int32
		{
			Source,
			Stage,
			Beginning,
			Next,
			Secret,
			Planet,
			Who,
			Difficulty,
		};
		enum EQuestion : int32
		{
			DropLevel,
			DropWorld,
		};

		void StepBar(const FBox& Box);
		int32 StepWorld(int32 World, const FBox& Box, int32 Y);
		/** False where the world is gone, or another in its place. */
		bool StepHead(int32 World, const FBox& Box);
		void StepCard(const std::string& Level, FPlace Place, const FBox& Box);
		void StepPicture(const std::string& Level, const Episodes::FLevelHead& Head, const FBox& Box);
		void StepWays(const std::string& Level, const Episodes::FLevelHead& Head, const FBox& Box);
		void StepDragging();
		void StepLists();
		void StepQuestion();
		void Take(EList List, std::size_t Answer);

		void AskSource(int32 World);
		void AskStage(const FGameEpisode& Episode);
		void AskBeginning();
		void AskWay(EList Way, const std::string& Level);
		void AskPlanet(int32 World);
		void AskWho();
		void AddLevel(bool bIsEmpty);
		std::string NameOf(const std::string& Level) const;
		/** In the middle of a box, over black. */
		void PaintSketch(const std::string& Level, const FBox& Box, uint8 Own);
		void SeeTo(const std::string& Level);
		const Episodes::FOwnEpisode& Episode() const { return Desk.Episode->Is(); }

		FDesk& Desk;
		IShellHost& Host;
		FLevelSketcher& Sketcher;
		FPlanetImages Planets;
		struct FSeen
		{
			int32 Image = FFrameItem::None;
			int32 Width = 0;
			int32 Height = 0;
			uint32 Version = 0;
			/** The place of its colours among those of all. */
			std::size_t Colours = 0;
		};
		std::map<std::string, FSeen> Seen;
		/** So many levels have a set of colours together, the last of all sets, the one before it, and so on. */
		static constexpr std::size_t LevelsPerSet = std::tuple_size_v<FColourSet> / FLevelSketch::MostColours;
		std::vector<FColourSet> ColoursOfSketches;
		/** One level is painted in a step at the most. */
		bool bHasPainted = false;
		/** How high all of it was in the step before. */
		int32 Height = 0;
		EWish Wish = EWish::None;

		FListDialog List;
		FQuestionDialog Question;
		/** What a list or a question is about: a level, or a world and a place in it. */
		std::string About;
		int32 AboutWorld = 0;
		std::vector<FGameEpisode> Sources;
		std::vector<FGameStage> Stages;
		std::vector<Episodes::FGameLevel> Where;
		std::vector<FVisitor> Players;
		FGameStage Chosen;

		/** A card that goes along with the pointer: where it was pressed, and where it would go. */
		std::string Dragged;
		int32 PressedX = 0;
		int32 PressedY = 0;
		bool bIsDragging = false;
		std::optional<FPlace> DropAt;
	};
}
