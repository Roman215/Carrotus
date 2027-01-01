#include "Engine/TextureRenderTarget2D.h"
#include "Misc/AutomationTest.h"
#include "Presentation/FrameDrawing.h"
#include "RenderingThread.h"
#include "TextureResource.h"
#include "UObject/StrongObjectPtr.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	/** A stair of large pixels on black, and a box that shines beside it, or a picture of one grey. */
	class FLookedAt
	{
	public:
		static constexpr int32 Side = 40;
		static constexpr int32 Scale = 6;
		static constexpr int32 Stair = 16;
		static constexpr int32 BoxAt = 28;
		static constexpr int32 BoxSide = 6;
		static constexpr int32 LampAt = 12;
		static constexpr int32 LampSide = 4;
		static constexpr uint8 White = 1;
		static constexpr uint8 Grey = 2;

		FLookedAt()
			: Target(NewObject<UTextureRenderTarget2D>())
		{
			Frame.Width = Side;
			Frame.Height = Side;
			ShowOneWindow();
			Frame.Colours[0][White] = {250, 250, 250};
			Frame.Colours[0][Grey] = {128, 128, 128};
			std::vector<uint8> Pixels(static_cast<std::size_t>(Stair * Stair), 0);
			for (int32 Row = 0; Row < Stair; ++Row)
			{
				std::fill_n(Pixels.begin() + Row * Stair, Row + 1, White);
			}
			Image = Sheet.Add(Stair, Stair, Pixels);
			Target->InitCustomFormat(Side * Scale, Side * Scale, PF_B8G8R8A8, true);
			Target->UpdateResourceImmediate(true);
		}

		void ShowStairAndBox(uint8 Shines)
		{
			Frame.Items.clear();
			Carrotus::FFrameItem& Steps = Frame.Items.emplace_back();
			Steps.X = 4;
			Steps.Y = 4;
			Steps.Image = Image;
			Steps.Ink = Carrotus::FInk::Clearing(0);
			AddFill(BoxAt, BoxSide, White).Ink.Shines = Shines;
		}

		void ShowGrey()
		{
			Frame.Items.clear();
			AddFill(0, Side, Grey);
		}

		/** Two windows of grey side by side, both lit or none, and a box that shines in the left one, near the middle. */
		void ShowTwoWindows(bool bLit)
		{
			Frame.Items.clear();
			Frame.Layers.clear();
			for (int32 Window = 0; Window < 2; ++Window)
			{
				Frame.Layers.push_back({.Window = {Window * Side / 2, 0, Side / 2, Side}, .bIsLit = bLit});
				AddFill(0, Side, Grey).Layer = static_cast<uint8>(Window);
			}
			AddFill(LampAt, LampSide, White).Ink.Shines = Carrotus::FInk::AllQuarters;
		}

		void ShowOneWindow()
		{
			Frame.Layers = {{0, 0, {0, 0, Side, Side}, Carrotus::FFrameLayer::Dry}};
		}

		TArray<FColor> Draw(const Carrotus::FPictureLook& Look)
		{
			FTextureRenderTargetResource* const Resource = Target->GameThread_GetRenderTargetResource();
			Drawing.Draw({Frame, nullptr, 1.0, Sheet, 1, Look}, {Scale, Scale}, *Resource);
			FlushRenderingCommands();
			TArray<FColor> Pixels;
			Resource->ReadPixels(Pixels);
			return Pixels;
		}

		static int32 IndexOf(int32 X, int32 Y) { return Y * Side * Scale + X; }

	private:
		Carrotus::FFrameItem& AddFill(int32 At, int32 Size, uint8 Colour)
		{
			Carrotus::FFrameItem& Fill = Frame.Items.emplace_back();
			Fill.Kind = Carrotus::EFrameItem::Fill;
			Fill.X = At;
			Fill.Y = At;
			Fill.Source = {0, 0, Size, Size};
			Fill.Ink = Carrotus::FInk::Solid(Colour);
			return Fill;
		}

		Carrotus::FImageSheet Sheet;
		Carrotus::FFrame Frame;
		int32 Image = 0;
		FFrameDrawing Drawing;
		TStrongObjectPtr<UTextureRenderTarget2D> Target;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPictureLookTest, "Carrotus.Presentation.ALookChangesWhatItIsForAndNothingElse",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPictureLookTest::RunTest(const FString&)
{
	FLookedAt Things;
	Things.ShowStairAndBox(0);
	const TArray<FColor> Plain = Things.Draw({});
	TestTrue(TEXT("nothing glows where nothing shines"), Things.Draw({false, true, false}) == Plain);

	// Smoothing leaves every pixel's middle alone, and halves the steps of a slanting line, half of each on both of its sides.
	const TArray<FColor> Smoothed = Things.Draw({true, false, false});
	int32 Darker = 0, Brighter = 0, MiddlesChanged = 0;
	for (int32 Y = 0; Y < FLookedAt::Side * FLookedAt::Scale; ++Y)
	{
		for (int32 X = 0; X < FLookedAt::Side * FLookedAt::Scale; ++X)
		{
			const int32 Index = FLookedAt::IndexOf(X, Y);
			Darker += Smoothed[Index].G < Plain[Index].G ? 1 : 0;
			Brighter += Smoothed[Index].G > Plain[Index].G ? 1 : 0;
			const bool bIsMiddle = X % FLookedAt::Scale / 2 == 1 && Y % FLookedAt::Scale / 2 == 1;
			MiddlesChanged += bIsMiddle && Smoothed[Index] != Plain[Index] ? 1 : 0;
		}
	}
	// Each step has six of its 36 pixels in the corner that changes.
	constexpr int32 AllSteps = (FLookedAt::Stair - 1) * 6;
	TestTrue(TEXT("steps are filled"), Brighter >= AllSteps);
	TestTrue(TEXT("and cut"), Darker >= AllSteps);
	TestEqual(TEXT("middles of pixels changed"), MiddlesChanged, 0);

	Things.ShowStairAndBox(Carrotus::FInk::AllQuarters);
	const TArray<FColor> Glowing = Things.Draw({false, true, false});
	const int32 BesideBox = FLookedAt::IndexOf((FLookedAt::BoxAt - 1) * FLookedAt::Scale, (FLookedAt::BoxAt + 2) * FLookedAt::Scale);
	TestEqual(TEXT("black beside the box"), static_cast<int32>(Plain[BesideBox].G), 0);
	TestTrue(TEXT("a glow beside the box"), Glowing[BesideBox].G > 40);
	bool bIsDarker = false;
	for (int32 Index = 0; Index < Plain.Num(); ++Index)
	{
		bIsDarker |= Glowing[Index].G < Plain[Index].G;
	}
	TestFalse(TEXT("a glow makes something darker"), bIsDarker);

	// Light brightens the level it is in, more on the near side of things than far away, and nothing else.
	TestTrue(TEXT("nothing is lit where nothing shines"), [&Things]
	{
		Things.ShowGrey();
		return Things.Draw({}) == Things.Draw({false, false, false, true});
	}());
	const auto GreyAt = [](const TArray<FColor>& Pixels, int32 X) { return static_cast<int32>(Pixels[FLookedAt::IndexOf(X * FLookedAt::Scale, FLookedAt::LampAt * FLookedAt::Scale)].G); };
	Things.ShowTwoWindows(false);
	const TArray<FColor> Far = Things.Draw({false, false, false, true});
	TestEqual(TEXT("what is far away beside the lamp"), GreyAt(Far, FLookedAt::LampAt - 2), 128);
	Things.ShowTwoWindows(true);
	const TArray<FColor> Lit = Things.Draw({false, false, false, true});
	TestTrue(TEXT("the level beside the lamp is lit"), GreyAt(Lit, FLookedAt::LampAt - 2) > 150);
	TestTrue(TEXT("less so further away"), GreyAt(Lit, 0) < GreyAt(Lit, FLookedAt::LampAt - 2));
	TestEqual(TEXT("the other window"), GreyAt(Lit, FLookedAt::Side / 2 + 3), 128);
	Things.ShowOneWindow();

	// A tube has dark lines and stripes, and what is grey is as bright on the whole.
	Things.ShowGrey();
	const TArray<FColor> OnTube = Things.Draw({false, false, true});
	double Light = 0;
	uint8 Least = 255, Most = 0;
	for (const FColor& Pixel : OnTube)
	{
		Light += FMath::Square(Pixel.R / 255.0) + FMath::Square(Pixel.G / 255.0) + FMath::Square(Pixel.B / 255.0);
		Least = FMath::Min(Least, Pixel.G);
		Most = FMath::Max(Most, Pixel.G);
	}
	const double Even = 3 * FMath::Square(128 / 255.0);
	TestEqual(TEXT("light of a grey tube to that of a flat grey"), Light / OnTube.Num() / Even, 1.0, 0.12);
	TestTrue(TEXT("lines are seen"), Most - Least > 25);
	return true;
}

#endif
