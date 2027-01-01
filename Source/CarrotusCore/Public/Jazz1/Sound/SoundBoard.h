#pragma once

#include "Jazz1/Play/Play.h"
#include "Jazz1/Sound/SongPlayer.h"
#include "Jazz1/Sound/SoundFiles.h"
#include "Sound/OtherSong.h"

#include <memory>

namespace Carrotus::Jazz1
{
	/**
	 * All that is heard of the first game: a song and effects on the same few voices. Sound is made in blocks as long as a step of
	 * the play, and what is asked for between two is heard from the next on. It keeps no locks: whoever renders in one thread
	 * and asks in another sees to it that they take turns.
	 */
	class FSoundBoard
	{
	public:
		/** What the original has its volumes at until the player turns them. */
		static constexpr uint8 UsualMusicVolume = 140;
		static constexpr uint8 UsualEffectVolume = 180;

		/** What a step of a fade-out takes away. */
		struct FFade
		{
			uint8 Music = 0;
			uint8 Effects = 0;
		};
		/** The level is being left, and its picture still whole. */
		static constexpr FFade LeavingFade{2, 4};
		/** The picture fades with it. */
		static constexpr FFade PictureFade{4, 4};
		/** The picture is gone, and the music has to come to its end. */
		static constexpr FFade LastFade{4, 8};
		/** From the menus into a game. */
		static constexpr FFade MenuFade{8, 8};

		CARROTUSCORE_API explicit FSoundBoard(const FMixing& InMixing = {});

		/** Take the place of what was there before, which stops; nothing for none. */
		CARROTUSCORE_API void SetSong(std::shared_ptr<const FSong> NewSong);
		CARROTUSCORE_API void SetSounds(std::shared_ptr<const FSoundSet> NewSounds);

		/** Plays the song from its beginning, no longer faded. That is also how the original goes on after a pause. */
		CARROTUSCORE_API void StartSong();
		CARROTUSCORE_API void StopSong();
		bool IsSongPlaying() const { return bSongPlays; }
		/**
		 * Even to ask for the pace the song has makes it go on a little early. The usual one is the same for all songs, or with
		 * bKeepsTempo what the song had of its own before it was made faster. A song of another kind has but one pace.
		 */
		CARROTUSCORE_API void SetPace(EMusicPace Pace, bool bKeepsTempo = false);
		int32 TicksInASecond() const { return Player.TicksInASecond(); }

		/** Starts a sound by its number; one there is not is not heard, but still ends the one that is to make room for it. */
		CARROTUSCORE_API void StartEffect(uint8 Sound);
		/** Starts it at one of the 80 columns of the picture, or beyond them. */
		CARROTUSCORE_API void StartEffect(uint8 Sound, int32 Place);
		/** One of play, as it sounds for the player it is of. */
		CARROTUSCORE_API void StartEffect(const FSoundStart& Start);

		/** Ends song and effects at once, as for a pause. */
		CARROTUSCORE_API void Silence();

		/** Up to 255, and faded no longer. */
		CARROTUSCORE_API void SetMusicVolume(uint8 Volume);
		CARROTUSCORE_API void SetEffectVolume(uint8 Volume);
		/** A step of a fade-out, which lasts until the song starts; false once there is no more to take from the music. */
		CARROTUSCORE_API bool FadeOut(const FFade& Fade);

		/** Fills Out with the next frames, left and right in turn. */
		CARROTUSCORE_API void Render(std::span<int16> Out);

	private:
		static constexpr std::size_t EffectSlots = 4;

		void Turn(uint8 Music, uint8 Effects);
		/** With the wave there is of it for everybody, or for one player. */
		uint8 Begin(uint8 Sound, std::optional<std::size_t> Who = {});
		void MakeBlock();
		void AddOther(std::span<int16> Out);

		FMixing Mixing;
		FVoiceMixer Mixer;
		FSongPlayer Player;
		std::shared_ptr<const FSong> Song;
		/** A song that is not the game's own kind, as it plays. */
		std::unique_ptr<Sound::ISongPlay> Other;
		std::shared_ptr<const FSoundSet> Sounds;

		bool bSongPlays = false;
		std::size_t FramesToTick = 0;
		/** The song's own ticks in a second while it is made faster. */
		std::optional<int32> OwnRate;
		/** What the volumes are set to, and what a fade-out has left of them. */
		uint8 MusicVolume = UsualMusicVolume;
		uint8 EffectVolume = UsualEffectVolume;
		uint8 MusicNow = 0;
		uint8 EffectsNow = 0;

		/** The voices of the latest effects. The next one always ends the oldest. */
		std::array<uint8, EffectSlots> Slots{};
		std::size_t Slot = 0;
		/** The voice each effect had last, which it takes again when none is free. */
		std::array<uint8, FSoundSet::Count> LastVoices{};

		/** The block being given out. */
		std::array<int16, FVoiceMixer::MaxFrames * 2> Block{};
		std::array<int16, FVoiceMixer::MaxFrames * 2> OtherBlock{};
		std::size_t BlockSize = 0;
		std::size_t Given = 0;
	};
}
