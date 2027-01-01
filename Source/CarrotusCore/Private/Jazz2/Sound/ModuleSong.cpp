#include "Jazz2/Sound/ModuleSong.h"

#include "Jazz2/Sound/SoundStage.h"

#include <cmath>

namespace Carrotus::Jazz2
{
	namespace
	{
		class FModulePlay final : public Sound::ISongPlay
		{
		public:
			FModulePlay(std::shared_ptr<const FModule> Module, int32 Rate, bool bLoops) : Stage({.Rate = Rate})
			{
				// A little below the loudest, as modules are when they are heard with this game's usual volume and the first game's.
				constexpr uint8 Volume = 96;
				Stage.SetSong(std::move(Module), bLoops);
				Stage.SetVolumes(Volume, 0);
				Stage.StartSong();
			}

			bool Next(std::span<int16> Out) override
			{
				Stage.Render(Out);
				return Stage.IsSongPlaying();
			}

		private:
			FSoundStage Stage;
		};

		class FModuleSong final : public Sound::IOtherSong
		{
		public:
			explicit FModuleSong(FModule InModule) : Module(std::make_shared<const FModule>(std::move(InModule))) {}
			std::unique_ptr<Sound::ISongPlay> Play(int32 Rate, bool bLoops) const override { return std::make_unique<FModulePlay>(Module, Rate, bLoops); }

		private:
			std::shared_ptr<const FModule> Module;
		};
	}

	FAmigaTuning UsualAmigaTuning()
	{
		/** The first note's, which the files have no room for. */
		constexpr double LongestPeriod = 7255;
		constexpr double NotesOfOctave = 12;
		constexpr double MiddleRate = 8363;
		constexpr int32 TunesOfNote = 8;
		FAmigaTuning Tuning;
		for (std::size_t Note = 0; Note < Tuning.Periods.size(); ++Note)
		{
			// A note is the first that is no longer than a file's: from halfway to the next on, since programs round differently.
			constexpr double Halfway = 0.5;
			Tuning.Periods[Note] = static_cast<uint16>(std::lround(LongestPeriod / std::exp2((static_cast<double>(Note) + Halfway) / NotesOfOctave)));
		}
		for (int32 Number = 0; Number < static_cast<int32>(Tuning.Rates.size()); ++Number)
		{
			// The upper half of the sixteen tunes down.
			const int32 Tune = Number < TunesOfNote ? Number : Number - 2 * TunesOfNote;
			Tuning.Rates[static_cast<std::size_t>(Number)] = static_cast<uint16>(std::lround(MiddleRate * std::exp2(Tune / (NotesOfOctave * TunesOfNote))));
		}
		return Tuning;
	}

	std::shared_ptr<const Sound::IOtherSong> SongOf(FModule Module) { return std::make_shared<const FModuleSong>(std::move(Module)); }
}
