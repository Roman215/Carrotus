#include "Jazz2/Sound/ModulePlayer.h"

#include "Jazz2/Sound/ModulePitch.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr uint8 BeforeFirst = 0xff;
		constexpr uint16 FullVolume = 0x7fff;

		/** Whether the note only gives the one that sounds a new aim, or comes later in the row. */
		bool KeepsOldNote(const FModuleChannel& Channel)
		{
			const auto Effect = static_cast<EModuleEffect>(Channel.Effect);
			return Effect == EModuleEffect::Glide || Effect == EModuleEffect::GlideAndVolume
				|| (Effect == EModuleEffect::Fine && static_cast<EFineEffect>(Channel.Parameter >> 4) == EFineEffect::Late);
		}
	}

	void FModulePlayer::SetModule(const FModule* NewModule)
	{
		*this = FModulePlayer(FramesInSecond);
		for (FModuleChannel& Channel : Voices)
		{
			Channel.Voice.bLetGo = true;
		}
		Module = NewModule;
		ChannelCount = Module != nullptr ? static_cast<std::size_t>(Module->ChannelCount) : 0;
		if (Module != nullptr)
		{
			// Its own are taken with its first entry.
			TicksInRow = UsualSpeed;
			TempoNow = UsualTempo;
		}
	}

	void FModulePlayer::Start()
	{
		bPlays = Module != nullptr;
		bHeard = bPlays;
	}

	void FModulePlayer::Pause()
	{
		bPlays = false;
		bHeard = false;
	}

	void FModulePlayer::GoToSecondEntry()
	{
		At.Entry = 0;
		bLeavesPattern = true;
	}

	void FModulePlayer::Tick()
	{
		if (bPlays && !GoOn())
		{
			NextPattern();
		}
	}

	/** Plays a tick; false once the pattern is over, or before the first. */
	bool FModulePlayer::GoOn()
	{
		++At.Tick;
		if (At.Tick < TicksInRow)
		{
			DoEffects();
			return Pattern != nullptr;
		}
		At.Tick = 0;
		if (RowsHeld != 0)
		{
			--RowsHeld;
		}
		else if (Pattern != nullptr)
		{
			PlayRow();
		}
		else
		{
			return false;
		}
		DoEffects();
		if (bLeavesPattern)
		{
			Pattern = nullptr;
		}
		return Pattern != nullptr;
	}

	void FModulePlayer::PlayRow()
	{
		for (FModuleChannel& Channel : Channels())
		{
			Channel.Vibrato.Speed = 0;
			Channel.Vibrato.Depth = 0;
			Channel.Tremolo.Speed = 0;
			Channel.Tremolo.Depth = 0;
			Channel.GlideSpeed = 0;
			Channel.Arpeggio = 0;
			Channel.Effect = 0;
			Channel.Parameter = 0;
		}
		// No pattern of the game's songs is left for a row the next one has not.
		At.RowsDone = At.RowsDone + RowsToSkip < Pattern->RowCount() ? At.RowsDone + RowsToSkip : 0;
		RowsToSkip = 0;
		for (const FModuleCell& Cell : Pattern->Row(At.RowsDone))
		{
			PlayCell(Cell);
		}
		++At.RowsDone;
		if (At.RowsDone == Pattern->RowCount())
		{
			Pattern = nullptr;
		}
	}

	void FModulePlayer::PlayCell(const FModuleCell& Cell)
	{
		FModuleChannel& Channel = Voices[Cell.Channel];
		if (Cell.bHasEffect)
		{
			Channel.Effect = Cell.Effect;
			Channel.Parameter = Cell.Parameter;
		}
		if (Cell.Instrument != 0)
		{
			Channel.Instrument = static_cast<uint8>(Cell.Instrument - 1);
			const auto Rewind = [](FEnvelopeWalk& Walk)
			{
				Walk.Time = 0;
				Walk.Point = 0;
				Walk.Fade = FEnvelopeWalk::Whole;
			};
			Rewind(Channel.VolumeWalk);
			Rewind(Channel.PitchWalk);
			Rewind(Channel.PanWalk);
			Channel.VolumeWalk.Value = 0;
			Channel.PitchWalk.Value = 0;
			Channel.PanWalk.Value = 0;
		}
		if (Cell.Note != 0)
		{
			PlayNote(Channel, Cell);
		}
		if (Cell.Instrument != 0 && Channel.Sample != nullptr)
		{
			Channel.Volume = Channel.Sample->Volume;
			Channel.VolumeNow = Channel.Volume;
		}
		if (Cell.Volume)
		{
			Channel.Volume = static_cast<uint16>(*Cell.Volume << 8);
			Channel.VolumeNow = Channel.Volume;
		}
	}

	void FModulePlayer::PlayNote(FModuleChannel& Channel, const FModuleCell& Cell)
	{
		if ((Cell.Note & FModuleCell::Release) != 0)
		{
			Channel.Voice.bLetGo = true;
			return;
		}
		Channel.Voice.bLetGo = false;
		Channel.Note = static_cast<uint8>(Cell.Note - 1);
		if (!KeepsOldNote(Channel))
		{
			Channel.Voice.bSounds = false;
			Strike(Channel, true);
		}
		Channel.GlideTarget = static_cast<uint16>(PeriodOf(Channel.Note, Channel.Rate));
	}

	/** Begins the channel's note with its instrument's sample; one that comes late in its row goes on along the old lines. */
	void FModulePlayer::Strike(FModuleChannel& Channel, bool bAnew)
	{
		if (Channel.Instrument >= Module->Instruments.size() || Module->Instruments[Channel.Instrument].Samples.empty())
		{
			return;
		}
		const FInstrument& Instrument = Module->Instruments[Channel.Instrument];
		Channel.Articulation = &Instrument.Articulation;
		const std::size_t Number = Channel.Voice.bLetGo ? 0 : Instrument.SampleOf[Channel.Note];
		if (Number >= Instrument.Samples.size())
		{
			return;
		}
		const FModuleSample& Sample = Instrument.Samples[Number];
		Channel.Sample = &Sample;
		if (Sample.Values.empty())
		{
			return;
		}
		FSampleVoice& Voice = Channel.Voice;
		Voice.Values = Sample.Values;
		Voice.bLoops = Sample.bLoops;
		Voice.bTurns = Sample.bTurns;
		Voice.bLoopsWhileHeld = Sample.bLoopsWhileHeld;
		Voice.LoopFrom = Sample.LoopStart;
		Voice.LoopTo = Sample.LoopEnd;
		Voice.MoveTo(0);
		Voice.bSounds = true;
		Channel.Rate = Sample.Rate;
		Channel.Pan = Sample.Pan.value_or(Channel.Pan);
		if (Sample.Articulation)
		{
			Channel.Articulation = &*Sample.Articulation;
		}

		constexpr uint8 KeepsPhase = 4;
		Channel.Vibrato = Channel.Articulation->Vibrato;
		Channel.Tremolo = Channel.Articulation->Tremolo;
		Channel.VibratoPhase = (Channel.Vibrato.Wave & KeepsPhase) != 0 ? Channel.VibratoPhase : uint16{0};
		Channel.TremoloPhase = (Channel.Tremolo.Wave & KeepsPhase) != 0 ? Channel.TremoloPhase : uint16{0};
		if (bAnew)
		{
			const auto Rewind = [](FEnvelopeWalk& Walk) { Walk = {0, Walk.Step, 0, 0, FEnvelopeWalk::Whole}; };
			Rewind(Channel.VolumeWalk);
			Rewind(Channel.PitchWalk);
			Rewind(Channel.PanWalk);
		}
		const uint32 Period = Voice.bLetGo ? 0 : PeriodOf(Channel.Note, Channel.Rate);
		Channel.Period = static_cast<uint16>(Period);
		SetPeriodNow(Channel, Period);
	}

	uint32 FModulePlayer::PeriodOf(int32 Note, uint32 Rate) const
	{
		return ModulePitch::PeriodOf(Module->bByPeriods, Note, Rate);
	}

	/** One of 0 leaves the voice as fast as it was. */
	void FModulePlayer::SetPeriodNow(FModuleChannel& Channel, uint32 Period)
	{
		Channel.PeriodNow = static_cast<uint16>(Period);
		if (Period != 0)
		{
			Channel.Voice.SetRate(ModulePitch::RateOf(Module->bByPeriods, Period, Channel.Rate), FramesInSecond);
		}
	}

	void FModulePlayer::NextPattern()
	{
		while (Pattern == nullptr)
		{
			bLeavesPattern = false;
			++At.Entry;
			At.RowsDone = 0;
			if (At.Entry == 0)
			{
				TicksInRow = Module->Speed;
				TempoNow = Module->Tempo;
				for (std::size_t Index = 0; Index < ChannelCount; ++Index)
				{
					Voices[Index].Pan = static_cast<uint16>(Module->Pans[Index] << 8);
				}
			}
			if (At.Entry >= Module->Order.size() || Module->Order[At.Entry] == FModule::End)
			{
				// A song that is over stands before its first row, should it be started again.
				bPlays = bLoops;
				At.Entry = BeforeFirst;
			}
			else if (Module->Order[At.Entry] != FModule::Skipped)
			{
				const FModulePattern& Next = Module->Patterns[Module->Order[At.Entry]];
				Pattern = Next.RowStarts.empty() ? nullptr : &Next;
			}
		}
	}

	FSideLevels FModuleChannel::Levels(int32 SongVolume) const
	{
		const auto Share = [](int32 Value, int32 Of) { return Value * Of >> 15; };
		int32 Loudness = Share(FullVolume, SongVolume);
		Loudness = Share(Loudness, VolumeWalk.Value);
		Loudness = Share(Loudness, VolumeWalk.Fade);
		Loudness = Share(Loudness, VolumeNow);
		const int32 Place = Pan & FPan::Mask;
		const int32 Room = FPan::Middle - std::abs(Place - FPan::Middle);
		const int32 Moved = Place + Share(Share(Room, PanWalk.Value), PanWalk.Fade);
		return LevelsAt(Loudness, Moved, (Pan & FPan::Around) != 0);
	}
}
