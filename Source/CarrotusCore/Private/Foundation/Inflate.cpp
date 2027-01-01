#include "Foundation/Inflate.h"

#include "Foundation/LittleEndian.h"

#include <algorithm>

namespace Carrotus
{
	namespace
	{
		constexpr int32 EndOfBlock = 256;
		constexpr std::array<uint16, 29> LengthBases{
			3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
		constexpr std::array<uint8, 29> LengthBits{0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
		constexpr std::array<uint16, 30> DistanceBases{1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537,
			2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
		constexpr std::array<uint8, 30> DistanceBits{
			0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
	}

	bool FInflater::FCodes::Make(std::span<const uint8> Lengths)
	{
		Quick.fill(0);
		Counts.fill(0);
		for (const uint8 Length : Lengths)
		{
			++Counts[Length];
		}
		Counts[0] = 0;
		int32 Free = 1;
		std::array<uint16, LongestCode + 2> Firsts{};
		std::array<uint16, LongestCode + 2> Codes{};
		for (std::size_t Length = 1; Length <= LongestCode; ++Length)
		{
			Free = Free * 2 - Counts[Length];
			if (Free < 0)
			{
				return false;
			}
			Firsts[Length + 1] = static_cast<uint16>(Firsts[Length] + Counts[Length]);
			Codes[Length + 1] = static_cast<uint16>((Codes[Length] + Counts[Length]) << 1);
		}
		for (std::size_t Symbol = 0; Symbol < Lengths.size(); ++Symbol)
		{
			const std::size_t Length = Lengths[Symbol];
			if (Length == 0)
			{
				continue;
			}
			Symbols[Firsts[Length]++] = static_cast<uint16>(Symbol);
			const uint32 Code = Codes[Length]++;
			if (Length <= QuickBits)
			{
				// A code stands in the stream with its highest bit first.
				uint32 Turned = 0;
				for (std::size_t Bit = 0; Bit < Length; ++Bit)
				{
					Turned |= (Code >> Bit & 1) << (Length - 1 - Bit);
				}
				for (std::size_t Index = Turned; Index < Quick.size(); Index += std::size_t{1} << Length)
				{
					Quick[Index] = static_cast<uint16>(Length << 12 | Symbol);
				}
			}
		}
		return true;
	}

	FInflater::FInflater(std::span<const uint8> Packed) : Bits{.Packed = Packed}
	{
		constexpr uint8 MethodMask = 0x0f;
		constexpr uint8 Deflated = 8;
		constexpr uint8 HasDictionary = 0x20;
		if (Packed.size() < 2 || (Packed[0] & MethodMask) != Deflated || (Packed[0] << 8 | Packed[1]) % 31 != 0 || (Packed[1] & HasDictionary) != 0)
		{
			Part = EPart::Damaged;
		}
		Bits.At = 2;
	}

	inline void FInflater::FBits::Fill()
	{
		constexpr int32 BitsOfByte = 8;
		constexpr int32 AllBits = 64;
		if (At + sizeof(uint64) <= Packed.size())
		{
			// The part of a byte that no longer fits is there already when it is added again.
			Next |= (LittleEndian::ReadU32(Packed, At) | static_cast<uint64>(LittleEndian::ReadU32(Packed, At + sizeof(uint32))) << 32) << Count;
			const int32 Added = (AllBits - 1 - Count) / BitsOfByte;
			At += static_cast<std::size_t>(Added);
			Count += Added * BitsOfByte;
			return;
		}
		for (; Count < AllBits - BitsOfByte && At < Packed.size(); Count += BitsOfByte)
		{
			Next |= static_cast<uint64>(Packed[At++]) << Count;
		}
	}

	inline uint32 FInflater::FBits::Take(int32 Wanted)
	{
		if (Count < Wanted)
		{
			Fill();
			if (Count < Wanted)
			{
				bFailed = true;
				return 0;
			}
		}
		const auto Value = static_cast<uint32>(Next & ((uint64{1} << Wanted) - 1));
		Next >>= Wanted;
		Count -= Wanted;
		return Value;
	}

	void FInflater::FBits::GoToByte()
	{
		At -= static_cast<std::size_t>(Count / 8);
		Next = 0;
		Count = 0;
	}

	inline int32 FInflater::FBits::Symbol(const FCodes& Codes)
	{
		if (Count < LongestCode)
		{
			Fill();
		}
		if (const uint16 Entry = Codes.Quick[static_cast<std::size_t>(Next & ((1u << QuickBits) - 1))]; Entry != 0 && Entry >> 12 <= Count)
		{
			Next >>= Entry >> 12;
			Count -= Entry >> 12;
			return Entry & 0x0fff;
		}
		int32 Code = 0;
		int32 First = 0;
		int32 Index = 0;
		for (int32 Length = 1; Length <= std::min(LongestCode, Count); ++Length)
		{
			Code |= static_cast<int32>(Next >> (Length - 1) & 1);
			const int32 OfLength = Codes.Counts[static_cast<std::size_t>(Length)];
			if (Code - First < OfLength)
			{
				Next >>= Length;
				Count -= Length;
				return Codes.Symbols[static_cast<std::size_t>(Index + Code - First)];
			}
			Index += OfLength;
			First = (First + OfLength) << 1;
			Code <<= 1;
		}
		bFailed = true;
		return EndOfBlock;
	}

	bool FInflater::ReadCodes()
	{
		constexpr std::array<uint8, 19> Order{16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
		constexpr int32 RepeatLast = 16;
		constexpr int32 FewZeros = 17;

		const std::size_t LetterCount = Bits.Take(5) + 257;
		const std::size_t DistanceCount = Bits.Take(5) + 1;
		const std::size_t OrderCount = Bits.Take(4) + 4;
		std::array<uint8, 19> OfLengths{};
		for (std::size_t Index = 0; Index < OrderCount; ++Index)
		{
			OfLengths[Order[Index]] = static_cast<uint8>(Bits.Take(3));
		}
		std::array<uint8, 288 + 32> Lengths{};
		if (LetterCount > 286 || DistanceCount > 30 || !Letters.Make(OfLengths))
		{
			return false;
		}
		for (std::size_t Index = 0; Index < LetterCount + DistanceCount;)
		{
			const int32 Next = Bits.Symbol(Letters);
			if (Bits.bFailed)
			{
				return false;
			}
			if (Next < RepeatLast)
			{
				Lengths[Index++] = static_cast<uint8>(Next);
				continue;
			}
			if (Next == RepeatLast && Index == 0)
			{
				return false;
			}
			const uint8 Value = Next == RepeatLast ? Lengths[Index - 1] : uint8{0};
			const std::size_t Count = Next == RepeatLast ? 3 + Bits.Take(2) : Next == FewZeros ? 3 + Bits.Take(3) : 11 + Bits.Take(7);
			if (Index + Count > LetterCount + DistanceCount)
			{
				return false;
			}
			std::fill_n(Lengths.begin() + static_cast<std::ptrdiff_t>(Index), Count, Value);
			Index += Count;
		}
		const std::span<const uint8> All(Lengths);
		return Letters.Make(All.first(LetterCount)) && Distances.Make(All.subspan(LetterCount, DistanceCount));
	}

	void FInflater::BeginBlock()
	{
		if (bIsLast)
		{
			Part = EPart::End;
			return;
		}
		bIsLast = Bits.Take(1) != 0;
		const uint32 Kind = Bits.Take(2);
		if (Bits.bFailed)
		{
			Part = EPart::Damaged;
			return;
		}
		if (Kind == 0)
		{
			Bits.GoToByte();
			const uint32 Size = Bits.Take(16);
			const uint32 Check = Bits.Take(16);
			Bits.GoToByte();
			StoredLeft = Size;
			Part = Bits.bFailed || (Size ^ Check) != 0xffff ? EPart::Damaged : EPart::Stored;
		}
		else if (Kind == 1)
		{
			std::array<uint8, 288> Lengths{};
			std::fill_n(Lengths.begin(), 144, uint8{8});
			std::fill_n(Lengths.begin() + 144, 112, uint8{9});
			std::fill_n(Lengths.begin() + 256, 24, uint8{7});
			std::fill_n(Lengths.begin() + 280, 8, uint8{8});
			Letters.Make(Lengths);
			std::array<uint8, 30> Fives{};
			Fives.fill(5);
			Distances.Make(Fives);
			Part = EPart::Codes;
		}
		else
		{
			Part = Kind == 2 && ReadCodes() && !Bits.bFailed ? EPart::Codes : EPart::Damaged;
		}
	}

	bool FInflater::ReadCopy(FBits& From, std::size_t Length, std::size_t Written)
	{
		if (Length >= LengthBases.size())
		{
			return false;
		}
		const std::size_t Count = LengthBases[Length] + From.Take(LengthBits[Length]);
		const auto Distance = static_cast<std::size_t>(From.Symbol(Distances));
		if (Distance >= DistanceBases.size())
		{
			return false;
		}
		CopyDistance = DistanceBases[Distance] + From.Take(DistanceBits[Distance]);
		CopyLeft = From.bFailed || CopyDistance > Written ? 0 : Count;
		return CopyLeft > 0;
	}

	std::size_t FInflater::Copy(std::span<uint8> Out, std::size_t Next)
	{
		const std::size_t End = Next + std::min(CopyLeft, Out.size() - Next);
		CopyLeft -= End - Next;
		for (; Next < std::min(CopyDistance, End); ++Next)
		{
			Out[Next] = Window[(Before + Next - CopyDistance) % WindowSize];
		}
		// It may go on into what it has just copied.
		for (; Next < End; ++Next)
		{
			Out[Next] = Out[Next - CopyDistance];
		}
		return Next;
	}

	std::size_t FInflater::ReadLetters(std::span<uint8> Out, std::size_t Next)
	{
		// On bits of its own: a byte written could be anything's as far as the compiler knows, and it would look at all of them anew.
		FBits From = Bits;
		while (Next < Out.size())
		{
			const int32 Code = From.Symbol(Letters);
			if (Code < EndOfBlock)
			{
				Out[Next++] = static_cast<uint8>(Code);
				continue;
			}
			if (Code == EndOfBlock)
			{
				Part = EPart::Header;
				break;
			}
			if (!ReadCopy(From, static_cast<std::size_t>(Code - EndOfBlock - 1), Before + Next))
			{
				From.bFailed = true;
				break;
			}
			Next = Copy(Out, Next);
		}
		Bits = From;
		Part = From.bFailed ? EPart::Damaged : Part;
		return Next;
	}

	std::size_t FInflater::ReadStored(std::span<uint8> Out, std::size_t Next)
	{
		const std::size_t Count = std::min(StoredLeft, Out.size() - Next);
		if (Bits.Packed.size() - Bits.At < Count)
		{
			Part = EPart::Damaged;
			return Next;
		}
		std::ranges::copy(Bits.Packed.subspan(Bits.At, Count), Out.begin() + static_cast<std::ptrdiff_t>(Next));
		Bits.At += Count;
		StoredLeft -= Count;
		Part = StoredLeft == 0 ? EPart::Header : Part;
		return Next + Count;
	}

	void FInflater::Remember(std::span<const uint8> Out)
	{
		Window.resize(WindowSize);
		for (std::size_t Index = Out.size() - std::min(Out.size(), WindowSize); Index < Out.size(); ++Index)
		{
			Window[(Before + Index) % WindowSize] = Out[Index];
		}
		Before += Out.size();
	}

	bool FInflater::Read(std::span<uint8> Out)
	{
		std::size_t Next = 0;
		while (Next < Out.size())
		{
			if (CopyLeft > 0)
			{
				Next = Copy(Out, Next);
			}
			else if (Part == EPart::Codes)
			{
				Next = ReadLetters(Out, Next);
			}
			else if (Part == EPart::Stored)
			{
				Next = ReadStored(Out, Next);
			}
			else if (Part == EPart::Header)
			{
				BeginBlock();
			}
			else
			{
				return false;
			}
		}
		Remember(Out);
		return Part != EPart::Damaged;
	}

	TResult<std::vector<uint8>> Inflate(std::span<const uint8> Packed, std::size_t Size)
	{
		std::vector<uint8> Out(Size);
		FInflater Inflater(Packed);
		if (!Inflater.Read(Out))
		{
			return MakeError("packed data is damaged");
		}
		return Out;
	}
}
