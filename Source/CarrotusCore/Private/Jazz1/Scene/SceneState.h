#pragma once

#include "Jazz1/Scene/ScenePagePainter.h"
#include "Jazz1/Scene/ScenePlayer.h"

namespace Carrotus::Jazz1
{
	/** A scene on its way: the page that is up, how it comes or goes, its animation and what it waits for. */
	struct FScenePlayer::FState
	{
		static constexpr std::size_t PixelCount = std::size_t{Width} * Height;

		enum class EPhase : uint8
		{
			Opening,
			ComingIn,
			Waiting,
			GoingOut,
			Over,
		};

		void Step(const FSceneInput& Input);

		FScene Scene;
		FSceneFonts Fonts;
		bool bMusicPlays = false;

		std::vector<uint8> Screen = std::vector<uint8>(PixelCount);
		bool bScreenChanged = false;
		/** The page's colours, and what a fade shows of them. */
		FColourSet Colours{};
		FColourSet Shown{};
		std::vector<std::string_view> Music;
		EPhase Phase = EPhase::Opening;
		bool bSaidYes = false;

	private:
		const FScenePage& Page() const { return Scene.Pages[static_cast<std::size_t>(PageNumber - 1)]; }
		void Tick();
		void GoOn();

		void BeginPage();
		void ComeIn();
		void Wait();
		void LeavePage();
		void GoOut();
		void EndPage();
		void TurnOn();

		void StepAnimation();
		/** Whether a key turns the page, or ends the scene. */
		bool ObeyKeys();
		bool ObeyAnswer();
		/** Whether the page has stood as long as it should. */
		bool IsTimeUp(bool bAnimationRan) const;

		FScenePagePainter Painter;
		std::vector<uint8> Paper = std::vector<uint8>(PixelCount);
		/** The page that is up, and the one that comes after it. */
		int32 PageNumber = 0;
		int32 NextNumber = 1;
		EScenePageChange Change = EScenePageChange::Fade;
		/** Pictures since the page began to come or to go. */
		int32 Moment = 0;
		/** The scene ends with the page that is up. */
		bool bIsLast = false;

		bool bAnimationRuns = false;
		std::size_t Frame = 0;
		uint32 FrameAt = 0;

		/** Pictures since the page began, and the counts of the PC's own clock, which a page's time goes by. */
		uint32 Pictures = 0;
		int32 ClockCounts = 0;
		int32 ClockRest = 0;
		/** Down and not yet obeyed. */
		uint16 Keys = 0;
	};
}
