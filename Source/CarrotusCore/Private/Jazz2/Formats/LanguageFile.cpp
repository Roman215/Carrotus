#include "Jazz2/Formats/LanguageFile.h"

#include "Jazz2/Formats/ByteReader.h"

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr std::size_t LevelNameSize = 9;

		bool ReadLevelTexts(std::span<const uint8> Bytes, std::size_t Start, uint8 Last, FLanguageFile::FLevelTexts& Out)
		{
			constexpr std::size_t MostTexts = 16;

			FByteReader Reader(Bytes, Start);
			while (Reader.Ok() && Out.Texts.size() < MostTexts)
			{
				const uint8 Number = Reader.U8();
				const std::size_t Size = Reader.U8();
				Out.Texts.emplace_back(Number, Reader.Text(Size));
				if (Number == Last)
				{
					return Reader.Ok() && Number < MostTexts;
				}
			}
			return false;
		}
	}

	TResult<FLanguageFile> ReadLanguageFile(std::span<const uint8> Bytes)
	{
		FByteReader Reader(Bytes);
		if (Reader.U32() != FLanguageFile::TextCount)
		{
			return MakeError("language: made for another version of the game");
		}
		FLanguageFile Language;
		const std::span<const uint8> Letters = Reader.Take(Reader.U32());
		for (std::string& Text : Language.Texts)
		{
			const std::size_t Start = Reader.U32();
			if (!Reader.Ok() || Start >= Letters.size())
			{
				return MakeError("language: a text lies outside of its file");
			}
			Text = FByteReader(Letters, Start).Text(Letters.size() - Start);
		}

		struct FWhere
		{
			uint8 Last = 0;
			std::size_t Start = 0;
		};
		std::vector<FWhere> Places;
		for (uint32 Left = Reader.U32(); Left > 0 && Reader.Ok(); --Left)
		{
			Language.Levels.emplace_back().Level = Reader.Text(LevelNameSize);
			FWhere& Place = Places.emplace_back();
			Place.Last = Reader.U8();
			Place.Start = Reader.U16();
		}
		const std::span<const uint8> Help = Reader.Take(Reader.U32());
		for (std::size_t Index = 0; Index < Places.size(); ++Index)
		{
			if (!Reader.Ok() || !ReadLevelTexts(Help, Places[Index].Start, Places[Index].Last, Language.Levels[Index]))
			{
				return MakeError("language: a level's texts are damaged");
			}
		}
		return Language;
	}
}
