#include "WholePicture.h"

#include "Jazz2/Picture/ViewContext.h"
#include "Jazz2/Play/StepContext.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** The two pixels a new one lies between, and how many 256ths of the way it is from the first. */
		struct FBetween
		{
			std::size_t First = 0;
			std::size_t Second = 0;
			int32 Way = 0;
		};

		std::vector<FBetween> Between(int32 From, int32 To)
		{
			std::vector<FBetween> Places(static_cast<std::size_t>(To));
			for (int32 Place = 0; Place < To; ++Place)
			{
				const int32 At = std::clamp((2 * Place + 1) * From * 0x80 / To - 0x80, 0, (From - 1) * 0x100);
				const std::size_t First = static_cast<std::size_t>(At >> 8);
				Places[static_cast<std::size_t>(Place)] = {First, std::min(First + 1, static_cast<std::size_t>(From - 1)), At & 0xff};
			}
			return Places;
		}
	}

	void PutParts(const FDrawContext& C, const FColourParts& Parts, int32 X, int32 Y)
	{
		for (int32 Part = 0; Part < static_cast<int32>(Parts.Planes.size()); ++Part)
		{
			FSheetPicture Picture = C.Images.AddOfStep(Parts.Width, Parts.Height, Parts.Planes[static_cast<std::size_t>(Part)], 0);
			Picture.Ink.Colours = C.Colours.Find(EColours::Part, Part);
			Picture.Ink.Below = FInk::AllQuarters;
			FFrameItem& Item = C.Add(ViewLayer::Screen, Picture);
			Item.X = X * Pixel;
			Item.Y = Y * Pixel;
		}
	}

	void PutPicture(const FDrawContext& C, const FScreenPicture& Picture)
	{
		// The sheet that takes it is not as wide as the widest screen.
		constexpr int32 MostAcross = FImageSheet::Width / 2;
		std::vector<uint8> Part;
		for (int32 Left = 0; Left < Picture.Width; Left += MostAcross)
		{
			const int32 Across = std::min(MostAcross, Picture.Width - Left);
			Part.clear();
			for (int32 Row = 0; Row < Picture.Height; ++Row)
			{
				const auto First = Picture.Pixels.begin() + static_cast<std::ptrdiff_t>(Row) * Picture.Width + Left;
				Part.insert(Part.end(), First, First + Across);
			}
			FSheetPicture OnSheet = C.Images.AddOfStep(Across, Picture.Height, Part, 0);
			OnSheet.Ink = {};
			C.Add(ViewLayer::Screen, OnSheet).X = Left * Pixel;
		}
	}

	void FWholePicture::Set(int32 InWidth, int32 InHeight, std::span<const uint8> InPixels, const FColourSet& InColours)
	{
		Width = InWidth;
		Height = InHeight;
		Pixels.assign(InPixels.begin(), InPixels.end());
		if (!OnStage || Own != InColours)
		{
			Own = InColours;
			OnStage.emplace(Own);
		}
		bIsFitted = false;
	}

	const FColourParts& FWholePicture::FitTo(const FMenuStage& Stage)
	{
		const int32 NewHeight = Stage.Height();
		const int32 NewWidth = std::min(Stage.Width(), NewHeight * 4 / 3);
		if (bIsFitted && Fitted.Width == NewWidth && Fitted.Height == NewHeight)
		{
			return Fitted;
		}
		bIsFitted = true;
		Fitted.Width = NewWidth;
		Fitted.Height = NewHeight;
		for (std::vector<uint8>& Plane : Fitted.Planes)
		{
			Plane.resize(static_cast<std::size_t>(NewWidth) * static_cast<std::size_t>(NewHeight));
		}
		const std::vector<FBetween> Across = Between(Width, NewWidth);
		const std::vector<FBetween> Down = Between(Height, NewHeight);
		std::size_t Place = 0;
		for (const FBetween& Row : Down)
		{
			const uint8* const Above = Pixels.data() + Row.First * static_cast<std::size_t>(Width);
			const uint8* const Below = Pixels.data() + Row.Second * static_cast<std::size_t>(Width);
			for (const FBetween& Column : Across)
			{
				const std::array<const FColour*, 4> Four{&Own[Above[Column.First]], &Own[Above[Column.Second]], &Own[Below[Column.First]], &Own[Below[Column.Second]]};
				for (std::size_t Part = 0; Part < Fitted.Planes.size(); ++Part)
				{
					const int32 Over = (*Four[0])[Part] * (0x100 - Column.Way) + (*Four[1])[Part] * Column.Way;
					const int32 Under = (*Four[2])[Part] * (0x100 - Column.Way) + (*Four[3])[Part] * Column.Way;
					Fitted.Planes[Part][Place] = static_cast<uint8>((Over * (0x100 - Row.Way) + Under * Row.Way + 0x8000) >> 16);
				}
				++Place;
			}
		}
		return Fitted;
	}

	void FWholePicture::Begin(FMenuStage& Stage, int32 Light)
	{
		FitTo(Stage);
		Stage.BeginPlain(*OnStage, Light);
		PutParts(Stage.OnPage(), Fitted, LeftOn(Stage), 0);
	}
}
