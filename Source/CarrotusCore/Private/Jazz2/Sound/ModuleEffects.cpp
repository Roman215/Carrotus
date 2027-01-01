#include "Jazz2/Sound/ModulePitch.h"
#include "Jazz2/Sound/ModulePlayer.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr uint8 LowHalf = 0x0f;
		constexpr int32 LoudnessStep = 0x200;

		int32 Low(uint8 Parameter) { return Parameter & LowHalf; }
		int32 High(uint8 Parameter) { return Parameter >> 4; }

		void ChangeVolume(FModuleChannel& Channel, int32 Steps)
		{
			constexpr int32 Loudest = 0x7fff;
			Channel.VolumeNow = static_cast<uint16>(std::clamp(Channel.VolumeNow + Steps * LoudnessStep, 0, Loudest));
			Channel.Volume = Channel.VolumeNow;
		}

		/** A parameter up to 15 makes it softer, a higher one louder by its upper half. */
		void SlideVolume(FModuleChannel& Channel)
		{
			ChangeVolume(Channel, High(Channel.Parameter) != 0 ? High(Channel.Parameter) : -int32{Channel.Parameter});
		}

		void SetPanOf(FModuleChannel& Channel)
		{
			constexpr int32 LastPlace = 0x80;
			constexpr int32 Middle = 0x40;
			constexpr int32 AroundFirst = LastPlace + 4;
			constexpr int32 AroundLast = 0xc4;
			constexpr int32 Highest = 0x7f;
			constexpr int32 PlaceBits = 8;
			int32 Place = Channel.Parameter;
			if (Place > LastPlace)
			{
				Place = Place < AroundFirst || Place > AroundLast ? Middle : std::min((Place - AroundFirst) * 2, Highest);
				Place |= FPan::Around >> PlaceBits;
			}
			Channel.Pan = static_cast<uint16>(Place << PlaceBits);
		}

		/** Keeps either half of a parameter that is not 0 for the rows after. */
		void Remember(uint8& Memory, uint8 Parameter)
		{
			const int32 Lower = Low(Parameter) != 0 ? Low(Parameter) : Low(Memory);
			const int32 Upper = High(Parameter) != 0 ? High(Parameter) : High(Memory);
			Memory = static_cast<uint8>(Upper << 4 | Lower);
		}

		void SetTremble(FTremble& Tremble, uint8 Memory, int32 DepthBits)
		{
			constexpr int32 SpeedBits = 6;
			Tremble.Depth = static_cast<uint16>(Low(Memory) << DepthBits);
			Tremble.Speed = static_cast<uint16>(High(Memory) << SpeedBits);
		}
	}

	void FModulePlayer::DoEffects()
	{
		for (FModuleChannel& Channel : Channels())
		{
			if (Channel.Effect != 0 || Channel.Parameter != 0)
			{
				DoEffect(Channel);
			}
		}
	}

	void FModulePlayer::DoEffect(FModuleChannel& Channel)
	{
		constexpr int32 VibratoDepthBits = 5;
		constexpr int32 TremoloDepthBits = 11;
		const uint8 Parameter = Channel.Parameter;
		const bool bFirst = At.Tick == 0;
		const auto Kind = static_cast<EModuleEffect>(Channel.Effect & LowHalf);
		switch (Kind)
		{
		case EModuleEffect::Arpeggio:
			if (!bFirst)
			{
				const int32 Third = At.Tick % 3;
				const int32 Semitones = Third == 0 ? 0 : Third == 1 ? High(Parameter) : Low(Parameter);
				Channel.Arpeggio = static_cast<int16>(ModulePitch::Raised(Channel.Period, Semitones) - Channel.Period);
			}
			break;
		case EModuleEffect::Higher:
		case EModuleEffect::Lower:
			if (!bFirst)
			{
				Channel.GlideSpeed = Parameter;
				Channel.GlideTarget = Kind == EModuleEffect::Higher ? Module->LeastPeriod : Module->MostPeriod;
			}
			break;
		case EModuleEffect::Glide:
			if (bFirst)
			{
				Channel.GlideMemory = Parameter != 0 ? Parameter : Channel.GlideMemory;
			}
			else
			{
				Channel.GlideSpeed = Channel.GlideMemory;
			}
			break;
		case EModuleEffect::Vibrato:
			if (bFirst)
			{
				Remember(Channel.VibratoMemory, Parameter);
			}
			else
			{
				SetTremble(Channel.Vibrato, Channel.VibratoMemory, VibratoDepthBits);
			}
			break;
		case EModuleEffect::GlideAndVolume:
			if (!bFirst)
			{
				SlideVolume(Channel);
				Channel.GlideSpeed = Channel.GlideMemory;
			}
			break;
		case EModuleEffect::VibratoAndVolume:
			if (!bFirst)
			{
				SlideVolume(Channel);
				SetTremble(Channel.Vibrato, Channel.VibratoMemory, VibratoDepthBits);
			}
			break;
		case EModuleEffect::Tremolo:
			if (bFirst)
			{
				Remember(Channel.TremoloMemory, Parameter);
			}
			else
			{
				SetTremble(Channel.Tremolo, Channel.TremoloMemory, TremoloDepthBits);
			}
			break;
		case EModuleEffect::Pan:
			if (bFirst)
			{
				SetPanOf(Channel);
			}
			break;
		case EModuleEffect::StartWithin:
			if (bFirst)
			{
				constexpr uint32 Unit = 0x100;
				Channel.StartMemory = Parameter != 0 ? Parameter : Channel.StartMemory;
				if (!Channel.Voice.Values.empty())
				{
					Channel.Voice.MoveTo(std::min(Channel.StartMemory * Unit, static_cast<uint32>(Channel.Voice.Values.size() - 1)));
				}
			}
			break;
		case EModuleEffect::SlideVolume:
			if (!bFirst)
			{
				SlideVolume(Channel);
			}
			break;
		case EModuleEffect::GoTo:
			if (bFirst && RowsHeld == 0)
			{
				GoTo(Parameter);
			}
			break;
		case EModuleEffect::Volume:
			if (bFirst)
			{
				constexpr int32 Loudest = 0x7fff;
				Channel.VolumeNow = static_cast<uint16>(std::min(Parameter << 8, Loudest));
				Channel.Volume = Channel.VolumeNow;
			}
			break;
		case EModuleEffect::NextPattern:
			if (bFirst && RowsHeld == 0)
			{
				// The row's number is written in two decimal digits.
				bLeavesPattern = true;
				RowsToSkip = High(Parameter) * 10 + Low(Parameter);
			}
			break;
		case EModuleEffect::Fine:
			DoFineEffect(Channel);
			break;
		case EModuleEffect::Pace:
			if (bFirst)
			{
				SetPace(Parameter);
			}
			break;
		}
	}

	void FModulePlayer::DoFineEffect(FModuleChannel& Channel)
	{
		constexpr uint8 WaveMask = 7;
		const int32 Amount = Low(Channel.Parameter);
		const bool bFirst = At.Tick == 0;
		switch (static_cast<EFineEffect>(High(Channel.Parameter)))
		{
		case EFineEffect::Higher:
		case EFineEffect::Lower:
			Channel.GlideSpeed = static_cast<uint16>(bFirst ? Amount : 0);
			if (bFirst)
			{
				const bool bHigher = High(Channel.Parameter) == static_cast<int32>(EFineEffect::Higher);
				Channel.GlideTarget = bHigher ? Module->LeastPeriod : Module->MostPeriod;
			}
			break;
		case EFineEffect::VibratoWave:
			Channel.Vibrato.Wave = static_cast<uint8>(Amount & WaveMask);
			break;
		case EFineEffect::Tune:
			Channel.Rate = ModulePitch::TunedRate(Amount);
			break;
		case EFineEffect::LoopRows:
			if (bFirst && RowsHeld == 0 && !bLeavesPattern)
			{
				LoopRows(static_cast<uint8>(Amount));
			}
			break;
		case EFineEffect::TremoloWave:
			Channel.Tremolo.Wave = static_cast<uint8>(Amount & WaveMask);
			break;
		case EFineEffect::Pan:
			Channel.Pan = static_cast<uint16>(Amount << 11);
			break;
		case EFineEffect::StrikeAgain:
			if (Amount != 0 && At.Tick % Amount == 0)
			{
				Channel.Voice.MoveTo(0);
			}
			break;
		case EFineEffect::LouderOnce:
		case EFineEffect::SofterOnce:
			if (bFirst)
			{
				const bool bLouder = High(Channel.Parameter) == static_cast<int32>(EFineEffect::LouderOnce);
				ChangeVolume(Channel, bLouder ? Amount : -Amount);
			}
			break;
		case EFineEffect::Cut:
			if (At.Tick > Amount)
			{
				Channel.Volume = 0;
				Channel.VolumeNow = 0;
			}
			break;
		case EFineEffect::Late:
			if (At.Tick == Amount)
			{
				Strike(Channel, false);
			}
			break;
		case EFineEffect::HoldRow:
			if (bFirst)
			{
				RowsHeld = static_cast<uint8>(Amount);
			}
			Channel.Effect = 0;
			Channel.Parameter = 0;
			break;
		default:
			break;
		}
	}

	/** Back in the order only goes a song that may play for ever. */
	void FModulePlayer::GoTo(uint8 Entry)
	{
		if (Entry < Module->Order.size() && (bLoops || At.Entry < Entry))
		{
			At.Entry = static_cast<uint8>(Entry - 1);
			bLeavesPattern = true;
		}
	}

	/** 0 marks the row, any other number goes back to it so many times. */
	void FModulePlayer::LoopRows(uint8 Times)
	{
		if (Times == 0)
		{
			LoopRow = At.RowsDone - 1;
			return;
		}
		LoopsLeft = LoopsLeft == 0 ? Times : static_cast<uint8>(LoopsLeft - 1);
		if (LoopsLeft != 0)
		{
			--At.Entry;
			RowsToSkip = LoopRow;
			bLeavesPattern = true;
		}
	}

	void FModulePlayer::SetPace(uint8 Parameter)
	{
		constexpr uint8 MostTicks = 0x20;
		if (Parameter == 0)
		{
			bPlays = false;
		}
		else if (Parameter > MostTicks)
		{
			TempoNow = Parameter;
		}
		else
		{
			TicksInRow = Parameter;
		}
	}
}
