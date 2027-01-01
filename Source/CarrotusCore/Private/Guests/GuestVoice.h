#pragma once

#include "Jazz2/Play/PlayOutput.h"
#include "Jazz2/Sound/SoundStage.h"

#include <memory>
#include <mutex>
#include <span>
#include <vector>

namespace Carrotus::Guests
{
	/** What is heard of a guest: the second game's sounds, as loud as what they stand for in the first. */
	class FGuestVoice
	{
	public:
		/** JumpOfJazz is the first game's own recording among the samples, 0 where it is not. */
		FGuestVoice(std::shared_ptr<const std::vector<Jazz2::FSample>> Samples, int32 InJumpOfJazz);

		void Silence();
		/** Up to 255, as the first game's. */
		void SetVolume(int32 InVolume);
		void Take(std::span<const Jazz2::FSoundOrder> Orders);
		/** Mixes it into sound that is there already. From any thread. */
		void AddTo(std::span<int16> Out);

	private:
		int32 VolumeHere(const Jazz2::FSoundOrder& Order) const;

		int32 JumpOfJazz;
		std::mutex Lock;
		Jazz2::FSoundStage Stage;
		int32 Volume = 255;
		std::vector<Jazz2::FSoundOrder> Taken;
		std::vector<int16> Heard;
	};
}
