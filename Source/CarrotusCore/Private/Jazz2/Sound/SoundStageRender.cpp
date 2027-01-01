#include "Jazz2/Sound/SoundStage.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace Carrotus::Jazz2
{
	namespace
	{
		int16 Fitting(int32 Value)
		{
			return static_cast<int16>(std::clamp<int32>(Value, std::numeric_limits<int16>::min(), std::numeric_limits<int16>::max()));
		}
	}

	void FSoundStage::SetTickLength()
	{
		// Sixteen small steps to a tick.
		constexpr int32 SmallStepBits = 4;
		// Two ticks a second for every five of the tempo.
		TickLength = int64{Rate} * 5 * One / (int64{Player.Tempo()} * 2);
		SmallStepLength = TickLength >> SmallStepBits;
	}

	void FSoundStage::Tick()
	{
		++Ticks;
		if (Player.IsPlaying())
		{
			Player.Tick();
			SetTickLength();
		}
		MusicFade.Step();
		EffectFade.Step();
		MusicShare = MusicFade.Share();
		for (FEffect& Effect : Effects())
		{
			// A voice nothing was played on yet still counts to the song.
			Effect.Share = Effect.bWasUsed || !Mixing.bAsOriginal ? EffectFade.Share() : MusicShare;
		}
	}

	/** Goes through a block from tick to tick; Mix(first frame, count) adds what sounds. */
	template <typename TMix>
	void FSoundStage::MakeFrames(TMix Mix)
	{
		const auto Frames = static_cast<int64>(BlockSize / 2);
		for (int64 Done = 0; Done < Frames;)
		{
			const int64 Count = std::min({Frames - Done, SmallStepLeft / One, TickLeft / One});
			SmallStepLeft -= Count * One;
			if (SmallStepLeft < One)
			{
				Player.SmallStep();
				SmallStepLeft += SmallStepLength;
			}
			TickLeft -= Count * One;
			if (TickLeft < One)
			{
				Tick();
				TickLeft += TickLength;
			}
			Mix(static_cast<std::size_t>(Done), static_cast<std::size_t>(Count));
			Done += Count;
		}
	}

	std::span<const int16> FSoundStage::NextOfOther(std::size_t Count)
	{
		if (!bOtherPlays)
		{
			return {};
		}
		const std::span<int16> Next = std::span(OtherBlock).first(Count);
		bOtherPlays = Other->Next(Next);
		std::ranges::transform(Next, Next.begin(), [this](int16 Value) { return static_cast<int16>(Value * MusicShare >> 15); });
		return Next;
	}

	void FSoundStage::MakeOriginalBlock()
	{
		Block.fill(0);
		EffectBlock.fill(0);
		MakeFrames([this](std::size_t First, std::size_t Count)
		{
			for (FEffect& Effect : Effects())
			{
				Effect.Voice.AddAsOriginal(LevelsOf(Effect), std::span(EffectBlock).subspan(First * 2, Count * 2));
			}
			for (FModuleChannel& Channel : Player.IsHeard() ? Player.Channels() : std::span<FModuleChannel>())
			{
				Channel.Voice.AddAsOriginal(Channel.Levels(MusicShare), std::span(Block).subspan(First * 2, Count * 2));
			}
			std::ranges::copy(NextOfOther(Count * 2), Block.begin() + static_cast<std::ptrdiff_t>(First * 2));
		});
		std::ranges::transform(Block, EffectBlock, Block.begin(), [](int32 Music, int32 Effect) { return Fitting(Music + Effect); });
	}

	void FSoundStage::MakeCleanBlock()
	{
		Sums.fill(0);
		MakeFrames([this](std::size_t First, std::size_t Count)
		{
			const std::span<float> Out = std::span(Sums).subspan(First * 2, Count * 2);
			for (FEffect& Effect : Effects())
			{
				Effect.Voice.AddClean(LevelsOf(Effect), Out);
			}
			for (FModuleChannel& Channel : Player.IsHeard() ? Player.Channels() : std::span<FModuleChannel>())
			{
				Channel.Voice.AddClean(Channel.Levels(MusicShare), Out);
			}
			const std::span<const int16> Music = NextOfOther(Out.size());
			std::ranges::transform(Music, Out.first(Music.size()), Out.begin(), [](int16 Value, float Sum) { return Sum + Value; });
		});
		std::ranges::transform(Sums, Block.begin(), [](float Value) { return Fitting(static_cast<int32>(std::lround(Value))); });
	}

	void FSoundStage::Render(std::span<int16> Out)
	{
		const auto Next = [this]
		{
			if (Given == BlockSize)
			{
				Mixing.bAsOriginal ? MakeOriginalBlock() : MakeCleanBlock();
				Given = 0;
			}
			Given += 2;
			return std::span(Block).subspan(Given - 2).first<2>();
		};
		const bool bChangesRate = Rate < Mixing.Rate;
		for (; Out.size() >= 2; Out = Out.subspan(2))
		{
			while (bChangesRate && Changer.Waits())
			{
				const auto Frame = Next();
				Changer.Give(Frame[0], Frame[1]);
			}
			if (bChangesRate)
			{
				Changer.Take(Out.first<2>());
			}
			else
			{
				std::ranges::copy(Next(), Out.begin());
			}
		}
	}
}
