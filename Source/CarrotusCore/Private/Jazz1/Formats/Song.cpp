#include "Jazz1/Formats/Song.h"

#include "Foundation/LittleEndian.h"
#include "Jazz1/Formats/PackedFile.h"
#include "Jazz1/Formats/SongOrder.h"

#include <algorithm>
#include <string_view>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint32 Mark(std::string_view Letters)
		{
			return static_cast<uint32>(static_cast<uint8>(Letters[0])) | static_cast<uint32>(static_cast<uint8>(Letters[1])) << 8
				| static_cast<uint32>(static_cast<uint8>(Letters[2])) << 16 | static_cast<uint32>(static_cast<uint8>(Letters[3])) << 24;
		}

		/** Calls Visit(mark, contents) for each part of a file, or of a part made of parts, until it says that one is damaged. */
		template <typename FVisit>
		bool ForEachPart(std::span<const uint8> Bytes, FVisit&& Visit)
		{
			constexpr std::size_t HeadSize = 8;
			while (Bytes.size() >= HeadSize)
			{
				const std::size_t Size = LittleEndian::ReadU32(Bytes, 4);
				if (Bytes.size() - HeadSize < Size || !Visit(LittleEndian::ReadU32(Bytes, 0), Bytes.subspan(HeadSize, Size)))
				{
					return false;
				}
				Bytes = Bytes.subspan(HeadSize + Size);
			}
			return true;
		}

		bool ReadWave(std::span<const uint8> Part, std::vector<FWave>& Waves)
		{
			constexpr std::size_t HeadSize = 0x60;
			constexpr uint8 Loops = 0x80;
			constexpr uint8 AsTheyAre = 0x10;
			constexpr std::size_t MaxWaves = 256;

			if (Part.size() < HeadSize)
			{
				return false;
			}
			const std::size_t Number = LittleEndian::ReadU16(Part, 0x34);
			const std::size_t Size = LittleEndian::ReadU32(Part, 0x36);
			if (Number >= MaxWaves || Size > Part.size() - HeadSize)
			{
				return false;
			}
			Waves.resize(std::max(Waves.size(), Number + 1));
			FWave& Wave = Waves[Number];
			Wave.bLoops = (Part[0] & Loops) != 0;
			Wave.LoopStart = LittleEndian::ReadU32(Part, 0x3a);
			Wave.LoopEnd = LittleEndian::ReadU32(Part, 0x3e);
			Wave.Volume = Part[0x44];
			Wave.Rate = LittleEndian::ReadU32(Part, 0x49);
			Wave.Samples.reserve(Size);
			uint8 Sample = 0;
			for (const uint8 Byte : Part.subspan(HeadSize, Size))
			{
				// Each is kept as its distance to the one before.
				Sample = (Part[0] & AsTheyAre) != 0 ? Byte : static_cast<uint8>(Sample + Byte);
				Wave.Samples.push_back(static_cast<int8>(Sample));
			}
			return true;
		}

		bool HasParameter(ESongEffect Effect)
		{
			// Known by its size alone: it changes nothing.
			constexpr uint8 WithoutUse = 0x33;
			switch (Effect)
			{
			case ESongEffect::LouderOnce:
			case ESongEffect::Louder:
			case ESongEffect::SofterOnce:
			case ESongEffect::Softer:
			case ESongEffect::HigherOnce:
			case ESongEffect::Higher:
			case ESongEffect::LowerOnce:
			case ESongEffect::Lower:
			case ESongEffect::Glide:
			case ESongEffect::GlideLouder:
			case ESongEffect::GlideSofter:
			case ESongEffect::Vibrato:
			case ESongEffect::VibratoWave:
			case ESongEffect::VibratoLouder:
			case ESongEffect::VibratoSofter:
			case ESongEffect::Tremolo:
			case ESongEffect::TremoloWave:
			case ESongEffect::StartWithin:
			case ESongEffect::StrikeAgain:
			case ESongEffect::Cut:
			case ESongEffect::Late:
			case ESongEffect::NextPattern:
			case ESongEffect::LoopRows:
			case ESongEffect::HoldRow:
			case ESongEffect::Speed:
			case ESongEffect::Tempo:
			case ESongEffect::Arpeggio:
			case ESongEffect::Tune:
			case ESongEffect::Place:
				return true;
			default:
				return static_cast<uint8>(Effect) == WithoutUse;
			}
		}

		FSongCell ReadCell(FPackedFile& File)
		{
			constexpr uint8 InFile = FSongCell::HasNote | FSongCell::HasInstrument | FSongCell::HasVolume | FSongCell::HasEffect;
			FSongCell Cell;
			Cell.Fields = File.U8() & InFile;
			Cell.Channel = File.U8();
			const auto Next = [&](uint8 Field) { return (Cell.Fields & Field) != 0 ? File.U8() : uint8{0}; };
			Cell.Note = Next(FSongCell::HasNote);
			Cell.Instrument = Next(FSongCell::HasInstrument);
			Cell.Volume = Next(FSongCell::HasVolume);
			Cell.Effect = static_cast<ESongEffect>(Next(FSongCell::HasEffect));
			if (HasParameter(Cell.Effect))
			{
				Cell.Fields |= FSongCell::HasParameter;
				Cell.Parameter = File.U8();
			}
			if (Cell.Effect == ESongEffect::StartWithin)
			{
				Cell.Within = Cell.Parameter | static_cast<uint32>(File.U16()) << 8;
			}
			return Cell;
		}

		bool ReadPattern(std::span<const uint8> Part, int32 ChannelCount, FSongPattern& Pattern)
		{
			constexpr std::size_t NameAt = 4;
			constexpr std::size_t RowsAt = 8;
			if (Part.size() < RowsAt)
			{
				return false;
			}
			Pattern.Name = LittleEndian::ReadU32(Part, NameAt);
			FPackedFile File(Part, RowsAt);
			const int32 Rows = File.U8();
			File.Skip(1);
			for (int32 Row = 0; Row < Rows && !File.HasFailed(); ++Row)
			{
				Pattern.RowStarts.push_back(static_cast<uint32>(Pattern.Cells.size()));
				const std::size_t Start = File.Tell();
				const std::size_t End = Start + File.U16();
				while (File.Tell() < End && !File.HasFailed())
				{
					const FSongCell Cell = ReadCell(File);
					if (Cell.Channel >= ChannelCount)
					{
						return false;
					}
					Pattern.Cells.push_back(Cell);
				}
				if (File.Tell() != End)
				{
					return false;
				}
			}
			Pattern.RowStarts.push_back(static_cast<uint32>(Pattern.Cells.size()));
			return !File.HasFailed() && Rows > 0;
		}
	}

	TResult<FSongTables> ReadSongTables(std::span<const uint8> Player)
	{
		constexpr std::size_t VersionAt = 0x38;
		constexpr uint16 Version = 0x350a;
		constexpr std::size_t WaveAt = 0x640;
		constexpr std::size_t PeriodsAt = 0x660;
		constexpr std::size_t RatesAt = 0x678;

		FSongTables Tables;
		if (Player.size() < RatesAt + Tables.TunedRates.size() * 2 || LittleEndian::ReadU32(Player, 1) != Mark("PMOD")
			|| LittleEndian::ReadU16(Player, VersionAt) != Version)
		{
			return MakeError("the game's player of songs is not one this reader knows");
		}
		std::copy_n(Player.begin() + WaveAt, Tables.Wave.size(), Tables.Wave.begin());
		for (std::size_t Index = 0; Index < Tables.Periods.size(); ++Index)
		{
			Tables.Periods[Index] = LittleEndian::ReadU16(Player, PeriodsAt + Index * 2);
			Tables.TunedRates[Index] = LittleEndian::ReadU16(Player, RatesAt + Index * 2);
		}
		return Tables;
	}

	TResult<FSong> ReadSong(std::span<const uint8> Bytes, const FSongTables& Tables)
	{
		constexpr std::size_t PartsAt = 12;
		constexpr std::size_t ChannelCountAt = 10;
		constexpr std::size_t SongHeadSize = 11;

		if (Bytes.size() < PartsAt || LittleEndian::ReadU32(Bytes, 0) != Mark("PSM ") || LittleEndian::ReadU32(Bytes, 8) != Mark("FILE"))
		{
			return MakeError("not a song");
		}
		FSong Song;
		Song.Tables = Tables;
		std::span<const uint8> Order;
		const bool bHasOrder = ForEachPart(Bytes.subspan(PartsAt), [&](uint32 Name, std::span<const uint8> Part) {
			if (Name == Mark("SONG") && Part.size() >= SongHeadSize && Order.empty())
			{
				Song.ChannelCount = Part[ChannelCountAt];
				Order = Part.subspan(SongHeadSize);
			}
			return Song.ChannelCount <= FSong::MaxChannels;
		});
		const bool bHasNotes = bHasOrder && ForEachPart(Bytes.subspan(PartsAt), [&](uint32 Name, std::span<const uint8> Part) {
			return (Name != Mark("DSMP") || ReadWave(Part, Song.Waves))
				&& (Name != Mark("PBOD") || ReadPattern(Part, Song.ChannelCount, Song.Patterns.emplace_back()));
		});
		const bool bWhole = bHasNotes && ForEachPart(Order, [&](uint32 Name, std::span<const uint8> Part) {
			return Name != Mark("OPLH") || ReadSongOrder(Part, Song);
		});
		if (!bWhole || Song.Waves.empty() || Song.Patterns.empty() || Song.Commands.empty())
		{
			return MakeError("the song is damaged");
		}
		return Song;
	}
}
