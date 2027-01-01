#include "Jazz1/Bonus/Bonus.h"

#include "Jazz1/Bonus/BonusContext.h"
#include "Jazz1/Mods/GameArt.h"
#include "Library/GameFolder.h"

#include <algorithm>
#include <format>
#include <string>

namespace Carrotus::Jazz1
{
	namespace
	{
		std::string MapFile(int32 Number)
		{
			return std::format("BONUSMAP.{:03}", Number);
		}

		constexpr int16 StepsPerSecond = 69;
		/** The words of a halt go at once, those of the start once they were read. */
		constexpr int16 WordsStand = -0xb4;
		constexpr int16 WordsGo = -1;
		constexpr int16 WordsGone = 0x28;

		void TickClock(FBonusState& S)
		{
			if (--S.TimerCount < 1)
			{
				--S.SecondsLeft;
				S.TimerCount = StepsPerSecond;
			}
		}

		void TakeKeys(FBonusState& S, uint16 Keys)
		{
			const uint16 Changed = Keys ^ S.HeldKeys;
			S.KeysDown = static_cast<uint16>((S.KeysDown & ~Changed) | (Keys & Changed));
			S.HeldKeys = Keys;
		}

		void WatchTheClock(FBonusContext& C)
		{
			constexpr uint8 ColoursGo = 0x1e;
			constexpr uint16 ShortFade = 0x1f;
			FBonusState& S = C.S;
			if (S.SecondsLeft != S.SecondsShown && S.Leaving == 0)
			{
				C.Out.bTimeWritten = true;
				if (S.SecondsLeft < 1)
				{
					S.Leaving = 1;
					S.End = EBonusEnd::TimeUp;
				}
				S.SecondsShown = S.SecondsLeft;
			}
			else if (S.SecondsLeft < 1)
			{
				if (S.Leaving == ColoursGo)
				{
					C.FadeTo(EBonusFade::ToBlack, ShortFade);
					C.PlaySound(BonusSound::TimeUp);
				}
				C.Out.bTimeUpWritten = true;
			}
		}

		void CountGems(FBonusContext& C)
		{
			constexpr int16 MostGems = 999;
			FBonusState& S = C.S;
			if (S.GemsShown == S.Gems)
			{
				return;
			}
			S.Gems = std::min(S.Gems, MostGems);
			S.GemsShown = static_cast<int16>(S.GemsShown + (S.GemsShown < S.Gems) - (S.Gems < S.GemsShown));
			C.Out.bGemsWritten = true;
		}

		void StepWords(FBonusContext& C)
		{
			FBonusState& S = C.S;
			if (S.WordsStep < WordsGone)
			{
				C.Out.Wipe = std::max<int16>(S.WordsStep, 0);
				++S.WordsStep;
			}
		}

		void StepFade(FBonusState& S)
		{
			if (S.bFades && ++S.FadeStep > S.FadeLength)
			{
				S.bFades = false;
			}
		}

		void Draw(FBonusContext& C, bool bOddPage)
		{
			C.Out.bDrawn = true;
			C.Out.bOddStep = C.S.bOddStep;
			C.Out.bOddPage = bOddPage;
			StepObjects(C, static_cast<int32>(C.S.X >> 16), static_cast<int32>(C.S.Y >> 16));
		}

		/** The rest of a step, from where a halt holds it up. */
		void FinishStep(FBonusContext& C)
		{
			FBonusState& S = C.S;
			GoOn(C);
			Move(C);
			WatchTheClock(C);
			CountGems(C);
			StepWords(C);
			Draw(C, S.bOddStep);
			StepFade(S);
			++S.Step;
			S.bOddStep = (S.Step & 1) != 0;
		}

		void StepPauseWord(FBonusContext& C)
		{
			FBonusState& S = C.S;
			C.Out.bPauseWritten = true;
			C.Out.PauseY = S.PauseY;
			Draw(C, S.bPauseOdd);
			S.PauseY = static_cast<int16>(S.PauseY + S.PauseSpeed);
			if (S.bPauseOdd == S.bOddStep && ++S.PauseSpeed == 0)
			{
				S.Halt = EBonusHalt::Paused;
				S.SecondsShown = S.SecondsLeft;
			}
			S.bPauseOdd = !S.bPauseOdd;
		}

		/** Whether the step is held up. */
		bool StepHalt(FBonusContext& C, const FBonusInput& Input)
		{
			FBonusState& S = C.S;
			switch (S.Halt)
			{
			case EBonusHalt::None:
				return false;
			case EBonusHalt::PauseComes:
				// The time goes on until the word stands.
				TickClock(S);
				StepPauseWord(C);
				return true;
			default:
				if (!Input.bAnyKey)
				{
					return true;
				}
				if (S.Halt == EBonusHalt::AsksToLeave && Input.bYes)
				{
					C.Leave(EBonusEnd::GivenUp, EBonusFade::ToBlack);
				}
				if (S.Halt == EBonusHalt::Paused)
				{
					S.KeysDown = 0;
				}
				S.Halt = EBonusHalt::None;
				S.WordsStep = WordsGo;
				C.Out.bHaltOver = true;
				return false;
			}
		}

