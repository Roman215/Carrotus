#pragma once

#include "Jazz2/Sound/SoundStage.h"
#include "Settings/PlayerSettings.h"

#include <mutex>

namespace Carrotus::Jazz2
{
	/** What the second game lets be heard. The game asks for it in its steps, and another thread may take the sound that comes of it. */
	class FGameSound
	{
	public:
		/** Samples are those of all the sets of its animation file. */
		FGameSound(std::vector<FSample> InSamples, const FSecondGameOptions& Options);

		/** More for Play and Take, behind all there are; gives the number of the first. */
		int32 AddSamples(std::vector<FSample> More);
		/** Others from now on for those from First on. No effect of before goes on. */
		void ChangeSamples(std::size_t First, std::span<const FSample> Others);

		/** Takes new volumes; another kind of sound begins the song anew. */
		void SetOptions(const FSecondGameOptions& Options);

		/** Takes the place of the song before, and is still. */
		void SetSong(std::shared_ptr<const FModule> NewSong, bool bLoops = true);
		void StartSong();
		/** Is silent, and goes on where it stands when it is started again. */
		void PauseSong();
		/** What a level's song does when the level goes on after a death. */
		void SendSongBack();
		bool IsSongPlaying();
		/** So much of the volume the player has chosen is missing. */
		void LowerSong(int32 Loss);

		void Take(std::span<const FSoundOrder> Orders);
		void Play(int32 Sample, int32 Volume = FSoundStage::SoundFullVolume, int32 Pan = FSoundStage::SoundMiddle);
		void SilenceEffects();

		/** A level or a menu begins: its song starts, and all grows louder from nothing. */
		void BeginScene();
		void FadeIn();
		void FadeOut();
		bool IsFading();

		/** From any thread. */
		void Render(std::span<int16> Out);

	private:
		void MakeStage();
		void SetVolumes();

		std::shared_ptr<std::vector<FSample>> Samples;
		std::shared_ptr<const FModule> Song;
		bool bSongLoops = true;
		int32 MusicVolume = 0;
		int32 EffectVolume = 0;
		bool bAsOriginal = false;
		int32 SongLoss = 0;

		std::mutex Lock;
		std::optional<FSoundStage> Stage;
	};
}
