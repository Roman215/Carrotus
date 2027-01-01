#include "GuestVoice.h"

#include "Jazz2/Play/PlayerActions.h"
#include "Shell/GameShell.h"

#include <algorithm>
#include <array>
#include <limits>

namespace Carrotus::Guests
{
	namespace
	{
		struct FSounds
		{
			int32 First = 0;
			int32 Last = 0;
		};

		/** What the second game has recorded so softly that beside the first's music it would hardly be heard. */
		constexpr std::array<FSounds, 7> SoftWords{{
			// Lori: her last words, her cries, what she calls out on a pole.
			{0xca, 0xca},
			{0x122, 0x129},
			{0x133, 0x133},
			// Jazz: his cries, and what a whole carrot makes him say.
			{0x10c, 0x115},
			// Spaz: the same, and one thing he calls out.
			{0x1a8, 0x1a9},
			{0x1b0, 0x1b0},
			{0x1b2, 0x1b2},
		}};
		constexpr FSounds JumpsOfLori{0x12e, 0x131};

		bool IsAmong(const FSounds& Sounds, int32 Sample)
		{
			return Sample >= Sounds.First && Sample <= Sounds.Last;
		}
	}

	FGuestVoice::FGuestVoice(std::shared_ptr<const std::vector<Jazz2::FSample>> Samples, int32 InJumpOfJazz)
		: JumpOfJazz(InJumpOfJazz), Stage({IGameShell::SoundRate, false})
	{
		Stage.SetSamples(std::move(Samples));
		Stage.SetSong(nullptr);
		Stage.BeginScene();
		Stage.SetVolumes(0, Jazz2::FSoundStage::FullVolume);
	}

	void FGuestVoice::Silence()
	{
		const std::scoped_lock Locked(Lock);
		Stage.SilenceEffects();
	}

	void FGuestVoice::SetVolume(int32 InVolume)
	{
		constexpr int32 Loudest = 255;
		const std::scoped_lock Locked(Lock);
		Volume = std::clamp(InVolume, 0, Loudest);
	}

	/** Half as loud as there is room for is just as loud as the first game would play it. */
	int32 FGuestVoice::VolumeHere(const Jazz2::FSoundOrder& Order) const
	{
		constexpr int32 Full = Jazz2::FSoundStage::SoundFullVolume;
		const bool bLoriJumps = IsAmong(JumpsOfLori, Order.Sample);
		const bool bJumps = bLoriJumps || (JumpOfJazz != 0 && Order.Sample == JumpOfJazz);
		// These are played softly in the second game, but not in the first.
		const int32 Wanted = std::min(bJumps ? Order.Volume * Full / Jazz2::JumpSoundVolume : Order.Volume, Full);
		const bool bIsSoft = bLoriJumps || std::ranges::any_of(SoftWords, [&Order](const FSounds& Each) { return IsAmong(Each, Order.Sample); });
		return bIsSoft ? Wanted : Wanted / 2;
	}

	void FGuestVoice::Take(std::span<const Jazz2::FSoundOrder> Orders)
	{
		Taken.assign(Orders.begin(), Orders.end());
		for (Jazz2::FSoundOrder& Order : Taken)
		{
			Order.Volume = VolumeHere(Order);
		}
		const std::scoped_lock Locked(Lock);
		Stage.Take(Taken);
	}

	void FGuestVoice::AddTo(std::span<int16> Out)
	{
		using FLimits = std::numeric_limits<int16>;
		/** The highest value a sound can reach: in the first game for each step of its volume, and on the stage. */
		constexpr int32 PeakOfFirst = 48;
		constexpr int32 PeakOfStage = 8063;
		const std::scoped_lock Locked(Lock);
		Heard.resize(Out.size());
		Stage.Render(Heard);
		for (std::size_t Index = 0; Index < Out.size(); ++Index)
		{
			const int32 Value = Heard[Index] * (2 * PeakOfFirst * Volume) / PeakOfStage;
			Out[Index] = static_cast<int16>(std::clamp<int32>(Out[Index] + Value, FLimits::min(), FLimits::max()));
		}
	}
}
