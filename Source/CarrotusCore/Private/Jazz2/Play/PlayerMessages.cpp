#include "Jazz2/Play/Players.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 PoweredUpText = 243;
		constexpr int32 FasterFireText = 134;

		/** Times from here on up are the way out. */
		constexpr int32 WordsLeave = 0x400;
		constexpr int32 CoinsStay = 0x400;
		constexpr int32 CoinsLeave = 0x800;
	}

	FMessage& MessageOf(FPlayer& P, int32 Kind, int32* Slot)
	{
		const auto Find = [&P](int32 Wanted) { return std::ranges::find(P.Messages, Wanted, &FMessage::Kind); };
		auto Found = Find(Kind);
		if (Found == P.Messages.end())
		{
			Found = Find(0);
		}
		if (Found == P.Messages.end())
		{
			Found = P.Messages.begin();
		}
		if (Slot != nullptr)
		{
			*Slot = static_cast<int32>(Found - P.Messages.begin());
		}
		return *Found;
	}

	void TellPowerUp(FPlayer& P)
	{
		MessageOf(P, FMessage::Words) = {.Kind = FMessage::Words, .Number = PoweredUpText};
	}

	void TellFasterFire(FPlayer& P)
	{
		MessageOf(P, FMessage::Words) = {.Kind = FMessage::Words, .Number = FasterFireText};
	}

	void TellTaken(FPlayer& P, int32 Kind, int32 Number, const FObject& Taken)
	{
		constexpr int32 LifeTime = 0x80;
		MessageOf(P, Kind) = {.Kind = Kind, .Time = Kind == FMessage::Life ? LifeTime : 0, .Number = Number, .X = Taken.X - P.CameraX, .Y = Taken.Y - P.CameraY};
	}

	void TellGems(const FPlayWorld& World, FPlayer& P, int32 Before, int32 Kind, const FObject& Taken)
	{
		constexpr int32 ForLife = 100;
		constexpr int32 LifeNumber = 10;
		const bool bGives = World.Fixes.bLifeForGems && !World.IsVersus();
		// The original counts nobody's gems as paid for, and announces a life with each from the hundredth on.
		const bool bLife = bGives ? P.Gems[0] / ForLife > Before / ForLife : P.Gems[0] >= ForLife;
		P.Lives += bGives && bLife ? 1 : 0;
		TellTaken(P, bLife ? FMessage::Life : FMessage::Coins, bLife ? LifeNumber : Kind, Taken);
	}

	void PassMessages(const FPlayWorld& World, FPlayer& P, int32 Passed, bool bBehind)
	{
		constexpr int32 GoldCoins = 5;
		// Small views have small letters, which are out of sight sooner.
		constexpr int32 LargeLettersFrom = 401;
		const int32 CoinsGone = CoinsLeave + (World.SignWidth >= LargeLettersFrom ? 21 : 16);
		for (std::size_t Slot = 0; Slot < P.Messages.size(); ++Slot)
		{
			FMessage& Message = P.Messages[Slot];
			int32& Time = Message.Time;
			P.MessagesShown[Slot] = Message;
			switch (Message.Kind)
			{
			case FMessage::Words:
				Time += Passed;
				if (Time > 180 && Time < WordsLeave)
				{
					Time = WordsLeave;
				}
				else if (Time > WordsLeave + 40)
				{
					Message.Kind = 0;
				}
				break;
			case FMessage::Life:
				// It was to give a life when it had counted down to 64, but it counts up.
				Time += World.Fixes.bLifeForGems ? -Passed : Passed;
				if (Time <= FMessage::LifeEnds)
				{
					Message.Kind = 0;
				}
				break;
			case FMessage::Coins:
				Time += Passed;
				if (Time >= 16 && Time < CoinsStay)
				{
					Time = CoinsStay;
				}
				else if (Time > CoinsStay + 280 && Time < CoinsLeave)
				{
					Time = CoinsLeave;
				}
				else if (Time > CoinsGone)
				{
					Message.Kind = 0;
				}
				if (Time >= 16 && Message.Number > 0 && Message.Number != GoldCoins && World.Mode == EGameMode::TreasureHunt)
				{
					Message.Number = 1;
				}
				break;
			case FMessage::Hint:
				Time -= bBehind ? 0 : Passed;
				if (Time < 1)
				{
					Message.Kind = 0;
				}
				break;
			case FMessage::Text:
				if (Time >= 0 || (Time += Passed) > 0)
				{
					Message.Kind = 0;
				}
				break;
			case FMessage::Death:
				if (P.DeathTime < 1)
				{
					Message.Kind = 0;
				}
				break;
			default:
				Message.Kind = 0;
				break;
			}
			P.MessagesShown[Slot].Time = Time;
			if (Message.Kind == 0)
			{
				Message.Number = 0;
				Time = 0;
			}
		}
	}
}
