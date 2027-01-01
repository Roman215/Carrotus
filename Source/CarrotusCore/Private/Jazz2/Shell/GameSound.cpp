#include "GameSound.h"

#include "Shell/GameShell.h"

#include <algorithm>
#include <iterator>

namespace Carrotus::Jazz2
{
	FGameSound::FGameSound(std::vector<FSample> InSamples, const FSecondGameOptions& Options)
		: Samples(std::make_shared<std::vector<FSample>>(std::move(InSamples))), MusicVolume(Options.MusicVolume), EffectVolume(Options.EffectVolume), bAsOriginal(Options.bOriginalSound)
	{
		MakeStage();
	}

	int32 FGameSound::AddSamples(std::vector<FSample> More)
	{
		const std::scoped_lock Locked(Lock);
		const auto First = static_cast<int32>(Samples->size());
		// What is being heard keeps its values where they are: only their holders move.
		std::ranges::move(More, std::back_inserter(*Samples));
		return First;
	}

	void FGameSound::ChangeSamples(std::size_t First, std::span<const FSample> Others)
	{
		const std::scoped_lock Locked(Lock);
		Stage->SilenceEffects();
		std::ranges::copy(Others.first(std::min(Others.size(), Samples->size() - First)), Samples->begin() + static_cast<std::ptrdiff_t>(First));
	}

	void FGameSound::MakeStage()
	{
		Stage.emplace(FSoundMixing{IGameShell::SoundRate, bAsOriginal});
		SetVolumes();
		Stage->SetSamples(Samples);
		Stage->SetSong(Song, bSongLoops);
	}

	void FGameSound::SetVolumes()
	{
		Stage->SetVolumes(static_cast<uint8>(std::max(MusicVolume - SongLoss, 0)), static_cast<uint8>(EffectVolume));
	}

	void FGameSound::SetOptions(const FSecondGameOptions& Options)
	{
		const std::scoped_lock Locked(Lock);
		MusicVolume = Options.MusicVolume;
		EffectVolume = Options.EffectVolume;
		if (Options.bOriginalSound == bAsOriginal)
		{
			SetVolumes();
			return;
		}
		bAsOriginal = Options.bOriginalSound;
		const bool bPlays = Stage->IsSongPlaying();
		MakeStage();
		Stage->BeginScene();
		if (!bPlays)
		{
			Stage->PauseSong();
		}
	}

	void FGameSound::SetSong(std::shared_ptr<const FModule> NewSong, bool bLoops)
	{
		const std::scoped_lock Locked(Lock);
		Song = std::move(NewSong);
		bSongLoops = bLoops;
		Stage->SetSong(Song, bLoops);
	}

	void FGameSound::StartSong()
	{
		const std::scoped_lock Locked(Lock);
		Stage->StartSong();
	}

	void FGameSound::PauseSong()
	{
		const std::scoped_lock Locked(Lock);
		Stage->PauseSong();
	}

	void FGameSound::SendSongBack()
	{
		const std::scoped_lock Locked(Lock);
		Stage->SendSongBack();
	}

	bool FGameSound::IsSongPlaying()
	{
		const std::scoped_lock Locked(Lock);
		return Stage->IsSongPlaying();
	}

	void FGameSound::LowerSong(int32 Loss)
	{
		const std::scoped_lock Locked(Lock);
		if (Loss != SongLoss)
		{
			SongLoss = Loss;
			SetVolumes();
		}
	}

	void FGameSound::Take(std::span<const FSoundOrder> Orders)
	{
		const std::scoped_lock Locked(Lock);
		Stage->Take(Orders);
	}

	void FGameSound::Play(int32 Sample, int32 Volume, int32 Pan)
	{
		const std::scoped_lock Locked(Lock);
		Stage->Play(Sample, Volume, Pan);
	}

	void FGameSound::SilenceEffects()
	{
		const std::scoped_lock Locked(Lock);
		Stage->SilenceEffects();
	}

	void FGameSound::BeginScene()
	{
		const std::scoped_lock Locked(Lock);
		Stage->BeginScene();
	}

	void FGameSound::FadeIn()
	{
		const std::scoped_lock Locked(Lock);
		Stage->FadeIn();
	}

	void FGameSound::FadeOut()
	{
		const std::scoped_lock Locked(Lock);
		Stage->FadeOut();
	}

	bool FGameSound::IsFading()
	{
		const std::scoped_lock Locked(Lock);
		return Stage->IsFading();
	}

	void FGameSound::Render(std::span<int16> Out)
	{
		const std::scoped_lock Locked(Lock);
		Stage->Render(Out);
	}
}
