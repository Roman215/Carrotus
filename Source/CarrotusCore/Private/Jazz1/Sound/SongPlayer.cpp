#include "Jazz1/Sound/SongPlayer.h"

#include <algorithm>
#include <utility>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint8 NoteOff = 0xff;
		constexpr uint8 WholeVolume = 0x7f;
	}

	void FSongPlayer::Start(const FSong& InSong)
	{
		*this = FSongPlayer();
		Song = &InSong;
		Row = -1;
		SetTempo(UsualTempo);
	}

	void FSongPlayer::SetTempo(uint8 Tempo)
	{
		TickRate = std::max(Tempo * 2 / 5, 1);
	}

	bool FSongPlayer::Tick(FVoiceMixer& Mixer)
	{
		if (++TickOfRow < Speed)
		{
			StepChannels(Mixer);
			return true;
		}
		TickOfRow = 0;
		++Row;
		if (Hold != 0)
		{
			Held = std::exchange(Hold, uint8{0});
		}
		if (Held != 0 && --Held != 0)
		{
			--Row;
		}
		if (!GoOn())
		{
			return false;
		}
		Held == 0 ? PlayRow(Mixer) : StepChannels(Mixer);
		return true;
	}

	/** Finds the row that is next; false at the song's end. */
	bool FSongPlayer::GoOn()
	{
		const EJump Way = std::exchange(Jump, EJump::None);
		if (Way == EJump::ToLoop)
		{
			// The row may have been marked in a longer pattern than this one.
			Row = std::min(LoopRow, Song->Patterns[Pattern].RowCount() - 1);
			return true;
		}
		if (Way == EJump::None && Row < EndRow)
		{
			return true;
		}
		Held = 0;
		return FollowOrder();
	}

	bool FSongPlayer::FollowOrder()
	{
		using EKind = FSongCommand::EKind;
		// A song that only jumps about has nothing to play.
		for (std::size_t Tries = 0; Tries <= Song->Commands.size() && Command < Song->Commands.size(); ++Tries)
		{
			const FSongCommand& Next = Song->Commands[Command++];
			FChannel& Channel = Channels[Next.Channel];
			switch (Next.Kind)
			{
			case EKind::End:
				return false;
			case EKind::Pattern:
				StartPattern(Next.Target, 0, Song->Patterns[Next.Target].RowCount());
				return true;
			case EKind::PartOfPattern:
				StartPattern(Next.Target, Next.Value, Next.Other);
				return true;
			case EKind::GoTo:
				Command = Next.Target;
				break;
			case EKind::Mute:
				Channel.Marks = static_cast<uint8>((Channel.Marks & ~FChannel::Muted) | Next.Other);
				break;
			case EKind::Speed:
				Speed = Next.Value;
				break;
			case EKind::Tempo:
				SetTempo(Next.Value);
				break;
			case EKind::Instruments:
				for (int32 Index = Next.First; Index < Next.End; ++Index)
				{
					WaveNumbers[static_cast<std::size_t>(Index)] = static_cast<uint8>(Next.FirstWave + (Index - Next.First) * Next.Stride);
				}
				break;
			case EKind::PlaceChannel:
				Channel.Place = static_cast<int8>(Next.Value);
				Channel.Marks = static_cast<uint8>((Channel.Marks & ~(FChannel::Around | FChannel::InTheMiddle)) | Next.Other);
				break;
			case EKind::ChannelVolume:
				Channel.WholeVolume = Next.Value;
				break;
			case EKind::Nothing:
				break;
			}
		}
		return false;
	}

	void FSongPlayer::StartPattern(uint16 Number, int32 FirstRow, int32 InEndRow)
	{
		Pattern = Number;
		const int32 Rows = Song->Patterns[Number].RowCount();
		Row = std::min(FirstRow, Rows - 1);
		EndRow = std::min(InEndRow, Rows);
	}

	void FSongPlayer::PlayRow(FVoiceMixer& Mixer)
	{
		for (FChannel& Channel : std::span(Channels).first(static_cast<std::size_t>(Song->ChannelCount)))
		{
			Channel.Note = 0;
			Channel.Effect = ESongEffect::None;
		}
		for (const FSongCell& Cell : Song->Patterns[Pattern].Row(Row))
		{
			FChannel& Channel = Channels[Cell.Channel];
			if (Channel.Voice == FVoiceMixer::NoVoice)
			{
				Channel.Voice = Mixer.Claim(EVoiceOwner::Song);
			}
			Hand(Channel, PlayCell(Channel, Cell, Mixer), Mixer);
		}
	}

	void FSongPlayer::StepChannels(FVoiceMixer& Mixer)
	{
		for (FChannel& Channel : std::span(Channels).first(static_cast<std::size_t>(Song->ChannelCount)))
		{
			Hand(Channel, ContinueEffect(Channel, Mixer), Mixer);
		}
	}

	FSongPlayer::FChange FSongPlayer::PlayCell(FChannel& Channel, const FSongCell& Cell, FVoiceMixer& Mixer)
	{
		const auto Has = [&](uint8 Field) { return (Cell.Fields & Field) != 0; };
		FChange Change;
		if (Has(FSongCell::HasNote))
		{
			Channel.Note = Cell.Note;
			Channel.LastNote = Cell.Note;
		}
		if (Has(FSongCell::HasInstrument))
		{
			Channel.Instrument = Cell.Instrument;
			Channel.Volume = WaveOf(Channel).Volume;
			Channel.Rate = WaveOf(Channel).Rate;
			Channel.VolumeSlide = 0;
			Change.Volume = Channel.Volume;
		}
		if (Has(FSongCell::HasVolume))
		{
			Channel.Volume = std::min(Cell.Volume, WholeVolume);
			Change.Volume = Channel.Volume;
		}
		Channel.Effect = Cell.Effect;
		if (Has(FSongCell::HasParameter))
		{
			Channel.Parameter = Cell.Parameter;
		}
		if (Channel.Effect == ESongEffect::StartWithin)
		{
			Channel.LastWithin = Cell.Within;
		}
		if (Channel.Note == NoteOff)
		{
			// The voice is not told, and rings on until something else sets its volume.
			Channel.Note = 0;
			Channel.LastNote = 0;
			Channel.Volume = 0;
		}
		return Channel.Note == 0 ? BeginEffect(Channel, Change, Mixer)
								 : StartNote(Channel, Change, Has(FSongCell::HasInstrument), Mixer);
	}

	FSongPlayer::FChange FSongPlayer::StartNote(FChannel& Channel, FChange Change, bool bNewInstrument, FVoiceMixer& Mixer)
	{
		switch (Channel.Effect)
		{
		case ESongEffect::Glide:
		case ESongEffect::GlideLouder:
		case ESongEffect::GlideSofter:
			Channel.GlideTo = PeriodOf(Channel.Note, Channel.Rate);
			return BeginEffect(Channel, Change, Mixer);
		case ESongEffect::Tune:
			Channel.Rate = Song->Tables.TunedRates[Channel.Parameter % Song->Tables.TunedRates.size()];
			break;
		default:
			break;
		}
		const FWave& Wave = WaveOf(Channel);
		if (!bNewInstrument)
		{
			// The instrument is taken up again, and the tuning just done is lost.
			Channel.Rate = Wave.Rate;
			Change.Volume = Channel.Volume;
		}
		Channel.Period = PeriodOf(Channel.Note, Channel.Rate);
		Change.Period = Channel.Period;
		if (Channel.Effect == ESongEffect::Late)
		{
			return StrikeLate(Channel, Change, Mixer);
		}
		constexpr uint8 VibratoFromZero = 0x04;
		constexpr uint8 TremoloFromZero = 0x40;
		Channel.VibratoAt = (Channel.Waves & VibratoFromZero) != 0 ? 0 : 1;
		Channel.TremoloAt = (Channel.Waves & TremoloFromZero) != 0 ? 0 : 1;
		const bool bWithin = Channel.Effect == ESongEffect::StartWithin || Channel.Effect == ESongEffect::StartWithinAgain;
		const FVoiceStart How{EVoiceOwner::Song, 0, Channel.Place, Channel.Spread(), 0, bWithin ? Channel.LastWithin : 0, Channel.Voice};
		Mixer.Stop(Channel.Voice);
		Channel.Voice = Mixer.Start(Wave, How);
		return BeginEffect(Channel, Change, Mixer);
	}

	const FWave& FSongPlayer::WaveOf(const FChannel& Channel) const
	{
		const std::size_t Number = WaveNumbers[Channel.Instrument];
		return Song->Waves[Number < Song->Waves.size() ? Number : 0];
	}

	uint16 FSongPlayer::PeriodOf(uint8 Note, uint32 Rate) const
	{
		constexpr uint32 Scale = 0x21000;
		const uint32 Lowest = Song->Tables.Periods[Note & 0x0f] * Scale;
		return static_cast<uint16>(Rate == 0 ? 0 : (Lowest >> (Note >> 4)) / Rate);
	}

	/** Passes on to a channel's voice what a tick has changed. */
	void FSongPlayer::Hand(const FChannel& Channel, const FChange& Change, FVoiceMixer& Mixer) const
	{
		constexpr uint32 RatePeriods = 0xdcb000;
		if (Change.Period != 0)
		{
			Mixer.SetVoiceRate(Channel.Voice, RatePeriods / Change.Period);
		}
		if (Change.Volume != FChange::NoVolume && (Channel.Marks & FChannel::Muted) == 0)
		{
			const int32 Share = static_cast<uint8>(Change.Volume << 1) * Channel.WholeVolume >> 8;
			Mixer.SetVoiceVolume(Channel.Voice, static_cast<uint8>((Share + (Share == 0 ? 0 : 1)) >> 1));
		}
	}
}
