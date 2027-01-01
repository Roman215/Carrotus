#pragma once

#include "Foundation/Types.h"
#include "Jazz1/Formats/Sounds.h"

#include <array>
#include <span>

namespace Carrotus::Jazz1
{
	/** How sound is made. As it stands here, it is the original's on a Sound Blaster 16, sample for sample. */
	struct FMixing
	{
		static constexpr int32 OriginalRate = 22050;

		/** Frames in a second, each a sample for the left and one for the right. */
		int32 Rate = OriginalRate;
		/** Works out what lies between two samples of a sound, and keeps volumes and sums finer than eight bits. */
		bool bSmooth = false;
		/** The voices there are for the song and the effects together; 0 for as many as the original has. */
		int32 Voices = 0;

		/** A cleaner sound than the original's, with a voice for everything. */
		static constexpr FMixing Clean(int32 Rate) { return {Rate, true, 16}; }
	};

	enum class EVoiceOwner : uint8
	{
		Nobody,
		Effect,
		Song,
	};

	/** Where a sound comes from. */
	enum class ESpread : uint8
	{
		/** From its place: -127 is left, 127 is right. */
		Placed,
		/** From both sides alike, whatever its place. */
		Middle,
		/** From all around: the right side is the left one's reverse. */
		Around,
	};

	/** How a voice begins. */
	struct FVoiceStart
	{
		EVoiceOwner Owner = EVoiceOwner::Effect;
		uint8 Volume = 0;
		int8 Place = 0;
		ESpread Spread = ESpread::Placed;
		/** 0 leaves the voice at the rate it had. */
		uint32 Rate = 0;
		/** The sample of the sound it begins with. */
		uint32 Within = 0;
		/** The voice it takes away from whoever has it, if there is none left. */
		uint8 Otherwise = 0xff;
	};

	/** Plays sounds side by side. A plain value: it reads the sounds it is given, which have to outlast their voices. */
	class FVoiceMixer
	{
	public:
		static constexpr std::size_t MaxVoices = 32;
		/** The most frames it makes in one go. */
		static constexpr std::size_t MaxFrames = 1400;
		/** Stands for a voice that was not to be had. Whatever is asked of it is not done. */
		static constexpr uint8 NoVoice = 0xff;

		explicit FVoiceMixer(const FMixing& InMixing) : Mixing(InMixing) {}

		/** How many voices there are from now on; the others fall silent as they are. */
		void SetVoiceCount(int32 Count) { VoiceCount = Count; }
		void SetVolume(EVoiceOwner Owner, uint8 Volume);

		/** Takes a voice without a sound for it yet. */
		uint8 Claim(EVoiceOwner Owner, uint8 Otherwise = NoVoice);
		uint8 Start(const FWave& Wave, const FVoiceStart& How);
		/** Plays a voice's sound again from a sample on. */
		void StartAgain(uint8 Voice, uint32 Within);
		void Stop(uint8 Voice);
		void StopAll(EVoiceOwner Owner);
		/** Stops an owner's voices and lets go of all sounds it ever gave, which may be gone from now on. */
		void Forget(EVoiceOwner Owner);

		void SetVoiceRate(uint8 Voice, uint32 Rate);
		void SetVoiceVolume(uint8 Voice, uint8 Volume);
		void SetVoicePlace(uint8 Voice, int8 Place);

		/**
		 * Makes the next frames, as many as Out has room for: left and right in turn. The original rounds with every go, so that
		 * two short ones are not quite one long one.
		 */
		void Mix(std::span<int16> Out);

	private:
		struct FVoice
		{
			std::span<const int8> Samples;
			std::span<const int16> Fine;
			/** Who gave the sound, which stays with the voice for the next owner to start again. */
			EVoiceOwner From = EVoiceOwner::Nobody;
			EVoiceOwner Owner = EVoiceOwner::Nobody;
			bool bSounds = false;
			bool bLoops = false;
			ESpread Spread = ESpread::Placed;
			uint8 Volume = 0xff;
			uint8 OwnerVolume = 0xff;
			int8 Place = 0;
			uint32 LoopStart = 0;
			/** The last sample, after which it ends or goes back. */
			uint32 Last = 0;
			uint32 Position = 0;
			/** How far it is on the way to the next sample, in 65536ths. */
			uint32 Fraction = 0;
			/** Samples it moves on in a frame, in 65536ths. */
			uint32 Step = 0;
		};

		/** What a voice's samples are multiplied by. */
		struct FLevels
		{
			int32 Left = 0;
			int32 Right = 0;
		};

		FVoice* Find(uint8 Voice) { return Voice < Voices.size() ? &Voices[Voice] : nullptr; }
		FLevels LevelsOf(const FVoice& Voice) const;
		uint32 FramesToEnd(const FVoice& Voice, uint32 Frames) const;
		void Add(FVoice& Voice, std::span<int32> Out) const;
		void AddRun(FVoice& Voice, FLevels Levels, std::span<int32> Out) const;
		void AddSmoothRun(FVoice& Voice, FLevels Levels, std::span<int32> Out) const;

		FMixing Mixing;
		int32 VoiceCount = 0;
		std::array<FVoice, MaxVoices> Voices{};
		std::array<uint8, 3> OwnerVolumes{0xff, 0xff, 0xff};
		std::array<int32, MaxFrames * 2> Sums{};
	};
}
