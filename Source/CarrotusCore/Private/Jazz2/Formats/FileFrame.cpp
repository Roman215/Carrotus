#include "Jazz2/Formats/FileFrame.h"

#include "Foundation/Crc32.h"
#include "Jazz2/Formats/ByteReader.h"

namespace Carrotus::Jazz2
{
	TResult<FFileFrame> ReadFileFrame(std::span<const uint8> Bytes, std::string_view Mark)
	{
		constexpr std::size_t NoticeSize = 180;
		constexpr std::size_t NameSize = 32;

		FByteReader Reader(Bytes);
		Reader.Skip(NoticeSize);
		if (Reader.Text(Mark.size()) != Mark)
		{
			return MakeError("not a file of its kind");
		}
		// A level keeps its password here.
		Reader.Skip(4);
		FFileFrame Frame;
		Frame.Name = Reader.Text(NameSize);
		Frame.Version = Reader.U16();
		const uint32 Size = Reader.U32();
		Frame.Checksum = Reader.U32();
		std::array<std::array<uint32, 2>, 4> Sizes{};
		for (std::array<uint32, 2>& Part : Sizes)
		{
			Part[0] = Reader.U32();
			Part[1] = Reader.U32();
		}
		if (!Reader.Ok() || Size != Bytes.size() || Crc32(Reader.Rest()) != Frame.Checksum)
		{
			return MakeError("the file is damaged");
		}
		for (std::size_t Index = 0; Index < Sizes.size(); ++Index)
		{
			Frame.Parts[Index] = Reader.Unpack(Sizes[Index][0], Sizes[Index][1]);
		}
		if (!Reader.Ok())
		{
			return MakeError("a packed part of the file is damaged");
		}
		return Frame;
	}
}
