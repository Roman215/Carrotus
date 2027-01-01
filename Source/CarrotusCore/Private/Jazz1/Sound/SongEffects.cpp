#include "Jazz1/Sound/SongPlayer.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint8 WholeVolume = 0x7f;
		constexpr uint8 UpperHalf = 0xf0;
		constexpr uint8 LowerHalf = 0x0f;

		constexpr uint16 HighestPeriod = 0x01c4;
		constexpr uint16 LowestPeriod = 0x0d60;

		/** Two numbers in one, of which a half that is 0 leaves the one from before. */
		uint8 Renew(uint8 Before, uint8 Parameter)
		{
			const int32 Upper = (Parameter & UpperHalf) != 0 ? Parameter & UpperHalf : Before & UpperHalf;
			const int32 Lower = (Parameter & LowerHalf) != 0 ? Parameter & LowerHalf : Before & LowerHalf;
			return static_cast<uint8>(Upper | Lower);
		}

		int8 MoveOn(int8 At, uint8 SpeedAndDepth)
		{
			return static_cast<int8>(At + (SpeedAndDepth >> 4) * 4);
		}

		/** How far out a wave is at one of its 32 steps, up to 255: a sine, a slope or a square. */
		int32 WaveAt(const FSongTables& Tables, int32 Shape, int32 Step, bool bFalling)
		{
			switch (Shape)
			{
			case 0:
				return Tables.Wave[static_cast<std::size_t>(Step)];
			case 1:
				return bFalling ? 0xff - Step * 8 : Step * 8;
			default:
				return 0xff;
			}
		}
	}

	/** What an effect does with the row itself. */
	FSongPlayer::FChange FSongPlayer::BeginEffect(FChannel& Channel, FChange Change, FVoiceMixer& Mixer)
	{
		const uint8 Parameter = Channel.Parameter;
		switch (Channel.Effect)
		{
		case ESongEffect::LouderOnce:
		case ESongEffect::SofterOnce:
			Change.Volume = SlideVolume(Channel, Channel.Effect == ESongEffect::LouderOnce);
			break;
		case ESongEffect::HigherOnce:
		case ESongEffect::LowerOnce:
			Change.Period = SlidePeriod(Channel, Channel.Effect == ESongEffect::HigherOnce);
			break;
		case ESongEffect::VibratoWave:
			Channel.Waves = static_cast<uint8>((Channel.Waves & UpperHalf) | Parameter);
			break;
		case ESongEffect::TremoloWave:
			Channel.Waves = static_cast<uint8>((Channel.Waves & LowerHalf) | Parameter << 4);
			break;
		case ESongEffect::Tune:
			Channel.Rate = Song->Tables.TunedRates[Parameter % Song->Tables.TunedRates.size()];
			break;
		case ESongEffect::Place:
			Channel.Place = static_cast<int8>(Parameter);
			break;
		case ESongEffect::StartWithin:
		case ESongEffect::StartWithinAgain:
			break;
		case ESongEffect::StrikeAgain:
			StrikeAgain(Channel, Mixer);
			break;
		case ESongEffect::Cut:
			Change = Cut(Channel, Change);
			break;
		case ESongEffect::Late:
			Change = StrikeLate(Channel, Change, Mixer);
			break;
		case ESongEffect::NextPattern:
			// The row it names is not heeded: the next pattern starts at its first.
			Jump = EJump::ToNextPattern;
			break;
		case ESongEffect::LoopRows:
			LoopRows(Parameter);
			break;
		case ESongEffect::HoldRow:
			Hold = Held == 0 ? Parameter : Hold;
			break;
		case ESongEffect::Speed:
			if (Parameter != 0)
			{
				TickOfRow = 0;
				Speed = Parameter;
			}
			break;
		case ESongEffect::Tempo:
			SetTempo(Parameter);
			break;
		default:
			Change.Period = Channel.Period;
			break;
		}
		return Change;
	}

	/** What an effect does in the ticks after the one a row starts with. */
	FSongPlayer::FChange FSongPlayer::ContinueEffect(FChannel& Channel, FVoiceMixer& Mixer)
	{
		FChange Change;
		switch (Channel.Effect)
		{
		case ESongEffect::Louder:
		case ESongEffect::LouderAgain:
			Change.Volume = SlideVolume(Channel, true);
			break;
		case ESongEffect::Softer:
			Change.Volume = SlideVolume(Channel, false);
			break;
		case ESongEffect::Higher:
		case ESongEffect::Lower:
			Change.Period = SlidePeriod(Channel, Channel.Effect == ESongEffect::Higher);
			break;
		case ESongEffect::Glide:
			Change.Period = Glide(Channel, Channel.Parameter);
			break;
		case ESongEffect::GlideLouder:
		case ESongEffect::GlideSofter:
			Change.Period = Glide(Channel, 0);
			Change.Volume = SlideVolume(Channel, Channel.Effect == ESongEffect::GlideLouder);
			break;
		case ESongEffect::Vibrato:
			Change.Period = Vibrate(Channel, Channel.Parameter);
			break;
		case ESongEffect::VibratoLouder:
		case ESongEffect::VibratoSofter:
			Change.Period = Vibrate(Channel, 0);
			Change.Volume = SlideVolume(Channel, Channel.Effect == ESongEffect::VibratoLouder);
			break;
		case ESongEffect::Tremolo:
			Change.Volume = Tremble(Channel);
			break;
		case ESongEffect::Arpeggio:
			Change.Period = Arpeggiate(Channel);
			break;
		case ESongEffect::StrikeAgain:
			StrikeAgain(Channel, Mixer);
			break;
		case ESongEffect::Cut:
			Change = Cut(Channel, Change);
			break;
		case ESongEffect::Late:
			Change = StrikeLate(Channel, Change, Mixer);
			break;
		default:
			break;
		}
		return Change;
	}

	uint8 FSongPlayer::SlideVolume(FChannel& Channel, bool bUp)
	{
		constexpr uint8 Up = 0x80;
		uint8 By = Channel.Parameter;
		if (By == 0)
		{
			By = Channel.VolumeSlide & WholeVolume;
			bUp = (Channel.VolumeSlide & Up) != 0;
		}
		if (bUp)
		{
			Channel.VolumeSlide = By | Up;
			Channel.Volume = std::min(static_cast<uint8>(Channel.Volume + By), WholeVolume);
		}
		else
		{
			Channel.VolumeSlide = By;
			const uint8 Volume = static_cast<uint8>(Channel.Volume - By);
			Channel.Volume = Volume > WholeVolume ? 0 : Volume;
		}
		return Channel.Volume;
	}

	uint16 FSongPlayer::SlidePeriod(FChannel& Channel, bool bUp)
	{
		const uint16 Period = static_cast<uint16>(bUp ? Channel.Period - Channel.Parameter : Channel.Period + Channel.Parameter);
		Channel.Period = bUp ? std::max(Period, HighestPeriod) : std::min(Period, LowestPeriod);
		return Channel.Period;
	}

	/** Goes a step towards the note asked for; 0 where it is reached. */
	uint16 FSongPlayer::Glide(FChannel& Channel, uint8 Parameter)
	{
		Channel.GlideStep = Parameter != 0 ? Parameter : Channel.GlideStep;
		const int32 Period = Channel.Period;
		const int32 To = Channel.GlideTo;
		if (Period == To)
		{
			return 0;
		}
		Channel.Period = static_cast<uint16>(
			Period < To ? std::min(Period + Channel.GlideStep, To) : std::max(Period - Channel.GlideStep, To));
		return Channel.Period;
	}

	uint16 FSongPlayer::Vibrate(FChannel& Channel, uint8 Parameter) const
	{
		constexpr int32 ShapeMask = 0x03;
		Channel.Vibrato = Renew(Channel.Vibrato, Parameter);
		const bool bFalling = Channel.VibratoAt < 0;
		const int32 Step = static_cast<uint8>(Channel.VibratoAt) >> 2 & 0x1f;
		const int32 Way = (Channel.Vibrato & LowerHalf) * 4 * WaveAt(Song->Tables, Channel.Waves & ShapeMask, Step, bFalling) >> 7;
		Channel.VibratoAt = MoveOn(Channel.VibratoAt, Channel.Vibrato);
		return static_cast<uint16>(bFalling ? Channel.Period - Way : Channel.Period + Way);
	}

	uint8 FSongPlayer::Tremble(FChannel& Channel) const
	{
		constexpr int32 ShapeMask = 0x03;
		Channel.Tremolo = Renew(Channel.Tremolo, Channel.Parameter);
		const int32 Step = static_cast<uint8>(Channel.TremoloAt) >> 2 & 0x1f;
		// Unlike a vibrato's, its slope never falls.
		const int32 Way = (Channel.Tremolo & LowerHalf) * WaveAt(Song->Tables, Channel.Waves >> 4 & ShapeMask, Step, false) >> 6;
		const int32 Volume = Channel.TremoloAt < 0 ? std::max(Channel.Volume - Way, 0) : Channel.Volume + Way;
		Channel.TremoloAt = MoveOn(Channel.TremoloAt, Channel.Tremolo);
		// Past the loudest it goes on to numbers that come out soft again.
		return static_cast<uint8>(Volume);
	}

	/** One of three notes in turn: the channel's own and two that are so many halftones above it. */
	uint16 FSongPlayer::Arpeggiate(const FChannel& Channel) const
	{
		constexpr int32 Octave = 12;
		const std::array<int32, 3> Halftones{0, Channel.Parameter >> 4, Channel.Parameter & LowerHalf};
		const int32 Above = (Channel.LastNote & LowerHalf) + Halftones[TickOfRow % 3];
		// The octave is put in and not added: from every second one the next is not reached.
		const int32 Note = (Channel.LastNote & UpperHalf) + Above % Octave | Above / Octave << 4;
		return PeriodOf(static_cast<uint8>(Note), Channel.Rate);
	}

	FSongPlayer::FChange FSongPlayer::Cut(FChannel& Channel, FChange Change) const
	{
		if (Channel.Parameter == TickOfRow)
		{
			Channel.Volume = 0;
			Change.Volume = 0;
		}
		return Change;
	}

	/** Starts the voice's sound over in the tick asked for. A new instrument is not taken up: the old one plays the new note. */
	FSongPlayer::FChange FSongPlayer::StrikeLate(const FChannel& Channel, FChange Change, FVoiceMixer& Mixer) const
	{
		const bool bNow = Channel.Parameter == TickOfRow && Channel.Note != 0;
		if (bNow)
		{
			Mixer.StartAgain(Channel.Voice, 0);
		}
		Change.Volume = bNow ? Channel.Volume : FChange::NoVolume;
		return Change;
	}

	void FSongPlayer::StrikeAgain(const FChannel& Channel, FVoiceMixer& Mixer) const
	{
		const bool bJustStarted = TickOfRow == 0 && Channel.Note != 0;
		if (Channel.Parameter != 0 && !bJustStarted && TickOfRow % Channel.Parameter == 0)
		{
			Mixer.StartAgain(Channel.Voice, 0);
		}
	}

	/** Without a count it marks the row the next one with a count goes back to. */
	void FSongPlayer::LoopRows(uint8 Count)
	{
		if (Count == 0)
		{
			LoopRow = Row;
			return;
		}
		LoopsLeft = LoopsLeft == 0 ? Count : static_cast<uint8>(LoopsLeft - 1);
		if (LoopsLeft != 0)
		{
			// The row counts as the one gone back to from now on, also for a channel that marks it.
			Row = LoopRow;
			Jump = EJump::ToLoop;
		}
	}
}
