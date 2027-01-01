#include "Jazz1/Formats/Font.h"

namespace Carrotus::Jazz1
{
	TResult<FFont> ReadFont(std::span<const uint8> Bytes)
	{
		constexpr std::size_t SignatureSize = 0x13;

		FFont Font;
		FPackedFile File(Bytes, SignatureSize);
		Font.SpaceWidth = File.U8();
		Font.LineHeight = File.U8();
		for (std::size_t Letter = 0; !File.HasFailed() && File.Tell() < Bytes.size(); ++Letter)
		{
			const int16 Size = File.S16();
			if (Letter >= FFont::LetterCount)
			{
				return MakeError("the font has too many letters");
			}
			if (Size > 0)
			{
				Font.Letters[Letter] = ReadPackedPicture(File, static_cast<std::size_t>(Size));
			}
		}
		if (File.HasFailed())
		{
			return MakeError("the font is damaged");
		}
		return Font;
	}
}
