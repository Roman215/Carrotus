#include "Jazz2/Formats/RecordingFile.h"

#include "Jazz2/Formats/ByteReader.h"
#include "Jazz2/Play/PlayState.h"

namespace Carrotus::Jazz2
{
	namespace
	{
		/** Four bits that count as a number from -8 to 7, of which only the sign matters. */
		int8 WayOf(int32 Bits)
		{
			return static_cast<int8>((Bits & 8) != 0 ? -1 : (Bits & 7) != 0 ? 1 : 0);
		}

		FPlayerInput ReadKeys(uint16 Word)
		{
			return {WayOf(Word), WayOf(Word >> 4), (Word & 0x200) != 0, (Word & 0x400) != 0, (Word & 0x800) != 0, (Word & 0x1000) != 0};
		}
	}

	TResult<FRecording> ReadRecording(std::span<const uint8> Bytes)
	{
		constexpr std::size_t NameSize = 32;
		/** The game's number for Jazz in the version the recordings that come with it were made in. */
		constexpr int32 OldJazz = 0x36;

		FByteReader Reader(Bytes);
		Reader.U32();
		FRecording Recording;
		Recording.Level = Reader.Text(NameSize);
		Recording.Difficulty = Reader.S32();
		const uint32 Mode = Reader.U32();
		const uint32 PlayerCount = Reader.U32();
		if (!Reader.Ok() || Recording.Level.empty() || Mode > static_cast<uint32>(EGameMode::CaptureTheFlag) || PlayerCount == 0 || PlayerCount > static_cast<uint32>(MostPlayers))
		{
			return MakeError("this is no recording of a level");
		}
		Recording.Mode = static_cast<EGameMode>(Mode);
		for (uint32 Player = 0; Player < PlayerCount; ++Player)
		{
			const int32 Who = Reader.S32();
			Recording.Characters.push_back(Who == OldJazz ? Character::Jazz : Who);
		}
		const std::size_t Count = Reader.U32();
		if (!Reader.Ok() || Reader.Rest().size() < Count * sizeof(uint16))
		{
			return MakeError("a recording ends too early");
		}
		Recording.Keys.reserve(Count);
		for (std::size_t Index = 0; Index < Count; ++Index)
		{
			Recording.Keys.push_back(ReadKeys(Reader.U16()));
		}
		return Recording;
	}
}
