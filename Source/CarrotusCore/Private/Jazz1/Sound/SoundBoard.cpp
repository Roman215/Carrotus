#include "Jazz1/Sound/SoundBoard.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int8 LeftEnd = -127;
		constexpr int8 RightEnd = 127;

		/** The original's sounds without a place of their own are a little to the right. */
		constexpr int8 NoPlace = 7;

		int8 PlaceOf(int32 Column)
		{
			constexpr int32 PastTheRight = 83;
			constexpr int32 MiddleColumn = 41;
			if (Column < 0)
			{
				return LeftEnd;
			}
			return Column < PastTheRight ? static_cast<int8>((Column - MiddleColumn) * 3) : RightEnd;
		}

		uint8 TakeFrom(uint8 Volume, uint8 Amount)
		{
			return Volume > Amount ? static_cast<uint8>(Volume - Amount) : uint8{1};
		}
	}

	FSoundBoard::FSoundBoard(const FMixing& InMixing) : Mixing(InMixing), Mixer(InMixing)
	{
		constexpr std::size_t BlocksInASecond = 70;
		BlockSize = std::clamp<std::size_t>(static_cast<std::size_t>(Mixing.Rate) / BlocksInASecond, 1, FVoiceMixer::MaxFrames) * 2;
		Given = BlockSize;
		Slots.fill(FVoiceMixer::NoVoice);
		LastVoices.fill(FVoiceMixer::NoVoice);
		Mixer.SetVoiceCount(Mixing.Voices != 0 ? Mixing.Voices : FSong::UsualVoices);
		Turn(MusicVolume, EffectVolume);
	}

	void FSoundBoard::SetSong(std::shared_ptr<const FSong> NewSong)
	{
		StopSong();
		Mixer.Forget(EVoiceOwner::Song);
		Song = std::move(NewSong);
	}

	void FSoundBoard::SetSounds(std::shared_ptr<const FSoundSet> NewSounds)
	{
		Mixer.Forget(EVoiceOwner::Effect);
		Sounds = std::move(NewSounds);
		Slots.fill(FVoiceMixer::NoVoice);
		Slot = 0;
		LastVoices.fill(FVoiceMixer::NoVoice);
	}

	void FSoundBoard::StartSong()
	{
		StopSong();
		Slot = 0;
		Turn(MusicVolume, EffectVolume);
		if (Song != nullptr)
		{
			Mixer.SetVoiceCount(Mixing.Voices != 0 ? Mixing.Voices : Song->Voices);
			if (Song->Instead != nullptr)
			{
				Other = Song->Instead->Play(Mixing.Rate, true);
				bSongPlays = true;
				return;
			}
			Player.Start(*Song);
			OwnRate.reset();
			bSongPlays = true;
			FramesToTick = 0;
		}
	}

	void FSoundBoard::StopSong()
	{
		bSongPlays = false;
		Other.reset();
		Mixer.StopAll(EVoiceOwner::Song);
	}

	void FSoundBoard::SetPace(EMusicPace Pace, bool bKeepsTempo)
	{
		constexpr uint8 FastTempo = 160;
		if (Other != nullptr)
		{
			return;
		}
		if (Pace == EMusicPace::Fast)
		{
			OwnRate = OwnRate.value_or(Player.TicksInASecond());
			Player.SetTempo(FastTempo);
		}
		else if (const std::optional<int32> Own = std::exchange(OwnRate, std::nullopt); !bKeepsTempo)
		{
			Player.SetTempo(FSongPlayer::UsualTempo);
		}
		else if (Own)
		{
			Player.SetRate(*Own);
		}
		else
		{
			return;
		}
		FramesToTick = 0;
	}

	void FSoundBoard::StartEffect(uint8 Sound)
	{
		Begin(Sound);
	}

	void FSoundBoard::StartEffect(uint8 Sound, int32 Place)
	{
		Mixer.SetVoicePlace(Begin(Sound), PlaceOf(Place));
	}

	void FSoundBoard::StartEffect(const FSoundStart& Start)
	{
		const uint8 Voice = Begin(Start.Sound, Start.Who);
		if (Start.Place != FSoundStart::NoPlace)
		{
			Mixer.SetVoicePlace(Voice, PlaceOf(Start.Place));
		}
	}

	/** Starts a sound in the next slot and says which voice it has. */
	uint8 FSoundBoard::Begin(uint8 Sound, std::optional<std::size_t> Who)
	{
		if (Sounds == nullptr || Sound == 0 || Sound > FSoundSet::Count)
		{
			return FVoiceMixer::NoVoice;
		}
		Slot = (Slot + 1) % EffectSlots;
		// A song that started anew since may have this voice by now, and loses a note.
		Mixer.Stop(Slots[Slot]);
		const std::size_t Index = Sound - std::size_t{1};
		const FWave& Wave = Who ? Sounds->WaveFor(Index, *Who) : Sounds->Waves[Index];
		uint8& LastVoice = LastVoices[Index];
		const uint8 Voice = Mixer.Start(Wave, {EVoiceOwner::Effect, Wave.Volume, NoPlace, ESpread::Placed, Wave.Rate, 0, LastVoice});
		LastVoice = Voice;
		Slots[Slot] = Voice;
		return Voice;
	}

	void FSoundBoard::Silence()
	{
		StopSong();
		Mixer.StopAll(EVoiceOwner::Effect);
		for (const uint8 Voice : Slots)
		{
			Mixer.Stop(Voice);
		}
	}

	void FSoundBoard::SetMusicVolume(uint8 Volume)
	{
		MusicVolume = Volume;
		Turn(MusicVolume, EffectsNow);
	}

	void FSoundBoard::SetEffectVolume(uint8 Volume)
	{
		EffectVolume = Volume;
		Turn(MusicNow, EffectVolume);
	}

	bool FSoundBoard::FadeOut(const FFade& Fade)
	{
		Turn(TakeFrom(MusicNow, Fade.Music), TakeFrom(EffectsNow, Fade.Effects));
		return MusicNow > 1;
	}

	void FSoundBoard::Turn(uint8 Music, uint8 Effects)
	{
		MusicNow = Music;
		EffectsNow = Effects;
		Mixer.SetVolume(EVoiceOwner::Song, MusicNow);
		Mixer.SetVolume(EVoiceOwner::Effect, EffectsNow);
	}

	/** A recording is as loud as it is itself where the music is turned up all the way. */
	void FSoundBoard::AddOther(std::span<int16> Out)
	{
		constexpr int32 Loudest = 0xff;
		const std::span<int16> Next = std::span(OtherBlock).first(Out.size());
		const bool bGoesOn = Other->Next(Next);
		std::ranges::transform(Out, Next, Out.begin(), [this](int16 Effects, int16 Music) {
			return static_cast<int16>(std::clamp(Effects + Music * MusicNow / Loudest, -0x8000, 0x7fff));
		});
		if (!bGoesOn)
		{
			StopSong();
		}
	}

	void FSoundBoard::MakeBlock()
	{
		std::span<int16> Left = std::span(Block).first(BlockSize);
		if (Other != nullptr)
		{
			Mixer.Mix(Left);
			AddOther(Left);
			Given = 0;
			return;
		}
		while (!Left.empty())
		{
			if (bSongPlays && FramesToTick == 0)
			{
				if (Player.Tick(Mixer))
				{
					FramesToTick = static_cast<std::size_t>(Mixing.Rate / Player.TicksInASecond());
				}
				else
				{
					StopSong();
				}
			}
			const std::size_t Frames = bSongPlays ? std::min(Left.size() / 2, FramesToTick) : Left.size() / 2;
			Mixer.Mix(Left.first(Frames * 2));
			Left = Left.subspan(Frames * 2);
			FramesToTick -= bSongPlays ? Frames : 0;
		}
		Given = 0;
	}

	void FSoundBoard::Render(std::span<int16> Out)
	{
		while (!Out.empty())
		{
			if (Given == BlockSize)
			{
				MakeBlock();
			}
			const std::size_t Count = std::min(Out.size(), BlockSize - Given);
			std::copy_n(Block.begin() + static_cast<std::ptrdiff_t>(Given), Count, Out.begin());
			Given += Count;
			Out = Out.subspan(Count);
		}
	}
}
