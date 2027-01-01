#include "Jazz2/Sound/SoundStage.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 BlocksInSecond = 50;
		constexpr std::size_t OriginalEffects = 8;

		/** How far volumes go in a tick: when they are turned, and when all fades. */
		constexpr int32 TurningPace = 47;
		constexpr int32 FadingPace = 3;
	}

	void FVolumeFade::Aim(int32 Volume, int32 InPace)
	{
		Target = static_cast<int8>(std::min(Volume, Loudest));
		Pace = static_cast<int8>(Target <= Now ? -InPace : InPace);
	}

	void FVolumeFade::Step()
	{
		const int32 Way = Target - Now;
		if ((Way < 0 && Pace < Way) || (Way > 0 && Way < Pace))
		{
			Pace = static_cast<int8>(Way);
		}
		if (Way != 0)
		{
			Now = static_cast<int8>(Now + Pace);
		}
	}

	FSoundStage::FSoundStage(const FSoundMixing& InMixing)
		: Mixing(InMixing)
		, Rate(InMixing.bAsOriginal ? FSoundMixing::OriginalRate : InMixing.Rate)
		, Player(Rate)
		, Changer(FSoundMixing::OriginalRate, std::max(InMixing.Rate, FSoundMixing::OriginalRate))
		, EffectCount(InMixing.bAsOriginal ? OriginalEffects : MaxEffects)
	{
		// The first small step and the first tick come early.
		SmallStepLeft = Rate * One / 1000;
		TickLeft = Rate * One / 96;
		SetTickLength();
		BlockSize = std::clamp<std::size_t>(static_cast<std::size_t>(Rate / BlocksInSecond), 1, MaxBlockFrames) * 2;
		Given = BlockSize;
	}

	void FSoundStage::SetSamples(std::shared_ptr<const std::vector<FSample>> NewSamples)
	{
		SilenceEffects();
		Handles.fill({});
		Samples = std::move(NewSamples);
	}

	void FSoundStage::SetSong(std::shared_ptr<const FModule> NewSong, bool bLoops)
	{
		// To the original every effect is played by the first instrument, and falls silent when a song takes its own along.
		if (Song != nullptr && (Song->Instead != nullptr || Song->Instruments.front().bIsThere))
		{
			SilenceEffects();
		}
		const bool bIsOther = NewSong != nullptr && NewSong->Instead != nullptr;
		Other = bIsOther ? NewSong->Instead->Play(Rate, bLoops) : nullptr;
		bOtherPlays = false;
		Player.SetModule(bIsOther ? nullptr : NewSong.get());
		Player.SetLoops(bLoops);
		Song = std::move(NewSong);
		if (Mixing.bAsOriginal && Song != nullptr && !bIsOther)
		{
			// The volume kept in the song is put where the player's own was, too great by one, and comes back from there.
			MusicFade.Now = static_cast<int8>(Song->Volume);
		}
	}

	void FSoundStage::StartSong()
	{
		Player.Start();
		bOtherPlays = Other != nullptr;
		AimVolumes(TurningPace, true);
	}

	void FSoundStage::PauseSong()
	{
		Player.Pause();
		bOtherPlays = false;
	}

	void FSoundStage::SendSongBack()
	{
		Player.GoToSecondEntry();
	}

	FSideLevels FSoundStage::LevelsOf(const FEffect& Effect)
	{
		constexpr int32 Whole = 0x7fff;
		const auto Share = [](int32 Value, int32 Of) { return Value * Of >> 15; };
		// The original has more to multiply here that is whole for every effect, but takes a little away each time.
		const int32 Loudness = Share(Share(Share(Whole, Effect.Share), Whole), Whole);
		return LevelsAt(Share(Loudness, Effect.Volume), Effect.Pan, false);
	}

	/** One that is free, or else the one that began first. */
	std::size_t FSoundStage::FindEffect() const
	{
		std::size_t Oldest = 0;
		for (std::size_t Index = 0; Index < EffectCount; ++Index)
		{
			if (!EffectVoices[Index].Voice.bSounds)
			{
				return Index;
			}
			if (EffectVoices[Index].Since < EffectVoices[Oldest].Since)
			{
				Oldest = Index;
			}
		}
		return Oldest;
	}

	/** Takes a voice for a sound; MaxEffects if there is no such sound. */
	std::size_t FSoundStage::Begin(int32 Sample)
	{
		const auto Number = static_cast<std::size_t>(Sample);
		if (Samples == nullptr || Number >= Samples->size() || (*Samples)[Number].Values.empty())
		{
			return MaxEffects;
		}
		const FSample& Sound = (*Samples)[Number];
		const std::size_t Index = FindEffect();
		FEffect& Effect = EffectVoices[Index];
		Effect.Voice = {};
		Effect.Voice.Values = Sound.Values;
		Effect.Voice.LoopFrom = Sound.LoopStart;
		Effect.Voice.LoopTo = std::min(Sound.LoopEnd, static_cast<uint32>(Sound.Values.size()));
		Effect.Voice.bLoops = Sound.bLoops && Effect.Voice.LoopFrom < Effect.Voice.LoopTo;
		if (!Effect.Voice.bLoops)
		{
			Effect.Voice.LoopFrom = 0;
			Effect.Voice.LoopTo = 0;
		}
		Effect.Voice.bSounds = true;
		Effect.OwnRate = Sound.Rate;
		Effect.GameRate = Sound.GameRate;
		Effect.Since = Ticks;
		Effect.bWasUsed = true;
		return Index;
	}

	void FSoundStage::Set(FEffect& Effect, int32 InRate, int32 Volume, int32 Pan) const
	{
		constexpr int32 Whole = 0x7fff;
		const uint32 Wanted = InRate <= 0 ? Effect.OwnRate : Effect.GameRate == 0 ? static_cast<uint32>(InRate) : static_cast<uint32>(uint64{Effect.OwnRate} * static_cast<uint32>(InRate) / Effect.GameRate);
		Effect.Voice.SetRate(Wanted, Rate);
		Effect.Volume = std::min(Volume * Whole / SoundFullVolume, Whole);
		Effect.Pan = static_cast<uint16>(std::clamp(Pan * Whole / SoundFullVolume, 0, Whole));
	}

	void FSoundStage::Take(std::span<const FSoundOrder> Orders)
	{
		for (const FSoundOrder& Order : Orders)
		{
			FHandle& Handle = Handles[static_cast<std::size_t>(Order.Voice) % MaxHandles];
			if (Order.Kind == FSoundOrder::EKind::Starts)
			{
				const std::size_t Index = Begin(Order.Sample);
				Handle = {Order.Voice, Index};
				if (Index != MaxEffects)
				{
					Set(EffectVoices[Index], Order.Rate, Order.Volume, Order.Pan);
				}
			}
			else if (Handle.Order == Order.Voice && Order.Voice != 0 && Handle.Voice != MaxEffects)
			{
				// Another sound may have the voice by now, and is changed or stopped in place of the old one.
				FEffect& Effect = EffectVoices[Handle.Voice];
				if (Order.Kind == FSoundOrder::EKind::Changes)
				{
					Set(Effect, Order.Rate, Order.Volume, Order.Pan);
				}
				else
				{
					Effect.Voice.bSounds = false;
				}
			}
		}
	}

	void FSoundStage::Play(int32 Sample, int32 Volume, int32 Pan)
	{
		const std::size_t Index = Begin(Sample);
		if (Index != MaxEffects)
		{
			Set(EffectVoices[Index], 0, Volume, Pan);
		}
	}

	void FSoundStage::SilenceEffects()
	{
		for (FEffect& Effect : EffectVoices)
		{
			Effect.Voice = {};
		}
	}

	void FSoundStage::AimVolumes(int32 Pace, bool bHeard)
	{
		MusicFade.Aim(bHeard ? MusicVolume : 0, Pace);
		EffectFade.Aim(bHeard ? EffectVolume : 0, Pace);
	}

	void FSoundStage::SetVolumes(uint8 Music, uint8 Effects)
	{
		MusicVolume = Music;
		EffectVolume = Effects;
		AimVolumes(TurningPace, true);
	}

	void FSoundStage::BeginScene()
	{
		MusicFade = {};
		EffectFade = {};
		SetTickLength();
		Player.Start();
		bOtherPlays = Other != nullptr;
		FadeIn();
	}

	void FSoundStage::FadeIn()
	{
		AimVolumes(FadingPace, true);
	}

	void FSoundStage::FadeOut()
	{
		AimVolumes(FadingPace, false);
	}
}
