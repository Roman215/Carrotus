#include "Engine/TextureRenderTarget2D.h"
#include "Misc/AutomationTest.h"
#include "Presentation/FrameDrawing.h"
#include "Support/ManyThings.h"
#include "Tests/CardPictures.h"
#include "UObject/StrongObjectPtr.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	namespace Game = Carrotus;
	using Game::Tests::EManyThings;
	using Game::Tests::FManyThings;

	/** Nearly: a colour may be so many steps away. */
	void CompareSteps(FAutomationTestBase& Test, FManyThings& Things, int32 Nearly, FFrameDrawing& Drawing, Game::FPixelScale Scale, FIntPoint Size,
		UTextureRenderTarget2D& Target)
	{
		for (const double Alpha : {0.0, 0.37, 1.0})
		{
			Things.MakeOfStep();
			const Carrotus::FFrameShown Shown{Things.After, &Things.Before, Alpha, Things.Sheet, 1};
			const TArray<FColor> Drawn = DrawOnCard(Drawing, Shown, Scale, Target);
			const TArray<FColor> Wanted = DrawByCore(Shown, Scale, Size);
			if (!Test.TestEqual(TEXT("pixels read back"), Drawn.Num(), Wanted.Num()))
			{
				return;
			}
			int32 Wrong = 0, First = INDEX_NONE, Most = 0;
			for (int32 Index = 0; Index < Drawn.Num(); ++Index)
			{
				const int32 Off = FMath::Max3(FMath::Abs(Drawn[Index].R - Wanted[Index].R), FMath::Abs(Drawn[Index].G - Wanted[Index].G),
					FMath::Abs(Drawn[Index].B - Wanted[Index].B));
				if (Off > Nearly)
				{
					First = Wrong++ == 0 ? Index : First;
					Most = FMath::Max(Most, Off);
				}
			}
			if (Wrong > 0)
			{
				Test.AddError(FString::Printf(TEXT("At %d by %d, %.2f of the way, %d pixels are not the core's, by up to %d, the first at (%d, %d): %s instead of %s"),
					Scale.X, Scale.Y, Alpha, Wrong, Most, First % Size.X, First / Size.X, *Drawn[First].ToString(), *Wanted[First].ToString()));
			}
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFrameDrawingTest, "Carrotus.Presentation.TheCardDrawsAFrameAsTheCoresRasterDoes",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFrameDrawingTest::RunTest(const FString&)
{
	// Less wide than the frame at the largest scale: its edges are cut off there.
	const FIntPoint Size(1100, 700);
	const TStrongObjectPtr<UTextureRenderTarget2D> Target(NewObject<UTextureRenderTarget2D>());
	Target->InitCustomFormat(Size.X, Size.Y, PF_B8G8R8A8, true);
	Target->UpdateResourceImmediate(true);
	for (const EManyThings Kind : {EManyThings::Plain, EManyThings::InViews, EManyThings::InViewsTranslucent})
	{
		AddInfo(FString::Printf(TEXT("Many things %d"), static_cast<int32>(Kind)));
		// A card mixes what is seen through as exactly as it likes, and the light shows that twice as large.
		const int32 Nearly = Kind == EManyThings::InViewsTranslucent ? 2 : 0;
		FManyThings Things(Kind);
		FFrameDrawing Drawing;
		for (const Game::FPixelScale Scale : {Game::FPixelScale{1, 1}, Game::FPixelScale{3, 3}, Game::FPixelScale{3, 4}, Game::FPixelScale{5, 6}})
		{
			if (Scale.X == 5)
			{
				// The sheet is on the card already: only these go there.
				Things.ReplaceSome();
			}
			CompareSteps(*this, Things, Nearly, Drawing, Scale, Size, *Target);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGrowingSheetTest, "Carrotus.Presentation.ImagesThatComeLaterReachTheCard",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGrowingSheetTest::RunTest(const FString&)
{
	constexpr int32 Side = 40;
	const FIntPoint Size(320, 200);
	const TStrongObjectPtr<UTextureRenderTarget2D> Target(NewObject<UTextureRenderTarget2D>());
	Target->InitCustomFormat(Size.X, Size.Y, PF_B8G8R8A8, true);
	Target->UpdateResourceImmediate(true);
	Game::FImageSheet Sheet;
	Game::FFrame Frame;
	Frame.Width = Size.X;
	Frame.Height = Size.Y;
	Frame.Layers = {{.Window = {0, 0, Size.X, Size.Y}}};
	Frame.Colours.resize(1);
	for (int32 Colour = 0; Colour < 256; ++Colour)
	{
		Frame.Colours[0][Colour] = {static_cast<uint8>(Colour), static_cast<uint8>(255 - Colour), 100};
	}
	FFrameDrawing Drawing;
	// The second finds room beside the first, the third makes the sheet higher.
	for (const int32 Rows : {Side, Side, 3 * Side})
	{
		Game::FFrameItem Item;
		Item.X = 10 + Sheet.ImageCount() * (Side + 10);
		Item.Image = Sheet.Add(Side, Rows, std::vector<uint8>(static_cast<std::size_t>(Side * Rows), static_cast<uint8>(50 * (Sheet.ImageCount() + 1))));
		Frame.Items.push_back(Item);
		const Carrotus::FFrameShown Shown{.Latest = Frame, .Sheet = Sheet, .SheetNumber = 1};
		TestTrue(TEXT("It is shown as by the core"), DrawOnCard(Drawing, Shown, {1, 1}, *Target) == DrawByCore(Shown, {1, 1}, Size));
	}
	return true;
}

#endif
