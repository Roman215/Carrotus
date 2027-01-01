#pragma once

#include "Foundation/Result.h"
#include "Foundation/Types.h"
#include "Jazz1/Formats/Sounds.h"

#include <array>
#include <memory>
#include <span>
#include <vector>

namespace Carrotus::Sound
{
	class IOtherSong;
}

namespace Carrotus::Jazz1
{
	/** What a note does besides sounding, by the numbers the files give it. "Once" is with the row, the others in every tick after it. */
	enum class ESongEffect : uint8
	{
		None = 0x00,
		LouderOnce = 0x01,
		Louder = 0x02,
		SofterOnce = 0x03,
		Softer = 0x04,
		LouderAgain = 0x05,
		HigherOnce = 0x0b,
		Higher = 0x0c,
		LowerOnce = 0x0d,
		Lower = 0x0e,
		Glide = 0x0f,
		GlideLouder = 0x10,
		GlideSofter = 0x11,
		Vibrato = 0x15,
		VibratoWave = 0x16,
		VibratoLouder = 0x17,
		VibratoSofter = 0x18,
		Tremolo = 0x1f,
		TremoloWave = 0x20,
		StartWithin = 0x29,
		StrikeAgain = 0x2a,
		Cut = 0x2b,
		Late = 0x2c,
		StartWithinAgain = 0x2d,
		NextPattern = 0x34,
		LoopRows = 0x35,
		HoldRow = 0x36,
		Speed = 0x3d,
		Tempo = 0x3e,
		Arpeggio = 0x47,
		Tune = 0x48,
		Place = 0x49,
	};

	/** What one channel is told in a row. */
	struct FSongCell
	{
		/** Which of the others it has something to say of. */
		static constexpr uint8 HasNote = 0x80;
		static constexpr uint8 HasInstrument = 0x40;
		static constexpr uint8 HasVolume = 0x20;
		static constexpr uint8 HasEffect = 0x10;
		static constexpr uint8 HasParameter = 0x01;

		uint8 Fields = 0;
		uint8 Channel = 0;
		/** The octave in the upper half, one of twelve in the lower. */
		uint8 Note = 0;
		uint8 Instrument = 0;
		uint8 Volume = 0;
		ESongEffect Effect = ESongEffect::None;
		uint8 Parameter = 0;
		/** Of an effect that starts an instrument somewhere within it: the sample. */
		uint32 Within = 0;
	};

	struct FSongPattern
	{
		/** Four letters. */
		uint32 Name = 0;
		std::vector<FSongCell> Cells;
		/** Where a row's cells start, and where the last one's end. */
		std::vector<uint32> RowStarts;

		int32 RowCount() const { return static_cast<int32>(RowStarts.size()) - 1; }
		std::span<const FSongCell> Row(int32 Number) const
		{
			const uint32 Start = RowStarts[static_cast<std::size_t>(Number)];
			return std::span(Cells).subspan(Start, RowStarts[static_cast<std::size_t>(Number) + 1] - Start);
		}
	};

	/** A song is a list of these: patterns to play one after the other, and what holds for them. */
	struct FSongCommand
	{
		enum class EKind : uint8
		{
			End,
			Pattern,
			PartOfPattern,
			GoTo,
			Mute,
			Speed,
			Tempo,
			Instruments,
			PlaceChannel,
			ChannelVolume,
			Nothing,
		};

		EKind Kind = EKind::Nothing;
		uint8 Channel = 0;
		/** Ticks of a row, tempo, volume, place or first row. */
		uint8 Value = 0;
		/** A channel's marks, or the row a part ends before. */
		uint8 Other = 0;
		/** A pattern by its place in the song, or a command. */
		uint16 Target = 0;
		/** Instruments from First to before End are the song's from FirstWave on, each Stride further. */
		uint8 First = 0;
		uint8 End = 0;
		uint16 FirstWave = 0;
		uint16 Stride = 0;
	};

	/** What turns notes into rates: numbers the game keeps in its player of songs, MDRV000D.MUS. */
	struct FSongTables
	{
		/** Of the lowest octave; the last four are no notes. */
		std::array<uint16, 16> Periods{};
		/** An instrument's rate, by how far it is to be out of tune. */
		std::array<uint16, 16> TunedRates{};
		/** Half a wave. */
		std::array<uint8, 32> Wave{};
	};

	/** A piece of music, .PSM, or one of another kind that is heard in its place. */
	struct FSong
	{
		/** The voices the original has for a song and the effects together. */
		static constexpr int32 UsualVoices = 8;
		static constexpr int32 MaxChannels = 32;

		int32 ChannelCount = 0;
		int32 Voices = UsualVoices;
		std::vector<FSongCommand> Commands;
		std::vector<FSongPattern> Patterns;
		/** By number; those the file leaves out are empty. */
		std::vector<FWave> Waves;
		FSongTables Tables;
		/** Where there is one, all of the above but the voices is empty. */
		std::shared_ptr<const Sound::IOtherSong> Instead;
	};

	CARROTUSCORE_API TResult<FSongTables> ReadSongTables(std::span<const uint8> Player);
	CARROTUSCORE_API TResult<FSong> ReadSong(std::span<const uint8> Bytes, const FSongTables& Tables);
}
