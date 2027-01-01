#include "Jazz2/Formats/EpisodeFile.h"

#include "Jazz2/Formats/ByteReader.h"

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr uint32 HeaderSize = 0xcc;
		constexpr std::size_t NameSize = 128;
		constexpr std::size_t LevelNameSize = 32;

		void ReadPicture(FByteReader& Reader, FEpisodePicture& Picture)
		{
			constexpr int32 LargestSide = 4096;

			const std::size_t PackedSize = Reader.U32();
			const bool bIsPicture = Picture.Width > 0 && Picture.Width <= LargestSide && Picture.Height > 0 && Picture.Height <= LargestSide;
			// A picture without a size fails like a damaged one.
			Picture.Pixels = Reader.Unpack(PackedSize, bIsPicture ? static_cast<std::size_t>(Picture.Width) * static_cast<std::size_t>(Picture.Height) : ~std::size_t{0});
		}
	}

	TResult<FEpisodeFile> ReadEpisodeFile(std::span<const uint8> Bytes)
	{
		FByteReader Reader(Bytes);
		if (Reader.U32() != HeaderSize)
		{
			return MakeError("episode: made for another version of the game");
		}
		FEpisodeFile Episode;
		Episode.Order = Reader.S32();
		Episode.bNeedsFullGame = Reader.U32() != 0;
		// Whether it has been finished, which only the running game knows.
		Reader.Skip(sizeof(uint32));
		Episode.Name = Reader.Text(NameSize);
		Episode.FirstLevel = Reader.Text(LevelNameSize);
		Episode.Picture.Width = Reader.S32();
		Episode.Picture.Height = Reader.S32();
		// Room for addresses, here and below.
		Reader.Skip(2 * sizeof(uint32));
		Episode.Title.Width = Reader.S32();
		Episode.Title.Height = Reader.S32();
		Reader.Skip(2 * sizeof(uint32));
		Episode.TitleUnlit.Width = Episode.Title.Width;
		Episode.TitleUnlit.Height = Episode.Title.Height;
		ReadPicture(Reader, Episode.Picture);
		ReadPicture(Reader, Episode.Title);
		ReadPicture(Reader, Episode.TitleUnlit);
		if (!Reader.Ok())
		{
			return MakeError("episode: the file is damaged");
		}
		return Episode;
	}
}
