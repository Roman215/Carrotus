#include "ShellSound.h"

#include "Shell/GameShell.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		/** A volume of none lets the driver's last bit through, which nobody hears. */
		uint8 VolumeOf(int32 Volume)
		{
			return static_cast<uint8>(std::max(Volume, 1));
		}

		constexpr int32 VolumeStep = 4;

		int32 Turned(int32 Volume, bool bLouder)
		{
			return std::clamp(Volume + (bLouder ? VolumeStep : -VolumeStep), 0, FSoundOptions::MostVolume);
		}
	}

	FShellSound::FShellSound(const FSoundOptions& Options) : Chosen(Options)
	{
		MakeBoard();
	}

	void FShellSound::MakeBoard()
	{
		Board.emplace(Chosen.bAsOnSoundCard ? FMixing{} : FMixing::Clean(IGameShell::SoundRate));
		SetVolumes();
		Board->SetSong(Song);
		Board->SetSounds(SoundsNow);
		Heard = {};
		ToNext = 0;
	}

	void FShellSound::SetVolumes()
	{
		Board->SetMusicVolume(VolumeOf(Chosen.MusicVolume));
		SetEffectVolume();
	}

	void FShellSound::SetEffectVolume()
	{
		Board->SetEffectVolume(VolumeOf(Chosen.EffectVolume));
		for (const std::shared_ptr<IGuest>& Guest : Guests)
		{
			if (Guest != nullptr)
			{
				Guest->SetVolume(Chosen.EffectVolume);
			}
		}
		if (Annex != nullptr)
		{
			Annex->SetVolume(Chosen.EffectVolume);
		}
	}

	void FShellSound::SetGuests(FShellGuests NewGuests, std::shared_ptr<IAnnex> NewAnnex)
	{
		const std::scoped_lock Locked(Lock);
		Guests = std::move(NewGuests);
		Annex = std::move(NewAnnex);
		SetEffectVolume();
	}

	void FShellSound::SetOptions(const FSoundOptions& Options)
	{
		const std::scoped_lock Locked(Lock);
		const bool bOtherKind = Options.bAsOnSoundCard != Chosen.bAsOnSoundCard;
		Chosen = Options;
		if (bOtherKind)
		{
			const bool bPlays = Board->IsSongPlaying();
			MakeBoard();
			if (bPlays)
			{
				Board->StartSong();
			}
			return;
		}
		SetVolumes();
	}

	void FShellSound::SetSong(std::shared_ptr<const FSong> NewSong)
	{
		const std::scoped_lock Locked(Lock);
		Song = std::move(NewSong);
		Board->SetSong(Song);
	}

	void FShellSound::SetSounds(std::shared_ptr<const FSoundSet> NewSounds)
	{
		const std::scoped_lock Locked(Lock);
		SoundsNow = std::move(NewSounds);
		Board->SetSounds(SoundsNow);
	}

	void FShellSound::StartSong()
	{
		const std::scoped_lock Locked(Lock);
		Leaving.reset();
		Board->StartSong();
	}

	bool FShellSound::IsPlaying(const std::shared_ptr<const FSong>& Which)
	{
		const std::scoped_lock Locked(Lock);
		return !Leaving && Song == Which && Board->IsSongPlaying();
	}

	void FShellSound::Silence()
	{
		const std::scoped_lock Locked(Lock);
		Leaving.reset();
		Board->Silence();
	}

	bool FShellSound::IsSongPlaying()
	{
		const std::scoped_lock Locked(Lock);
		return Board->IsSongPlaying();
	}

	void FShellSound::SetPace(EMusicPace Pace, bool bKeepsTempo)
	{
		const std::scoped_lock Locked(Lock);
		Board->SetPace(Pace, bKeepsTempo);
	}

	void FShellSound::StartEffect(uint8 Sound)
	{
		const std::scoped_lock Locked(Lock);
		Board->StartEffect(Sound);
	}

	void FShellSound::StartEffect(const FSoundStart& Start)
	{
		const std::scoped_lock Locked(Lock);
		Board->StartEffect(Start);
	}

	void FShellSound::FadeOut(const FSoundBoard::FFade& Fade)
	{
		const std::scoped_lock Locked(Lock);
		Board->FadeOut(Fade);
	}

	void FShellSound::Hold(bool bHolds)
	{
		const std::scoped_lock Locked(Lock);
		bHeld = bHolds;
	}

	void FShellSound::TurnMusic(bool bLouder)
	{
		const std::scoped_lock Locked(Lock);
		const bool bPlays = Board->IsSongPlaying();
		if (bLouder && Chosen.MusicVolume < FSoundOptions::MostVolume && !bPlays)
		{
			Board->StartSong();
		}
		if (!bLouder && Chosen.MusicVolume < VolumeStep && bPlays)
		{
			Board->Silence();
		}
		Chosen.MusicVolume = Turned(Chosen.MusicVolume, bLouder);
		Board->SetMusicVolume(VolumeOf(Chosen.MusicVolume));
	}

	void FShellSound::TurnEffects(bool bLouder)
	{
		const std::scoped_lock Locked(Lock);
		Chosen.EffectVolume = Turned(Chosen.EffectVolume, bLouder);
		SetEffectVolume();
	}

	void FShellSound::ToggleSong()
	{
		const std::scoped_lock Locked(Lock);
		if (Board->IsSongPlaying())
		{
			Board->Silence();
		}
		else
		{
			Board->StartSong();
		}
	}

	void FShellSound::Step()
	{
		if (!Leaving)
		{
			return;
		}
		const std::scoped_lock Locked(Lock);
		if (!Board->FadeOut(*Leaving))
		{
			Board->Silence();
			SetVolumes();
			Leaving.reset();
		}
	}

	void FShellSound::Render(std::span<int16> Out)
	{
		const std::scoped_lock Locked(Lock);
		if (bHeld)
		{
			std::ranges::fill(Out, int16{0});
			return;
		}
		RenderBoard(Out);
		for (const std::shared_ptr<IGuest>& Guest : Guests)
		{
			if (Guest != nullptr)
			{
				Guest->AddSound(Out);
			}
		}
		if (Annex != nullptr)
		{
			Annex->AddSound(Out);
		}
	}

	void FShellSound::RenderBoard(std::span<int16> Out)
	{
		if (!Chosen.bAsOnSoundCard)
		{
			Board->Render(Out);
			return;
		}
		// The card holds each of its samples until the next one comes.
		for (std::size_t Frame = 0; Frame + 1 < Out.size(); Frame += 2)
		{
			ToNext -= FMixing::OriginalRate;
			if (ToNext < 0)
			{
				Board->Render(Heard);
				ToNext += IGameShell::SoundRate;
			}
			Out[Frame] = Heard[0];
			Out[Frame + 1] = Heard[1];
		}
	}
}
