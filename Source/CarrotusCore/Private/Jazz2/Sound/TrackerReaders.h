#pragma once

#include "Jazz2/Formats/ByteReader.h"
#include "Jazz2/Sound/InstrumentReader.h"
#include "Jazz2/Sound/Module.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	// Music of other kinds than the game's own. Each reader makes of it what the game's player does, and no more: much of what these
	// kinds can do is lost on it.

	/** .it, of Impulse Tracker. */
	TResult<FModule> ReadImpulseSong(std::span<const uint8> Bytes);
	/** .s3m, of Scream Tracker 3. */
	TResult<FModule> ReadScreamSong(std::span<const uint8> Bytes);
	/** .mod, as it came from the Amiga; the tuning is the game's. */
	TResult<FModule> ReadAmigaSong(std::span<const uint8> Bytes, const FAmigaTuning& Tuning);
	/** .mtm, of MultiTracker, tuned like .mod. */
	TResult<FModule> ReadMultiSong(std::span<const uint8> Bytes, const FAmigaTuning& Tuning);
	/** .xm, of FastTracker 2. */
	TResult<FModule> ReadFastSong(std::span<const uint8> Bytes);
	/** .669, of Composer 669. */
	TResult<FModule> ReadComposerSong(std::span<const uint8> Bytes);
	/** .stm, of Scream Tracker 2. */
	TResult<FModule> ReadOldScreamSong(std::span<const uint8> Bytes);
	/** .ptm, of PolyTracker. */
	TResult<FModule> ReadPolySong(std::span<const uint8> Bytes);
	/** .far, of Farandole Composer. */
	TResult<FModule> ReadFarandoleSong(std::span<const uint8> Bytes);
	/** .ult, of UltraTracker. */
	TResult<FModule> ReadUltraSong(std::span<const uint8> Bytes);

	/** Between which a note can be slid. */
	struct FPeriodLimits
	{
		uint16 Least = 0;
		uint16 Most = 0;
	};
	inline constexpr FPeriodLimits AmigaLimits{0x716, 0x3580};
	inline constexpr FPeriodLimits WideLimits{0x1c5, 0xff00};

	/** As many instruments, and samples, as a cell can call for; a file that says it has more is damaged. */
	inline constexpr std::size_t MostInstruments = 255;

	/** Where songs that only know two sides have them. */
	inline constexpr uint8 PanLeft = 0x1a;
	inline constexpr uint8 PanMiddle = 0x40;
	inline constexpr uint8 PanRight = 0x66;

	/** Volumes that go up to 64 are doubled, and the uppermost is cut. */
	constexpr uint8 DoubledVolume(uint8 Volume) { return static_cast<uint8>(Volume < 0x40 ? Volume * 2 : 0x7f); }
	/** The same for a sample's own, in 512ths of it. */
	constexpr uint16 WideVolume(uint8 Volume) { return static_cast<uint16>(Volume < 0x40 ? Volume << 9 : 0x7fff); }

	/** A song without a cell yet, for the kinds whose files do not say how high and how low notes can go. */
	FModule BeginSong(bool bByPeriods, uint8 Speed, uint8 Tempo);

	/** What stands from a place on, nothing if that is not in the file. */
	inline std::span<const uint8> From(std::span<const uint8> Bytes, std::size_t Place) { return Bytes.subspan(std::min(Place, Bytes.size())); }
	/** Up to where the song is over. */
	std::vector<uint8> ReadOrder(FByteReader& Reader, std::size_t Size);
	/** Up to the entry Last, of a list that is always of one size. */
	std::vector<uint8> ReadFixedOrder(FByteReader& Reader, std::size_t Size, uint8 Last);

	/** The original reads each pattern over the one before: what one lacks that is shorter than it should be is still there from that. */
	class FPatternRoom
	{
	public:
		explicit FPatternRoom(std::size_t Size) : Bytes(Size) {}

		FByteReader Put(std::span<const uint8> Pattern)
		{
			std::ranges::copy(Pattern.first(std::min(Pattern.size(), Bytes.size())), Bytes.begin());
			return FByteReader(Bytes);
		}
		/** The next Size bytes, or as many as are left: a pattern may say it is longer than the file. */
		FByteReader PutNext(const FByteReader& Reader, std::size_t Size) { return Put(Reader.Rest().first(std::min(Size, Reader.Rest().size()))); }

	private:
		std::vector<uint8> Bytes;
	};

	/** Puts a cell at the end of a pattern, unless it says nothing; the song has as many channels as there are cells for. */
	void AddCell(FModule& Module, FModulePattern& Pattern, FModuleCell Cell);
	inline void BeginRow(FModulePattern& Pattern) { Pattern.RowStarts.push_back(static_cast<uint32>(Pattern.Cells.size())); }

	/** The one sample of an instrument, which is all there is to one in most kinds, and what its values are like. */
	struct FLoneSample
	{
		FModuleSample Sample;
		FSampleForm Form;
	};
	/** Turns a length and a loop that are told in bytes into numbers of values. */
	void CountInValues(FSampleForm& Form);
	/** Adds a sample to an instrument and takes its values, which are the next in the file; false if they are not all there. */
	bool FillInstrument(FInstrument& Instrument, FLoneSample& Lone, FByteReader& Reader);
	/** Adds an instrument for each sample; their values stand one after another. */
	bool AddInstruments(FModule& Module, std::span<FLoneSample> Samples, FByteReader& Reader);
	/** Gives lines the points they reach behind the tenth. */
	void PutPointsBehind(FArticulation& Lines, std::size_t SampleCount);

	/** The effects of .s3m and .it go by letters, A being 1. */
	enum class ELetter : uint8
	{
		Speed = 1,
		GoTo,
		NextPattern,
		SlideVolume,
		Lower,
		Higher,
		Glide,
		Vibrato,
		Arpeggio = 10,
		VibratoAndVolume,
		GlideAndVolume,
		StartWithin = 15,
		StrikeAgain = 17,
		Tremolo,
		Special,
		Tempo,
		FineVibrato,
		Pan = 24,
	};

	/**
	 * Gives a cell the effect that comes nearest to a letter's. Slides whose parameter is 0 go on as Kept says, which is one number
	 * for all of a channel's.
	 */
	void PutLetterEffect(FModuleCell& Cell, ELetter Letter, uint8 Parameter, uint8& Kept);
}
