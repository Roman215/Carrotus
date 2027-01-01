#include "Jazz1/Scene/SceneState.h"

#include "Jazz1/Scene/SceneFrames.h"
#include "Jazz1/Scene/ScenePageChange.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	void FScenePlayer::FState::Step(const FSceneInput& Input)
	{
		bScreenChanged = false;
		Music.clear();
		Keys = static_cast<uint16>((Keys | Input.Pressed) & Input.Held);
		if (Phase == EPhase::Opening)
		{
			BeginPage();
		}
		else if (Phase == EPhase::Waiting)
		{
			// Keys are obeyed at once, before the picture that is about to begin.
			Wait();
		}
		Tick();
		GoOn();
	}

	void FScenePlayer::FState::Tick()
	{
		// The timer goes 70 times a second and hands on what the PC's clock needs for its 18.2.
		constexpr int32 TimerShare = 1000;
		constexpr int32 ClockShare = 3844;
		++Pictures;
		ClockRest += TimerShare;
		if (ClockRest >= ClockShare)
		{
			ClockRest -= ClockShare;
			++ClockCounts;
		}
	}

	void FScenePlayer::FState::GoOn()
	{
		switch (Phase)
		{
		case EPhase::ComingIn:
			ComeIn();
			break;
		case EPhase::Waiting:
			Wait();
			break;
		case EPhase::GoingOut:
			GoOut();
			break;
		case EPhase::Opening:
		case EPhase::Over:
			break;
		}
	}

	void FScenePlayer::FState::BeginPage()
	{
		PageNumber = NextNumber;
		const FScenePage& Begun = Page();
		Phase = EPhase::ComingIn;
		Moment = 0;
		Pictures = 0;
		ClockCounts = 0;
		Change = Begun.Change.value_or(Change);
		bIsLast = Begun.bIsLast;
		Colours = Begun.Colours;
		if (!Begun.Music.empty() && !bMusicPlays)
		{
			Music.push_back(Begun.Music);
			bMusicPlays = true;
		}

		Painter.Paint({Scene, Fonts, PageNumber, Paper});
		bAnimationRuns = Begun.Animation != FScenePage::None;
		Frame = 1;
		FrameAt = 0;

		if (Change == EScenePageChange::Fade)
		{
			Screen = Paper;
			bScreenChanged = true;
		}
		else if (Change == EScenePageChange::Circle)
		{
			std::fill(Screen.begin(), Screen.end(), uint8{0});
			bScreenChanged = true;
		}
	}

	void FScenePlayer::FState::ComeIn()
	{
		const int32 Now = Moment++;
		switch (Change)
		{
		case EScenePageChange::Fade:
			Shown = ScenePageChange::Faded(Colours, Now);
			if (Moment < ScenePageChange::FadeSteps)
			{
				return;
			}
			break;
		case EScenePageChange::Circle:
			Shown = Colours;
			if (Now < ScenePageChange::CircleSteps)
			{
				for (int32 Circle = 0; Circle < ScenePageChange::CirclesAtOnce; ++Circle)
				{
					ScenePageChange::OpenCircle(Paper, Screen, Now * ScenePageChange::CirclesAtOnce + Circle);
				}
				bScreenChanged = true;
				return;
			}
			break;
		case EScenePageChange::Cut:
			Shown = Colours;
			Screen = Paper;
			bScreenChanged = true;
			break;
		}
		Phase = EPhase::Waiting;
		Wait();
	}

	/** As often as the original gets through its loop before nothing is left to do until the next picture. */
	void FScenePlayer::FState::Wait()
	{
		for (bool bAgain = true; bAgain && Phase == EPhase::Waiting;)
		{
			const bool bAnimationRan = bAnimationRuns;
			StepAnimation();
			bAgain = bAnimationRan && !bAnimationRuns;
			if (Page().bAsks ? ObeyAnswer() : ObeyKeys())
			{
				LeavePage();
			}
			else if (IsTimeUp(bAnimationRan))
			{
				TurnOn();
				LeavePage();
			}
		}
	}

	void FScenePlayer::FState::StepAnimation()
	{
		const FScenePage& Now = Page();
		if (!bAnimationRuns || Pictures - FrameAt <= Now.FrameWait)
		{
			return;
		}
		FrameAt = Pictures;
		const FSceneAnimation& Animation = Scene.Animations[static_cast<std::size_t>(Now.Animation)];
		if (Frame == Animation.Frames.size())
		{
			if (!Animation.Next)
			{
				bAnimationRuns = false;
				return;
			}
			Frame = *Animation.Next;
		}
		const FSceneFrame& Next = Animation.Frames[Frame++];
		DrawSceneFrame(Next.Coding, Scene.Code(Next), Screen);
		bScreenChanged = bScreenChanged || Next.Coding != ESceneFrameCoding::Same;
	}

	bool FScenePlayer::FState::ObeyKeys()
	{
		constexpr uint16 Back = SceneKey::Up | SceneKey::Left | SceneKey::PageUp;
		constexpr uint16 On = SceneKey::Space | SceneKey::Down | SceneKey::Right | SceneKey::PageDown | SceneKey::Enter;
		if ((Keys & SceneKey::Escape) != 0)
		{
			bIsLast = true;
			return true;
		}
		if (!Page().bKeysTurn)
		{
			return false;
		}
		if ((Keys & Back) != 0)
		{
			Keys = static_cast<uint16>(Keys & ~Back);
			if (PageNumber == 1)
			{
				return false;
			}
			--NextNumber;
			bIsLast = false;
			return true;
		}
		if ((Keys & On) != 0)
		{
			Keys = static_cast<uint16>(Keys & ~On);
			TurnOn();
			return true;
		}
		return false;
	}

	bool FScenePlayer::FState::ObeyAnswer()
	{
		constexpr uint16 No = SceneKey::Escape | SceneKey::N;
		constexpr uint16 Yes = SceneKey::Y | SceneKey::Z;
		const uint16 Answer = Keys;
		Keys = static_cast<uint16>(Keys & ~(No | Yes));
		if ((Answer & No) != 0)
		{
			bIsLast = true;
			bSaidYes = false;
		}
		if ((Answer & Yes) != 0)
		{
			TurnOn();
			bSaidYes = true;
		}
		return (Answer & (No | Yes)) != 0;
	}

	bool FScenePlayer::FState::IsTimeUp(bool bAnimationRan) const
	{
		constexpr int32 ClockCountsPerSecond = 18;
		const FScenePage& Now = Page();
		if (Now.bAsks)
		{
			return false;
		}
		if (Now.Seconds == 0)
		{
			return !bAnimationRan && !Now.bKeysTurn;
		}
		return ClockCounts > Now.Seconds * ClockCountsPerSecond;
	}

	void FScenePlayer::FState::TurnOn()
	{
		++NextNumber;
		bIsLast = bIsLast || NextNumber > static_cast<int32>(Scene.Pages.size());
	}

	void FScenePlayer::FState::LeavePage()
	{
		if (Change == EScenePageChange::Cut)
		{
			EndPage();
			return;
		}
		Phase = EPhase::GoingOut;
		Moment = 0;
	}

	void FScenePlayer::FState::GoOut()
	{
		Shown = ScenePageChange::Faded(Colours, ScenePageChange::FadeSteps - ++Moment);
		if (Moment == ScenePageChange::FadeSteps)
		{
			EndPage();
		}
	}

	void FScenePlayer::FState::EndPage()
	{
		if (Page().bEndsMusic && bMusicPlays)
		{
			Music.push_back({});
			bMusicPlays = false;
		}
		if (bIsLast)
		{
			Phase = EPhase::Over;
			return;
		}
		BeginPage();
	}
}
