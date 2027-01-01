#include "Jazz2/Sound/Module.h"

#include "Foundation/Crc32.h"
#include "Jazz2/Formats/ByteReader.h"
#include "Jazz2/Sound/InstrumentReader.h"
#include "Jazz2/Sound/TrackerReaders.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		bool ReadHead(std::span<const uint8> Bytes, FModule& Module)
		{
			constexpr std::size_t NameSize = 64;
			constexpr uint8 ByPeriods = 1;
			constexpr uint8 PlayedByTicks = 2;

			FByteReader Reader(Bytes);
			Module.Name = Reader.Text(NameSize);
			const uint8 Marks = Reader.U8();
			Module.bByPeriods = (Marks & ByPeriods) != 0;
			Module.ChannelCount = Reader.U8();
			Module.Speed = Reader.U8();
			Module.Tempo = Reader.U8();
			Module.LeastPeriod = Reader.U16();
			Module.MostPeriod = Reader.U16();
			Module.Volume = Reader.U8();
			// Without the mark a song is of another kind, which the game's player knows but none of its songs is.
			if ((Marks & PlayedByTicks) == 0 || Module.ChannelCount > static_cast<int32>(FModule::MaxChannels))
			{
				return false;
			}
			std::ranges::copy(Reader.Take(static_cast<std::size_t>(Module.ChannelCount)), Module.Pans.begin());
			return Reader.Ok();
		}

		FModuleCell ReadCell(FByteReader& Reader, uint8 Fields)
		{
			constexpr uint8 HasEffect = 0x80;
			constexpr uint8 HasNote = 0x40;
			constexpr uint8 HasVolume = 0x20;
			constexpr uint8 ChannelMask = 0x1f;

			FModuleCell Cell;
			Cell.Channel = Fields & ChannelMask;
			if ((Fields & HasEffect) != 0)
			{
				Cell.bHasEffect = true;
				Cell.Parameter = Reader.U8();
				Cell.Effect = Reader.U8();
			}
			if ((Fields & HasNote) != 0)
			{
				Cell.Instrument = Reader.U8();
				Cell.Note = Reader.U8();
			}
			if ((Fields & HasVolume) != 0)
			{
				Cell.Volume = Reader.U8();
			}
			return Cell;
		}

		bool ReadPattern(std::span<const uint8> Bytes, FModule& Module)
		{
			FByteReader Head(Bytes);
			FModulePattern& Pattern = Module.Patterns[Head.U8()];
			FByteReader Reader(Head.Take(Head.U32()));
			const int32 Rows = Reader.U8() + 1;
			Pattern = {};
			for (int32 Row = 0; Row < Rows; ++Row)
			{
				Pattern.RowStarts.push_back(static_cast<uint32>(Pattern.Cells.size()));
				for (uint8 Fields = Reader.U8(); Fields != 0; Fields = Reader.U8())
				{
					const FModuleCell Cell = ReadCell(Reader, Fields);
					if (Cell.Channel < Module.ChannelCount)
					{
						Pattern.Cells.push_back(Cell);
					}
				}
			}
			Pattern.RowStarts.push_back(static_cast<uint32>(Pattern.Cells.size()));
			return Head.Ok() && Reader.Ok();
		}

		bool ReadPart(const FModulePart& Part, FModule& Module)
		{
			FByteReader Reader(Part.Bytes);
			if (Part.Name == "ORDR")
			{
				const std::span<const uint8> Order = Reader.Take(Reader.U8() + std::size_t{1});
				Module.Order.assign(Order.begin(), Order.end());
				return Reader.Ok();
			}
			if (Part.Name == "PATT")
			{
				return ReadPattern(Part.Bytes, Module);
			}
			if (Part.Name == "RIFF" && Reader.Text(4) == "AI  " && !Reader.Rest().empty())
			{
				const FModulePart Instrument = NextModulePart(Reader);
				return Reader.Ok() && (Instrument.Name != "INST" || ReadInstrument(Instrument.Bytes, Module.Instruments));
			}
			return true;
		}

		/** Whether it moves on at all, and ever comes to a pattern. */
		bool PlaysAnything(const FModule& Module)
		{
			const auto End = std::ranges::find(Module.Order, FModule::End);
			return Module.Tempo != 0 && std::any_of(Module.Order.begin(), End, [&Module](uint8 Pattern)
			{
				return Pattern != FModule::Skipped && !Module.Patterns[Pattern].RowStarts.empty();
			});
		}

		TResult<FModule> ReadUnpacked(std::span<const uint8> Bytes)
		{
			FByteReader File(Bytes);
			const FModulePart Whole = NextModulePart(File);
			FByteReader Reader(Whole.Bytes);
			if (!File.Ok() || Whole.Name != "RIFF" || Reader.Text(4) != "AM  ")
			{
				return MakeError("music of a kind the game does not play");
			}
			FModule Module;
			Module.Patterns.resize(FModule::MaxPatterns);
			Module.Instruments.resize(FModule::MaxInstruments);
			const FModulePart Head = NextModulePart(Reader);
			bool bGood = Head.Name == "INIT" && ReadHead(Head.Bytes, Module);
			while (bGood && !Reader.Rest().empty())
			{
				bGood = ReadPart(NextModulePart(Reader), Module);
			}
			if (!bGood || !Reader.Ok())
			{
				return MakeError("the music is damaged");
			}
			return Module;
		}

		TResult<FModule> ReadPacked(std::span<const uint8> Bytes)
		{
			constexpr std::size_t MarkSize = 4;
			constexpr uint32 Version = 0xafbeadde;
			FByteReader Reader(Bytes, MarkSize);
			// One of the game's own files bears the mark of an earlier version, and the game cannot play it either.
			if (Reader.U32() != Version)
			{
				return MakeError("music of a kind the game does not play");
			}
			const std::size_t Size = Reader.U32();
			const uint32 Checksum = Reader.U32();
			const std::size_t PackedSize = Reader.U32();
			const std::size_t UnpackedSize = Reader.U32();
			if (!Reader.Ok() || Size != Bytes.size() || Crc32(Reader.Rest()) != Checksum)
			{
				return MakeError("the music is damaged");
			}
			const std::vector<uint8> Unpacked = Reader.Unpack(PackedSize, UnpackedSize);
			return Reader.Ok() ? ReadUnpacked(Unpacked) : TResult<FModule>(MakeError("the music is damaged"));
		}

		TResult<FModule> ReadByMark(std::span<const uint8> Bytes, const FAmigaTuning& Tuning)
		{
			constexpr std::size_t ScreamPlace = 0x2c;
			constexpr std::size_t OldScreamPlace = 0x14;
			const auto Stands = [Bytes](std::string_view Mark, std::size_t Place = 0) { return FByteReader(Bytes, Place).Text(Mark.size()) == Mark; };
			if (Stands("MUSE"))
			{
				return ReadPacked(Bytes);
			}
			// The original's order: some marks are so short that a name could begin with them.
			if (Stands("MTM"))
			{
				return ReadMultiSong(Bytes, Tuning);
			}
			if (Stands("FAR\xfe"))
			{
				return ReadFarandoleSong(Bytes);
			}
			if (Stands("IMPM"))
			{
				return ReadImpulseSong(Bytes);
			}
			if (Stands("SCRM", ScreamPlace))
			{
				return ReadScreamSong(Bytes);
			}
			if (Stands("PTMF", ScreamPlace))
			{
				return ReadPolySong(Bytes);
			}
			if (Stands("MAS_UTrack_V00"))
			{
				return ReadUltraSong(Bytes);
			}
			if (Stands("Extended Module: "))
			{
				return ReadFastSong(Bytes);
			}
			if (Stands("if") || Stands("JN"))
			{
				return ReadComposerSong(Bytes);
			}
			return Stands("!Scream!", OldScreamPlace) || Stands("BMOD2STM", OldScreamPlace) ? ReadOldScreamSong(Bytes) : ReadAmigaSong(Bytes, Tuning);
		}
	}

	TResult<FModule> ReadModule(std::span<const uint8> Bytes, const FAmigaTuning& Tuning)
	{
		TResult<FModule> Module = ReadByMark(Bytes, Tuning);
		return !Module || PlaysAnything(Module.Value()) ? std::move(Module) : TResult<FModule>(MakeError("the music is damaged"));
	}
}
