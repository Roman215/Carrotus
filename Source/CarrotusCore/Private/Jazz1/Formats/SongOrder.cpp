#include "Jazz1/Formats/SongOrder.h"

#include "Foundation/LittleEndian.h"
#include "Jazz1/Formats/PackedFile.h"

#include <algorithm>
#include <array>

namespace Carrotus::Jazz1
{
	namespace
	{
		/** The pattern a command names, by its place in the song. */
		uint16 NextPattern(FPackedFile& File, const std::vector<FSongPattern>& Patterns)
		{
			std::array<uint8, sizeof(uint32)> Letters{};
			File.Raw(Letters);
			const uint32 Name = LittleEndian::ReadU32(Letters, 0);
			const auto Found = std::find_if(Patterns.begin(), Patterns.end(), [&](const FSongPattern& Pattern) { return Pattern.Name == Name; });
			// The first stands in for one that is not there.
			return static_cast<uint16>(Found == Patterns.end() ? 0 : Found - Patterns.begin());
		}

		bool ReadCommand(FPackedFile& File, const std::vector<FSongPattern>& Patterns, FSongCommand& Command)
		{
			using EKind = FSongCommand::EKind;
			const uint8 Code = File.U8();
			switch (Code)
			{
			case 0x00:
				Command.Kind = EKind::End;
				break;
			case 0x01:
				Command.Kind = EKind::Pattern;
				Command.Target = NextPattern(File, Patterns);
				break;
			case 0x02:
				Command.Kind = EKind::PartOfPattern;
				Command.Target = NextPattern(File, Patterns);
				Command.Value = File.U8();
				Command.Other = File.U8();
				break;
			case 0x03:
				// It has a count too, but the game's player never goes on past it.
				Command.Kind = EKind::GoTo;
				Command.Target = File.U16();
				File.Skip(1);
				break;
			case 0x04:
				Command.Kind = EKind::GoTo;
				Command.Target = File.U16();
				break;
			case 0x05:
				Command.Kind = EKind::Mute;
				Command.Channel = File.U8();
				Command.Other = File.U8();
				break;
			case 0x07:
				Command.Kind = EKind::Speed;
				Command.Value = File.U8();
				break;
			case 0x08:
				Command.Kind = EKind::Tempo;
				Command.Value = File.U8();
				break;
			case 0x0c:
				Command.Kind = EKind::Instruments;
				Command.First = File.U8();
				Command.End = File.U8();
				Command.FirstWave = File.U16();
				Command.Stride = File.U16();
				break;
			case 0x0d:
				Command.Kind = EKind::PlaceChannel;
				Command.Channel = File.U8();
				Command.Value = File.U8();
				Command.Other = File.U8();
				break;
			case 0x0e:
				Command.Kind = EKind::ChannelVolume;
				Command.Channel = File.U8();
				Command.Value = File.U8();
				break;
			case 0x06:
			case 0x09:
				File.Skip(1);
				break;
			case 0x0b:
				File.Skip(3);
				break;
			default:
				return false;
			}
			return !File.HasFailed() && Command.Channel < FSong::MaxChannels;
		}
	}

	bool ReadSongOrder(std::span<const uint8> Part, FSong& Song)
	{
		FPackedFile File(Part);
		const std::size_t Count = File.U16();
		while (Song.Commands.size() < Count)
		{
			FSongCommand& Command = Song.Commands.emplace_back();
			if (!ReadCommand(File, Song.Patterns, Command))
			{
				return false;
			}
		}
		return !Song.Commands.empty();
	}
}
