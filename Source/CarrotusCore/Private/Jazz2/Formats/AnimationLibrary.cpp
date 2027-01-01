#include "Jazz2/Formats/AnimationLibrary.h"

#include "Foundation/AtOnce.h"
#include "Jazz2/Formats/ByteReader.h"
#include "Jazz2/Formats/SampleReader.h"

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr std::size_t MarkSize = 4;

		/** Notes where each row begins and makes sure that none is longer than the sprite is wide. */
		bool FindRows(const FSprite& Sprite, FByteReader Reader, std::vector<uint32>& Rows)
		{
			for (int32 Row = 0; Row < Sprite.Height; ++Row)
			{
				Rows.push_back(static_cast<uint32>(Reader.Where()));
				std::size_t Column = 0;
				for (uint8 Code = Reader.U8(); Code != SpriteCode::EndOfRow; Code = Reader.U8())
				{
					const std::size_t Count = Code & SpriteCode::CountMask;
					if ((Code & SpriteCode::EndOfRow) != 0)
					{
						Reader.Skip(Count);
					}
					Column += Count;
					if (!Reader.Ok() || Column > Sprite.Width)
					{
						return false;
					}
				}
			}
			return Reader.Ok();
		}

		bool ReadSprites(std::span<const uint8> Bytes, FAnimationSet& Set)
		{
			constexpr uint32 NoMask = 0xffffffff;
			constexpr uint16 Translucent = 0x8000;

			FByteReader Reader(Bytes);
			for (FSprite& Sprite : Set.Sprites)
			{
				Sprite.Width = Reader.U16();
				Sprite.Height = Reader.U16();
				for (FSpot* Spot : {&Sprite.Cold, &Sprite.Hot, &Sprite.Gun})
				{
					Spot->X = Reader.S16();
					Spot->Y = Reader.S16();
				}
				const uint32 Picture = Reader.U32();
				// The mask is always the picture's own shape.
				Sprite.bTouchable = Reader.U32() != NoMask;

				FByteReader Codes(Set.Codes, Picture);
				Sprite.bTranslucent = (Codes.U16() & Translucent) != 0;
				Codes.Skip(sizeof(uint16));
				Sprite.FirstRow = static_cast<uint32>(Set.Rows.size());
				if (!Reader.Ok() || !FindRows(Sprite, Codes, Set.Rows))
				{
					return false;
				}
			}
			return true;
		}

		bool ReadAnimations(std::span<const uint8> Bytes, FAnimationSet& Set)
		{
			FByteReader Reader(Bytes);
			std::size_t Next = 0;
			for (FAnimation& Animation : Set.Animations)
			{
				Animation.First = static_cast<uint16>(Next);
				Animation.Count = Reader.U16();
				Animation.Rate = Reader.U16();
				Reader.Skip(sizeof(uint32));
				Next += Animation.Count;
			}
			return Reader.Ok() && Next <= Set.Sprites.size();
		}
	}

	TResult<FAnimationLibrary> FAnimationLibrary::Open(std::vector<uint8> InBytes)
	{
		FAnimationLibrary Library;
		Library.Bytes = std::move(InBytes);
		FByteReader Reader(Library.Bytes);
		const bool bIsLibrary = Reader.Text(MarkSize) == "ALIB";
		// Another mark, the header's size, and a version.
		Reader.Skip(12);
		const uint32 Size = Reader.U32();
		Reader.Skip(sizeof(uint32));
		const std::size_t Count = Reader.U32();
		if (!bIsLibrary || !Reader.Ok() || Size != Library.Bytes.size() || Count > Reader.Rest().size() / sizeof(uint32))
		{
			return MakeError("animations: not a whole library");
		}
		for (std::size_t Index = 0; Index < Count; ++Index)
		{
			Library.Offsets.push_back(Reader.U32());
		}
		Library.Unpacked.resize(Count);
		return Library;
	}

	TResult<std::shared_ptr<const FAnimationSet>> FAnimationLibrary::ReadSet(int32 Number) const
	{
		if (Number < 0 || Number >= SetCount())
		{
			return MakeError("animations: no such set");
		}
		const auto Index = static_cast<std::size_t>(Number);
		if (Unpacked[Index] == nullptr)
		{
			TResult<FAnimationSet> Set = Unpack(Offsets[Index]);
			if (!Set)
			{
				return Set.Error();
			}
			Keep(Index, std::make_shared<const FAnimationSet>(std::move(Set.Value())));
		}
		return Unpacked[Index];
	}

	void FAnimationLibrary::ReadAll() const
	{
		std::vector<std::shared_ptr<const FAnimationSet>> Fresh(Offsets.size());
		ForEachAtOnce(Offsets.size(),
			[&](std::size_t Index)
			{
				if (Unpacked[Index] != nullptr)
				{
					return;
				}
				if (TResult<FAnimationSet> Set = Unpack(Offsets[Index]))
				{
					Fresh[Index] = std::make_shared<const FAnimationSet>(std::move(Set.Value()));
				}
			});
		for (std::size_t Index = 0; Index < Fresh.size(); ++Index)
		{
			if (Fresh[Index] != nullptr)
			{
				Keep(Index, std::move(Fresh[Index]));
			}
		}
	}

	void FAnimationLibrary::Keep(std::size_t Index, std::shared_ptr<const FAnimationSet> Own) const
	{
		Unpacked[Index] = Change ? Change(static_cast<int32>(Index), std::move(Own)) : std::move(Own);
	}

	TResult<FAnimationSet> FAnimationLibrary::Unpack(std::size_t Offset) const
	{
		FByteReader Reader(Bytes, Offset);
		if (Reader.Text(MarkSize) != "ANIM")
		{
			return MakeError("animations: no set where one should be");
		}
		FAnimationSet Set;
		Set.Animations.resize(Reader.U8());
		Set.Samples.resize(Reader.U8());
		Set.Sprites.resize(Reader.U16());
		Set.FirstSample = Reader.U32();
		std::array<std::array<uint32, 2>, 4> Sizes{};
		for (std::array<uint32, 2>& Part : Sizes)
		{
			Part[0] = Reader.U32();
			Part[1] = Reader.U32();
		}
		std::array<std::vector<uint8>, 4> Parts;
		for (std::size_t Index = 0; Index < Parts.size(); ++Index)
		{
			// A part that would be empty is not there at all.
			if (Sizes[Index][0] != 0)
			{
				Parts[Index] = Reader.Unpack(Sizes[Index][0], Sizes[Index][1]);
			}
		}
		Set.Codes = std::move(Parts[2]);
		if (!Reader.Ok() || !ReadAnimations(Parts[0], Set) || !ReadSprites(Parts[1], Set) || !ReadSamples(Parts[3], Set.Samples))
		{
			return MakeError("animations: a set is damaged");
		}
		return Set;
	}
}
