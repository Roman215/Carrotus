#include "Sound/OtherSong.h"

#include <algorithm>
#include <cmath>

namespace Carrotus::Sound
{
	namespace
	{
		class FWavePlay final : public ISongPlay
		{
		public:
			FWavePlay(std::shared_ptr<const FWave> InWave, int32 Rate, bool bInLoops) : Wave(std::move(InWave)), Step(static_cast<double>(Wave->Rate) / Rate), bLoops(bInLoops)
			{
				const FWave::FLoop Whole{0, static_cast<uint32>(Wave->Frames())};
				Loop = Wave->Loop.value_or(Whole);
				// Played once, it is played to its end, whatever lies behind the loop.
				End = bLoops ? Loop.End : Whole.End;
				bIsOver = End == 0 || Loop.Start >= Loop.End;
			}

			bool Next(std::span<int16> Out) override
			{
				for (; !Out.empty(); Out = Out.subspan(2))
				{
					Out[0] = ValueNow(0);
					Out[1] = ValueNow(static_cast<std::size_t>(Wave->Sides) - 1);
					Move();
				}
				return !bIsOver;
			}

		private:
			void Move()
			{
				Place += Step;
				if (Place >= End)
				{
					bIsOver = bIsOver || !bLoops;
					Place = bIsOver ? 0 : Loop.Start + std::fmod(Place - Loop.Start, Loop.End - Loop.Start);
					bWentRound = true;
				}
			}

			double At(int64 Frame, std::size_t Side) const
			{
				// Past the loop's end stands what it goes on with, and before its start what it came from.
				if (Frame >= End)
				{
					if (!bLoops)
					{
						return 0;
					}
					Frame = Loop.Start + (Frame - Loop.Start) % (Loop.End - Loop.Start);
				}
				else if (Frame < Loop.Start && bWentRound)
				{
					Frame += Loop.End - Loop.Start;
				}
				return Frame < 0 ? 0 : Wave->Values[static_cast<std::size_t>(Frame) * static_cast<std::size_t>(Wave->Sides) + Side];
			}

			/** On a cubic through the four frames around: none of the dulling a straight line gives. */
			int16 ValueNow(std::size_t Side) const
			{
				if (bIsOver)
				{
					return 0;
				}
				const auto Frame = static_cast<int64>(Place);
				const double Between = Place - static_cast<double>(Frame);
				const double Before = At(Frame - 1, Side);
				const double From = At(Frame, Side);
				const double To = At(Frame + 1, Side);
				const double After = At(Frame + 2, Side);
				const double Slope = 0.5 * (To - Before);
				const double Bend = Before - 2.5 * From + 2 * To - 0.5 * After;
				const double Twist = 0.5 * (After - Before) + 1.5 * (From - To);
				return static_cast<int16>(std::lround(std::clamp(((Twist * Between + Bend) * Between + Slope) * Between + From, -32768.0, 32767.0)));
			}

			std::shared_ptr<const FWave> Wave;
			FWave::FLoop Loop;
			uint32 End = 0;
			/** In frames, how far it has come, and how far it goes with each. */
			double Place = 0;
			double Step = 1;
			bool bLoops = true;
			bool bWentRound = false;
			bool bIsOver = false;
		};

		class FWaveSong final : public IOtherSong
		{
		public:
			explicit FWaveSong(FWave InWave) : Wave(std::make_shared<const FWave>(std::move(InWave))) {}
			std::unique_ptr<ISongPlay> Play(int32 Rate, bool bLoops) const override { return std::make_unique<FWavePlay>(Wave, Rate, bLoops); }

		private:
			std::shared_ptr<const FWave> Wave;
		};
	}

	std::shared_ptr<const IOtherSong> SongOf(FWave Wave) { return std::make_shared<const FWaveSong>(std::move(Wave)); }
}
