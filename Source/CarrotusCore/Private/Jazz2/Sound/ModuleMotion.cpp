#include "Jazz2/Sound/ModulePitch.h"
#include "Jazz2/Sound/ModulePlayer.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** Takes a line one small step on. */
		void Follow(FEnvelopeWalk& Walk, const FEnvelope& Line, bool bLetGo)
		{
			if (Walk.Time != Line.Points[Walk.Point].Time)
			{
				Walk.Value = static_cast<int16>(Walk.Value + Walk.Step);
				++Walk.Time;
				return;
			}
			if (Line.bLoops && Walk.Point == Line.LoopLast)
			{
				Walk.Point = Line.LoopFirst;
				Walk.Time = Line.Points[Walk.Point].Time;
				Walk.Value = Line.Points[Walk.Point].Value;
			}
			if (Line.bHolds && !bLetGo && Walk.Point == Line.Held)
			{
				Walk.Value = Line.Points[Line.Held].Value;
			}
			else if (Walk.Point < Line.Last)
			{
				const int32 Value = Line.Points[Walk.Point].Value;
				const FEnvelope::FPoint& Next = Line.Points[Walk.Point + std::size_t{1}];
				const int32 Time = Next.Time - Walk.Time;
				Walk.Value = static_cast<int16>(Time != 0 ? Value : Next.Value);
				Walk.Step = static_cast<int16>(Time != 0 ? (Next.Value - Value) / Time : 0);
				++Walk.Point;
			}
		}

		/** Takes a line's share away once the note is let go; false when none is left. */
		bool FadeOut(FEnvelopeWalk& Walk, const FEnvelope& Line)
		{
			if (!Line.bOn || Walk.Fade < Line.Fade)
			{
				Walk.Fade = 0;
				return false;
			}
			Walk.Fade = static_cast<uint16>(Walk.Fade - Line.Fade);
			return true;
		}

		uint16 Nearer(int32 From, int32 To, int32 Most)
		{
			return static_cast<uint16>(From + std::clamp(To - From, -Most, Most));
		}
	}

	void FModulePlayer::SmallStep()
	{
		for (FModuleChannel& Channel : Channels())
		{
			if (Channel.Voice.bSounds && Channel.Articulation != nullptr)
			{
				Move(Channel);
				Tremble(Channel);
			}
		}
	}

	void FModulePlayer::Move(FModuleChannel& Channel)
	{
		const FArticulation& Articulation = *Channel.Articulation;
		const bool bLetGo = Channel.Voice.bLetGo;
		if (Articulation.Volume.bOn)
		{
			Follow(Channel.VolumeWalk, Articulation.Volume, bLetGo);
		}
		else
		{
			Channel.VolumeWalk.Value = FEnvelopeWalk::Whole;
			Channel.VolumeWalk.Fade = FEnvelopeWalk::Whole;
		}
		const auto FollowOrRest = [bLetGo](FEnvelopeWalk& Walk, const FEnvelope& Line)
		{
			if (Line.bOn)
			{
				Follow(Walk, Line, bLetGo);
			}
			else
			{
				Walk.Value = 0;
				Walk.Fade = 0;
			}
		};
		FollowOrRest(Channel.PitchWalk, Articulation.Pitch);
		FollowOrRest(Channel.PanWalk, Articulation.Pan);
		if (bLetGo)
		{
			Channel.Voice.bSounds = FadeOut(Channel.VolumeWalk, Articulation.Volume);
			FadeOut(Channel.PitchWalk, Articulation.Pitch);
			FadeOut(Channel.PanWalk, Articulation.Pan);
		}
		Channel.Period = Nearer(Channel.Period, Channel.GlideTarget, Channel.GlideSpeed);
	}

	void FModulePlayer::Tremble(FModuleChannel& Channel)
	{
		constexpr int32 Loudest = 0x7fff;
		constexpr int32 WaveBits = 8;
		Channel.VibratoPhase = static_cast<uint16>(Channel.VibratoPhase + Channel.Vibrato.Speed);
		const int32 Swing = ModulePitch::WaveAt(Channel.Vibrato.Wave, Channel.VibratoPhase) * static_cast<int16>(Channel.Vibrato.Depth) >> WaveBits;
		const int32 Bend = Channel.PitchWalk.Value * Channel.PitchWalk.Fade >> 15;
		const int32 Period = std::clamp(Swing + Bend + Channel.Arpeggio + Channel.Period, 0, ModulePitch::Deepest);
		SetPeriodNow(Channel, static_cast<uint32>(Period));

		Channel.TremoloPhase = static_cast<uint16>(Channel.TremoloPhase + Channel.Tremolo.Speed);
		const int32 Beat = ModulePitch::WaveAt(Channel.Tremolo.Wave, Channel.TremoloPhase) * static_cast<int16>(Channel.Tremolo.Depth) >> WaveBits;
		Channel.VolumeNow = static_cast<uint16>(std::clamp(Beat + Channel.Volume, 0, Loudest));
	}
}