		/** Whether the player holds the stage up, which they can once the words of before are gone. */
		bool BeginHalt(FBonusContext& C, const FBonusInput& Input)
		{
			FBonusState& S = C.S;
			if (S.WordsStep < WordsGone - 1 || S.Leaving != 0)
			{
				return false;
			}
			if (Input.bPauses || Input.bGivesUp)
			{
				// A second that is over in this very step is never written down.
				S.SecondsShown = S.SecondsLeft;
			}
			if (Input.bPauses)
			{
				S.Halt = EBonusHalt::PauseComes;
				S.PauseY = 0xbb;
				S.PauseSpeed = -0x0d;
				S.bPauseOdd = S.bOddStep;
				StepPauseWord(C);
				return true;
			}
			if (Input.bGivesUp)
			{
				S.Halt = EBonusHalt::AsksToLeave;
				// Unlike in a pause, what is pressed from now on counts afterwards.
				S.KeysDown = 0;
				C.Out.bQuestionWritten = true;
				return true;
			}
			return false;
		}
	}

	bool HasBonusStage(const FGameFolder& Folder, int32 Number)
	{
		return Folder.Has(MapFile(Number));
	}

	TResult<FBonusWorld> LoadBonusWorld(const FGameFolder& Folder, int32 Number)
	{
		FBonusWorld World;
		const TResult<std::vector<uint8>> Bytes = Folder.Read(MapFile(Number));
		if (!Bytes)
		{
			return Bytes.Error();
		}
		TResult<FBonusMap> Map = ReadBonusMap(Bytes.Value());
		if (!Map)
		{
			return Map.Error();
		}
		World.Map = std::move(Map.Value());
		TResult<FBonusGround> Ground = LoadBonusGround(Folder, World.Map.Ground);
		if (!Ground)
		{
			return Ground.Error();
		}
		World.Ground = std::move(Ground.Value());
		TResult<FBonusSprites> Sprites = LoadBonusSprites(Folder);
		if (!Sprites)
		{
			return Sprites.Error();
		}
		World.Sprites = std::move(Sprites.Value());
		return World;
	}

	void StartBonus(const FBonusWorld& World, EDifficulty Difficulty, FBonusState& S, FBonusOutput& Output)
	{
		// Where the map counts its tiles from, and the player starts in the middle of one.
		constexpr int32 FirstTile = 0x3c;
		constexpr uint32 HalfTile = 0x8000;
		constexpr uint16 ShortFade = 0x1f;
		S = {};
		Output = {};
		S.Difficulty = Difficulty;
		S.TimerCount = StepsPerSecond;
		S.SecondsLeft = World.Map.Seconds;
		S.SecondsShown = 0xc9;
		S.X = static_cast<uint32>(World.Map.StartColumn + FirstTile) << 16 | HalfTile;
		S.Y = static_cast<uint32>(World.Map.StartRow + FirstTile) << 16 | HalfTile;
		S.HeightSpeed = 0x14;
		S.RiseSpeed = 5;
		S.Angle = 0x180;
		S.Arriving = 0x40;
		S.GemsShown = 1;
		S.WordsStep = WordsStand;
		S.DemoPlace = World.Demo.empty() ? -1 : 0;
		std::copy(World.Map.Objects.begin(), World.Map.Objects.end(), S.Objects.begin());
		FBonusContext C{World, S, Output};
		C.FadeTo(EBonusFade::ToStage, ShortFade);
		S.Step = 1;
		S.bOddStep = true;
		// The original has not yet worked out the player's tile when it looks for objects here.
		StepObjects(C, World.Map.StartColumn + 0x35, World.Map.StartRow + 0x3d);
		Output.bDrawn = true;
		Output.bOddStep = true;
		S.Step = 2;
		S.bOddStep = false;
	}

	void StepBonus(const FBonusWorld& World, FBonusState& S, const FBonusInput& Input, FBonusOutput& Output)
	{
		Output = {};
		FBonusContext C{World, S, Output};
		if (S.Leaving > FBonusState::LastStep)
		{
			StepFade(S);
			return;
		}
		const bool bWasHalted = S.Halt != EBonusHalt::None;
		TakeKeys(S, Input.Keys);
		if (StepHalt(C, Input))
		{
			return;
		}
		if (!bWasHalted)
		{
			TickClock(S);
			if (S.Arriving == 0)
			{
				Steer(C);
				if (BeginHalt(C, Input))
				{
					return;
				}
			}
			else
			{
				--S.Arriving;
				S.Angle = static_cast<int16>(S.Angle - 4);
			}
		}
		FinishStep(C);
	}
}
