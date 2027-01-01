#include "Jazz1/Formats/SceneAnimation.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint16 Tag(char First, char Second)
		{
			return static_cast<uint16>(static_cast<uint8>(First) | static_cast<uint8>(Second) << 8);
		}

		std::optional<ESceneFrameCoding> CodingOf(uint16 Kind)
		{
			switch (Kind)
			{
			case 0:
				return ESceneFrameCoding::Same;
			case Tag('1', '1'):
				return ESceneFrameCoding::Packed;
			case Tag('1', 'L'):
			case Tag(']', '['):
				return ESceneFrameCoding::Rows;
			case Tag('F', 'F'):
			case Tag('R', 'C'):
				return ESceneFrameCoding::Changes;
			default:
				return {};
			}
		}
	}

	FSceneAnimation ReadSceneAnimation(std::span<const uint8> Bytes, std::size_t Start)
	{
		constexpr uint16 Head = Tag('A', 'N');
		/** Colours, which nothing takes: the page has the same. */
		constexpr uint16 Colours = Tag('P', 'L');
		constexpr uint16 End = Tag('_', 'E');
		constexpr uint16 FromStart = Tag('R', 'R');
		constexpr uint16 LastBeforeSecond = Tag('R', 'C');

		FSceneAnimation Animation;
		FPackedFile File(Bytes, Start);
		for (;;)
		{
			const uint16 Kind = File.U16();
			const uint16 Size = File.U16();
			const std::size_t Place = File.Tell();
			File.Skip(Size);
			if (File.HasFailed())
			{
				return {};
			}
			if (Kind == Head || Kind == Colours)
			{
				continue;
			}
			if (Kind == End)
			{
				return Animation;
			}
			if (Kind == FromStart)
			{
				Animation.Next = 0;
				return Animation;
			}
			const std::optional<ESceneFrameCoding> Coding = CodingOf(Kind);
			if (!Coding)
			{
				return {};
			}
			Animation.Frames.push_back({*Coding, static_cast<uint32>(Place), Size});
			if (Kind == LastBeforeSecond)
			{
				Animation.Next = 1;
				return Animation.Frames.size() > 1 ? Animation : FSceneAnimation();
			}
		}
	}
}
