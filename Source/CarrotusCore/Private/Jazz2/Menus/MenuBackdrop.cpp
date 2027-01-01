#include "MenuBackdrop.h"

#include "Foundation/FixedSine.h"

#include <algorithm>
#include <optional>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 TimePerPicture = 16;

		template <std::size_t Size>
		std::optional<FError> ReadTexture(const FDataLibrary& Library, std::string_view Name, std::array<uint8, Size>& Texture)
		{
			const TResult<std::vector<uint8>> Bytes = Library.Read(Name);
			if (!Bytes)
			{
				return Bytes.Error();
			}
			if (Bytes.Value().size() < Size)
			{
				return MakeError("the menus' background is smaller than it should be");
			}
			std::copy_n(Bytes.Value().begin(), Size, Texture.begin());
			return std::nullopt;
		}

		/** A sine or cosine of a turn that also zooms. */
		int32 Turned(int32 Part, int32 Zoom)
		{
			return Part * 0x4000 / Zoom;
		}
	}

	TResult<FMenuBackdrop> FMenuBackdrop::Read(const FDataLibrary& Library)
	{
		FMenuBackdrop Made;
		for (const std::optional<FError>& Error : {ReadTexture(Library, "Menu.Texture.16x16", Made.Small), ReadTexture(Library, "Menu.Texture.32x32", Made.Middle), ReadTexture(Library, "Menu.Texture.128x128", Made.Large)})
		{
			if (Error)
			{
				return *Error;
			}
		}
		return Made;
	}

	void FMenuBackdrop::Step(FPlayImages& Images, FFrameView& View)
	{
		constexpr uint8 MiddleIsOwnFrom = 0xd0;
		constexpr uint8 LargeIsOwnFrom = 0xe0;
		constexpr int32 SmallMask = SmallSide - 1;
		constexpr int32 MiddleMask = MiddleSide - 1;
		Time += TimePerPicture;

		std::array<uint8, MiddleSide * MiddleSide> InMiddle = Middle;
		const int32 SmallZoom = Cosine(Time / 16) / 16 + 0x3000;
		const int32 Across = Turned(Sine(-(Time / 8)), SmallZoom);
		const int32 Down = Turned(Cosine(-(Time / 8)), SmallZoom);
		for (int32 Place = 0; Place < static_cast<int32>(InMiddle.size()); ++Place)
		{
			const int32 X = Place & MiddleMask;
			const int32 Y = Place / static_cast<int32>(MiddleSide);
			if (InMiddle[static_cast<std::size_t>(Place)] < MiddleIsOwnFrom)
			{
				const int32 Column = ((Down - Across) * 8 + X * Across - Y * Down) >> 16 & SmallMask;
				const int32 Row = (-(Down + Across) * 8 + X * Down + Y * Across) >> 16 & SmallMask;
				InMiddle[static_cast<std::size_t>(Place)] = Small[static_cast<std::size_t>(Row * static_cast<int32>(SmallSide) + Column)];
			}
		}

		std::array<uint8, LargeSide * LargeSide> Whole = Large;
		const int32 Aside = Sine(Time / 8) >> 10;
		const int32 Lower = Cosine(Time / 16) >> 10;
		for (int32 Place = 0; Place < static_cast<int32>(Whole.size()); ++Place)
		{
			if (Whole[static_cast<std::size_t>(Place)] < LargeIsOwnFrom)
			{
				const int32 Column = (Aside + Place) & MiddleMask;
				const int32 Row = (Lower + Place / static_cast<int32>(LargeSide)) & MiddleMask;
				Whole[static_cast<std::size_t>(Place)] = InMiddle[static_cast<std::size_t>(Row * static_cast<int32>(MiddleSide) + Column)];
			}
		}
		View.Backdrop.Image = Images.AddOfStep(static_cast<int32>(LargeSide), static_cast<int32>(LargeSide), Whole, 0).Image;

		// The original turns by whole steps of its circle, one every other picture; what it leaves out would be seen to jump.
		const int32 Zoom = Sine(Time / 16) / 32 + 0x3000;
		const auto Halfway = [this](int32 Quarter) { return (Sine(Time / 32 + Quarter) + Sine((Time + TimePerPicture) / 32 + Quarter)) / 2; };
		View.Backdrop.StepU = Turned(Halfway(0), Zoom);
		View.Backdrop.StepV = Turned(Halfway(0x100), Zoom);
	}
}
