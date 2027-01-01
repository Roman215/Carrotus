#include "Jazz2/Formats/DataLibrary.h"

#include "Foundation/Crc32.h"
#include "Jazz2/Formats/ByteReader.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr std::size_t NameSize = 32;
		constexpr std::size_t EntrySize = 52;

		char Lower(char Letter)
		{
			return Letter >= 'A' && Letter <= 'Z' ? static_cast<char>(Letter - 'A' + 'a') : Letter;
		}

		std::string InSmallLetters(std::string_view Name)
		{
			std::string Small(Name);
			std::ranges::transform(Small, Small.begin(), Lower);
			return Small;
		}

		bool IsSameName(std::string_view A, std::string_view B)
		{
			return std::equal(A.begin(), A.end(), B.begin(), B.end(), [](char First, char Second) { return Lower(First) == Lower(Second); });
		}
	}

	TResult<FDataLibrary> FDataLibrary::Open(std::vector<uint8> InBytes)
	{
		FDataLibrary Library;
		Library.Bytes = std::move(InBytes);
		FByteReader Reader(Library.Bytes);
		const bool bIsLibrary = Reader.Text(4) == "PLIB";
		// Another mark and a version.
		Reader.Skip(8);
		const uint32 Size = Reader.U32();
		const uint32 Checksum = Reader.U32();
		const uint32 PackedSize = Reader.U32();
		const uint32 DirectorySize = Reader.U32();
		if (!bIsLibrary || !Reader.Ok() || Size != Library.Bytes.size() || Crc32(Reader.Rest()) != Checksum)
		{
			return MakeError("data library: not a whole one");
		}
		const std::vector<uint8> Directory = Reader.Unpack(PackedSize, DirectorySize);
		const std::size_t Start = Reader.Where();
		FByteReader Entries(Directory);
		for (std::size_t Index = 0; Index < DirectorySize / EntrySize; ++Index)
		{
			FEntry& Entry = Library.Entries.emplace_back();
			Entry.Name = Entries.Text(NameSize);
			// What kind of thing it is.
			Entries.Skip(sizeof(uint32));
			Entry.Offset = Start + Entries.U32();
			Entry.Checksum = Entries.U32();
			Entry.PackedSize = Entries.U32();
			Entry.Size = Entries.U32();
		}
		if (!Reader.Ok() || !Entries.Ok())
		{
			return MakeError("data library: its directory is damaged");
		}
		return Library;
	}

	std::vector<std::string> FDataLibrary::Names() const
	{
		std::vector<std::string> All;
		for (const FEntry& Entry : Entries)
		{
			All.push_back(Entry.Name);
		}
		return All;
	}

	TResult<std::vector<uint8>> FDataLibrary::Read(std::string_view Name) const
	{
		if (const auto Found = Replaced.find(InSmallLetters(Name)); Found != Replaced.end())
		{
			return Found->second;
		}
		const auto Entry = std::find_if(Entries.begin(), Entries.end(), [Name](const FEntry& One) { return IsSameName(One.Name, Name); });
		if (Entry == Entries.end())
		{
			return MakeError("data library: nothing is called " + std::string(Name));
		}
		FByteReader Reader(Bytes, Entry->Offset);
		std::vector<uint8> Unpacked = Reader.Unpack(Entry->PackedSize, Entry->Size);
		if (!Reader.Ok() || Crc32(Unpacked) != Entry->Checksum)
		{
			return MakeError("data library: damaged is " + Entry->Name);
		}
		return Unpacked;
	}

	void FDataLibrary::Replace(std::string_view Name, std::vector<uint8> InBytes) { Replaced.insert_or_assign(InSmallLetters(Name), std::move(InBytes)); }

	namespace
	{
		constexpr std::size_t ColoursSize = 4 * 256;

		/** Four bytes to a colour, the last of them empty. */
		FColourSet ColoursFrom(FByteReader& Reader)
		{
			FColourSet Colours;
			for (FColour& Colour : Colours)
			{
				Colour = {Reader.U8(), Reader.U8(), Reader.U8()};
				Reader.Skip(1);
			}
			return Colours;
		}
	}

	TResult<FColourSet> ReadColours(const FDataLibrary& Library, std::string_view Name)
	{
		const TResult<std::vector<uint8>> Bytes = Library.Read(Name);
		if (!Bytes)
		{
			return Bytes.Error();
		}
		FByteReader Reader(Bytes.Value(), 0);
		const FColourSet Colours = ColoursFrom(Reader);
		if (!Reader.Ok())
		{
			return MakeError("a set of colours is smaller than it should be");
		}
		return Colours;
	}

	TResult<FScreenPicture> ReadPicture(const FDataLibrary& Library, std::string_view Name)
	{
		constexpr int32 LargestSide = 4096;
		const TResult<std::vector<uint8>> Bytes = Library.Read(Name);
		if (!Bytes)
		{
			return Bytes.Error();
		}
		FByteReader Reader(Bytes.Value(), 0);
		FScreenPicture Picture;
		Picture.Width = static_cast<int32>(Reader.U32());
		Picture.Height = static_cast<int32>(Reader.U32());
		Reader.Skip(sizeof(uint32));
		Picture.Colours = ColoursFrom(Reader);
		const std::size_t FirstPixel = 3 * sizeof(uint32) + ColoursSize;
		const bool bHasSize = Picture.Width > 0 && Picture.Width <= LargestSide && Picture.Height > 0 && Picture.Height <= LargestSide;
		const std::size_t Size = bHasSize ? static_cast<std::size_t>(Picture.Width) * static_cast<std::size_t>(Picture.Height) : 0;
		if (!Reader.Ok() || Size == 0 || Bytes.Value().size() < FirstPixel + Size)
		{
			return MakeError("a picture is smaller than it should be");
		}
		const auto First = Bytes.Value().begin() + static_cast<std::ptrdiff_t>(FirstPixel);
		Picture.Pixels.assign(First, First + static_cast<std::ptrdiff_t>(Size));
		return Picture;
	}
}
