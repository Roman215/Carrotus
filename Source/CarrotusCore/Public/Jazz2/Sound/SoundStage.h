#pragma once

#include "Jazz2/Formats/AnimationLibrary.h"
#include "Jazz2/Play/PlayOutput.h"
#include "Jazz2/Sound/ModulePlayer.h"
#include "Jazz2/Sound/RateChanger.h"
#include "Sound/OtherSong.h"

#include <array>
#include <memory>
#include <span>
#include <vector>

namespace Carrotus::Jazz2
{
	/** How sound is made. */
	struct FSoundMixing
	{
		static constexpr int32 OriginalRate = 22050;

		/** Frames in a second, each a value for the left and one for the right. */
		int32 Rate = 48000;
		/**
		 * As the original does with the settings it comes with: 22050 frames a second, rounded and cut off with every voice, and
		 * eight voices for effects that take each other's place. Rate is what they are brought to afterwards.
		 */
		bool bAsOriginal = false;
	};

	/** A volume on its way to where it was set, a little nearer with every tick. */
	struct FVolumeFade
	{
		static constexpr int32 Loudest = 127;

		/** Below 0 it counts as much as above. */
		int8 Now = 0;
		int8 Target = 0;
		int8 Pace = 0;

		void Aim(int32 Volume, int32 InPace);
		void Step();
		/** In 32768ths of the whole. */
		int32 Share() const { return 2 * Now * Now; }
	};

	/**
	 * All that is heard of the second game: a song, and the effects a step of the play orders. Sound is made in blocks of a
	 * fiftieth of a second, and what is asked for between two is heard from the next on. It keeps no locks: whoever renders in one
	 * thread and asks in another sees to it that they take turns.
	 */
	class FSoundStage
	{
	public:
		/** The volumes the player can choose go up to this, in steps of 8; from 127 on they are no louder. */
		static constexpr uint8 FullVolume = 128;
		static constexpr uint8 UsualMusicVolume = 64;
		static constexpr uint8 UsualEffectVolume = 128;
		/** How loud and from where a sound is that stands for no place in a level. */
		static constexpr int32 SoundFullVolume = 64;
		static constexpr int32 SoundMiddle = 32;

		CARROTUSCORE_API explicit FSoundStage(const FSoundMixing& InMixing = {});

		/** The sounds by their numbers among those of all sets; they take the place of those before, which stop. */
		CARROTUSCORE_API void SetSamples(std::shared_ptr<const std::vector<FSample>> NewSamples);
		/**
		 * Takes the place of the song before, and waits to be started; nothing for none. Effects that still sound stop too, but
		 * for a few songs that go without it, as in the original. A song that comes in the middle of a level begins without a fade.
		 */
		CARROTUSCORE_API void SetSong(std::shared_ptr<const FModule> NewSong, bool bLoops = true);

		/** Goes on where it was, at the song's beginning if it is new. Volumes that were faded out are turned up again. */
		CARROTUSCORE_API void StartSong();
		/** Is silent, and stands where it is. */
		CARROTUSCORE_API void PauseSong();
		/** What the original does to a level's song when the level goes on after a death: a row later the second entry follows. */
		CARROTUSCORE_API void SendSongBack();
		bool IsSongPlaying() const { return Player.IsPlaying() || bOtherPlays; }

		/** What a step of the play orders, one after another. */
		CARROTUSCORE_API void Take(std::span<const FSoundOrder> Orders);
		/** Plays a sound that nothing is asked of afterwards, as in the menus. */
		CARROTUSCORE_API void Play(int32 Sample, int32 Volume = SoundFullVolume, int32 Pan = SoundMiddle);
		CARROTUSCORE_API void SilenceEffects();

		/** Up to FullVolume. They are there within a few ticks. */
		CARROTUSCORE_API void SetVolumes(uint8 Music, uint8 Effects);
		/** A level or a menu begins: the song starts, and all grows louder from nothing. */
		CARROTUSCORE_API void BeginScene();
		CARROTUSCORE_API void FadeIn();
		CARROTUSCORE_API void FadeOut();
		/** Whether a fade still goes on. */
		bool IsFading() const { return MusicFade.Now != MusicFade.Target || EffectFade.Now != EffectFade.Target; }

		/** Fills Out with the next frames, left and right in turn. */
		CARROTUSCORE_API void Render(std::span<int16> Out);

		/** The song's state, to look at. */
		const FModulePlayer& SongPlayer() const { return Player; }

	private:
		static constexpr std::size_t MaxEffects = 64;
		static constexpr std::size_t MaxHandles = 1024;
		static constexpr std::size_t MaxBlockFrames = 4096;
		/** Of a frame, in which ticks are measured. */
		static constexpr int64 One = 0x10000;

		struct FEffect
		{
			FSampleVoice Voice;
			uint32 OwnRate = 0;
			uint32 GameRate = 0;
			int32 Volume = 0;
			uint16 Pan = FPan::Middle;
			/** The tick it began in. */
			uint32 Since = 0;
			bool bWasUsed = false;
			/** The volume of all effects as of the last tick. */
			int32 Share = 0;
		};
		/** The voice an order was given, which the play goes on to call by the order's number. */
		struct FHandle
		{
			int32 Order = 0;
			std::size_t Voice = 0;
		};

		std::span<FEffect> Effects() { return std::span(EffectVoices).first(EffectCount); }
		static FSideLevels LevelsOf(const FEffect& Effect);
		std::size_t FindEffect() const;
		std::size_t Begin(int32 Sample);
		void Set(FEffect& Effect, int32 Rate, int32 Volume, int32 Pan) const;
		void AimVolumes(int32 Pace, bool bHeard);

		void Tick();
		void SetTickLength();
		template <typename TMix>
		void MakeFrames(TMix Mix);
		/** The next values of a song of another kind, at the volume the music has; none where there is no such. */
		std::span<const int16> NextOfOther(std::size_t Count);
		void MakeOriginalBlock();
		void MakeCleanBlock();

		FSoundMixing Mixing;
		/** Of the blocks, before they are brought to the output's rate. */
		int32 Rate = 0;
		FModulePlayer Player;
		FRateChanger Changer;
		std::shared_ptr<const FModule> Song;
		std::unique_ptr<Sound::ISongPlay> Other;
		bool bOtherPlays = false;
		std::shared_ptr<const std::vector<FSample>> Samples;

		std::array<FEffect, MaxEffects> EffectVoices{};
		std::size_t EffectCount = 0;
		std::array<FHandle, MaxHandles> Handles{};

		uint8 MusicVolume = UsualMusicVolume;
		uint8 EffectVolume = UsualEffectVolume;
		FVolumeFade MusicFade;
		FVolumeFade EffectFade;
		int32 MusicShare = 0;

		/** Ticks since the beginning of all. */
		uint32 Ticks = 0;
		/** In parts of a frame, One to each: how long a tick and a small step are, and what is left of either. They go on over songs. */
		int64 TickLength = 0;
		int64 SmallStepLength = 0;
		int64 TickLeft = 0;
		int64 SmallStepLeft = 0;

		/** The block being given out. */
		std::array<int16, MaxBlockFrames * 2> Block{};
		std::array<int16, MaxBlockFrames * 2> EffectBlock{};
		std::array<int16, MaxBlockFrames * 2> OtherBlock{};
		std::array<float, MaxBlockFrames * 2> Sums{};
		std::size_t BlockSize = 0;
		std::size_t Given = 0;
	};
}
