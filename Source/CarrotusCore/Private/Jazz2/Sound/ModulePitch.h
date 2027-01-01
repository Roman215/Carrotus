#pragma once

#include "Foundation/Types.h"

/** Heights of notes, as the lengths of their waves or in steps of 256 to the semitone downwards. */
namespace Carrotus::Jazz2::ModulePitch
{
	/** The rate that sounds as high as the note is written. */
	inline constexpr uint32 MiddleRate = 8363;
	/** The deepest a note that moves can be. */
	inline constexpr int32 Deepest = 0x7800;

	/** Of a note counted from 0, played with a sample of the given rate; 0 where there is none. */
	uint32 PeriodOf(bool bByPeriods, int32 Note, uint32 SampleRate);
	/** Values a second for a period, which must not be 0. */
	uint32 RateOf(bool bByPeriods, uint32 Period, uint32 SampleRate);
	/** The period so many semitones higher. */
	int32 Raised(int32 Period, int32 Semitones);
	/** A sample's rate for one of the sixteen finer steps, the upper eight of which are lower than the middle. */
	uint32 TunedRate(int32 Step);
	/** A sample's rate that is to sound so many semitones, and 128ths of one, above the height its notes are written at. */
	uint32 RaisedRate(int32 Semitones, int32 Finer);
	/** The shape of a trembling, from -255 to 255; a whole one is 65536 long. */
	int32 WaveAt(uint8 Wave, uint16 Phase);
}
