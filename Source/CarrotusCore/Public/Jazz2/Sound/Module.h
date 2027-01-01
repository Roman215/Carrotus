#pragma once

#include "Foundation/Result.h"
#include "Foundation/Types.h"
#include "Jazz2/Formats/ProgramTables.h"

#include <array>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace Carrotus::Sound
{
	class IOtherSong;
}

namespace Carrotus::Jazz2
{
	/** What a channel's cell asks for besides a note. "Once" is with the row, the others in every tick after it. */
	enum class EModuleEffect : uint8
	{
		Arpeggio = 0x0,
		Higher = 0x1,
		Lower = 0x2,
		Glide = 0x3,
		Vibrato = 0x4,
		GlideAndVolume = 0x5,
		VibratoAndVolume = 0x6,
		Tremolo = 0x7,
		Pan = 0x8,
		StartWithin = 0x9,
		SlideVolume = 0xa,
		GoTo = 0xb,
		Volume = 0xc,
		NextPattern = 0xd,
		/** The upper half of its parameter says which of EFineEffect. */
		Fine = 0xe,
		Pace = 0xf,
	};

	enum class EFineEffect : uint8
	{
		Higher = 0x1,
		Lower = 0x2,
		VibratoWave = 0x4,
		Tune = 0x5,
		LoopRows = 0x6,
		TremoloWave = 0x7,
		Pan = 0x8,
		StrikeAgain = 0x9,
		LouderOnce = 0xa,
		SofterOnce = 0xb,
		Cut = 0xc,
		Late = 0xd,
		HoldRow = 0xe,
	};

	/** What one channel is told in a row. */
	struct FModuleCell
	{
		/** The note that lets go of the one that sounds. */
		static constexpr uint8 Release = 0x80;

		uint8 Channel = 0;
		/** From 1 on, 0 for none. */
		uint8 Note = 0;
		uint8 Instrument = 0;
		/** Up to 127; it goes before the instrument's own. */
		std::optional<uint8> Volume;
		bool bHasEffect = false;
		uint8 Effect = 0;
		uint8 Parameter = 0;
	};

	struct FModulePattern
	{
		std::vector<FModuleCell> Cells;
		/** Where a row's cells start, and where the last one's end; empty for a pattern the file leaves out. */
		std::vector<uint32> RowStarts;

		int32 RowCount() const { return static_cast<int32>(RowStarts.size()) - 1; }
		std::span<const FModuleCell> Row(int32 Number) const
		{
			const uint32 Start = RowStarts[static_cast<std::size_t>(Number)];
			return std::span(Cells).subspan(Start, RowStarts[static_cast<std::size_t>(Number) + 1] - Start);
		}
	};

	/** A line through points that a note follows from its start on, sixteen small steps a tick. */
	struct FEnvelope
	{
		struct FPoint
		{
			uint16 Time = 0;
			int16 Value = 0;
		};

		static constexpr std::size_t MaxPoints = 10;
		/**
		 * A line of some kinds of music can say that it has more. The original then goes on to what its memory has behind the tenth: the
		 * fade, and the next line.
		 */
		static constexpr std::size_t ReachedPoints = 16;

		bool bOn = false;
		/** Waits at the point Held until the note is let go. */
		bool bHolds = false;
		bool bLoops = false;
		/** The last of its points. */
		uint8 Last = 0;
		uint8 Held = 0;
		uint8 LoopFirst = 0;
		uint8 LoopLast = 0;
		std::array<FPoint, ReachedPoints> Points{};
		/** What a small step takes away of 7fffh once the note is let go. */
		uint16 Fade = 0;
	};

	/** A trembling of the height or the loudness. */
	struct FTremble
	{
		/** The number of its shape; with 4 added it goes on where it was when a new note comes. */
		uint8 Wave = 0;
		uint16 Speed = 0;
		uint16 Depth = 0;
	};

	/** How an instrument's notes move by themselves. Of the game's songs only Grabbag.it has any of it. */
	struct FArticulation
	{
		FTremble Vibrato;
		FTremble Tremolo;
		FEnvelope Volume;
		FEnvelope Pitch;
		FEnvelope Pan;
	};

	/** What an instrument sounds with. */
	struct FModuleSample
	{
		std::vector<int16> Values;
		/** Values a second for the middle note. */
		uint32 Rate = 0;
		bool bLoops = false;
		/** The loop is played forth and back. */
		bool bTurns = false;
		/** It loops until the note is let go, and then plays on to its end. */
		bool bLoopsWhileHeld = false;
		uint32 LoopStart = 0;
		uint32 LoopEnd = 0;
		/** Up to 7fffh. */
		uint16 Volume = 0;
		/** From 0 on the left to 7fffh on the right. */
		std::optional<uint16> Pan;
		std::optional<FArticulation> Articulation;
	};

	struct FInstrument
	{
		/** Whether the song has one of this number, if only its name. */
		bool bIsThere = false;

		/** Eight more than have a height. */
		static constexpr std::size_t NoteCount = 128;

		/** Which of the samples each note is played with. */
		std::array<uint8, NoteCount> SampleOf{};
		std::vector<FModuleSample> Samples;
		FArticulation Articulation;
	};

	/** A piece of music. */
	struct FModule
	{
		static constexpr std::size_t MaxChannels = 32;
		static constexpr std::size_t MaxPatterns = 256;
		static constexpr std::size_t MaxInstruments = 128;

		/** In the order for a place where nothing is played; from End on the song is over. */
		static constexpr uint8 Skipped = 0xfe;
		static constexpr uint8 End = 0xff;

		std::string Name;
		int32 ChannelCount = 0;
		/** Notes are kept as the length of a wave, as the Amiga did, and not in even steps. */
		bool bByPeriods = false;
		uint8 Speed = 0;
		uint8 Tempo = 0;
		/** Between which a note can be slid. */
		uint16 LeastPeriod = 0;
		uint16 MostPeriod = 0;
		/** What it is loaded with; the game turns it to what the player has chosen. */
		uint8 Volume = 0;
		std::array<uint8, MaxChannels> Pans{};
		/** The patterns by number, one after another. */
		std::vector<uint8> Order;
		std::vector<FModulePattern> Patterns;
		std::vector<FInstrument> Instruments;
		/** A song of another kind that is heard in the place of this, which is empty then. */
		std::shared_ptr<const Sound::IOtherSong> Instead;
	};

	/**
	 * Reads a file of music, whatever its name: the game's own .j2b, or .it, .s3m and .mod, which some levels ask for, or .xm, .mtm,
	 * .669, .stm, .ptm, .far and .ult, which the game knows as well. Only .mod and .mtm need the tuning, and are refused without it.
	 */
	CARROTUSCORE_API TResult<FModule> ReadModule(std::span<const uint8> Bytes, const FAmigaTuning& Tuning = {});
}
