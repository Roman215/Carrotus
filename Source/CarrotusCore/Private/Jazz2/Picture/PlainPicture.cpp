#include "Jazz2/Picture/PlainPicture.h"

#include "Jazz2/Formats/AnimationLibrary.h"

#include <algorithm>
#include <span>

namespace Carrotus::Jazz2
{
	FPlainPicture PlainPictureOf(const FAnimationSet& Set, int32 Animation, std::size_t Frame)
	{
		if (static_cast<std::size_t>(Animation) >= Set.Animations.size() || Frame >= Set.Animations[static_cast<std::size_t>(Animation)].Count)
		{
			return {};
		}
		const std::size_t Number = Set.Animations[static_cast<std::size_t>(Animation)].First + Frame;
		if (Number >= Set.Sprites.size())
		{
			return {};
		}
		const FSprite& Sprite = Set.Sprites[Number];
		FPlainPicture Picture{Sprite.Width, Sprite.Height, Sprite.Hot.X, Sprite.Hot.Y, {}};
		Picture.Pixels.resize(std::size_t{Sprite.Width} * Sprite.Height);
		for (int32 Row = 0; Row < Sprite.Height; ++Row)
		{
			Set.EachRun(Sprite, Row, [&](int32 Column, std::span<const uint8> Run) { std::ranges::copy(Run, Picture.Pixels.begin() + Row * Sprite.Width + Column); });
		}
		return Picture;
	}
}
