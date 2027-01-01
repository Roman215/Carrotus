#pragma once

#include "Support/MadeUpBytes.h"
#include "Support/XorShift32.h"

namespace Carrotus::Tests
{
	/** A sample's length and loop, in values. */
	struct FMadeUpWave
	{
		uint32 Count = 0;
		uint32 Start = 0;
		uint32 End = 0;
		bool bLoops = false;
		bool bWide = false;
		bool bTurns = false;

		uint32 Size() const { return bWide ? Count * 2 : Count; }
		/** For files that count in bytes. */
		uint32 Bytes(uint32 Values) const { return bWide ? Values * 2 : Values; }
	};

	/** Long enough that no effect starts it behind its loop: the original goes wrong there. */
	FMadeUpWave MakeWave(FXorShift32& Dice, bool bMayBeWide, bool bMayTurn);
	void AddValues(FBytes& Out, FXorShift32& Dice, const FMadeUpWave& Wave);

	struct FMadeUpEffect
	{
		uint32 Number = 0;
		uint32 Parameter = 0;
	};

	/**
	 * One as the Amiga's songs have them. None has a note come late, which without a note reads what the original's memory has behind the
	 * notes; and songs with loops that turn round start no sound within its sample, where the original goes wrong.
	 */
	FMadeUpEffect MakeAmigaEffect(FXorShift32& Dice, uint32 PatternCount, bool bTurns);
	/** A speed or a tempo that is not 0. */
	uint32 MakePace(FXorShift32& Dice);

	FBytes MakeMultiSong(FXorShift32& Dice);
	FBytes MakeComposerSong(FXorShift32& Dice);
	FBytes MakeOldScreamSong(FXorShift32& Dice);
	FBytes MakeFarandoleSong(FXorShift32& Dice);
	FBytes MakePolySong(FXorShift32& Dice);
	FBytes MakeUltraSong(FXorShift32& Dice);
	FBytes MakeFastSong(FXorShift32& Dice);
}
