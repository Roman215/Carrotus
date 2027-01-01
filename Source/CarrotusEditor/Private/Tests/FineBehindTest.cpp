#include "Engine/TextureRenderTarget2D.h"
#include "Misc/AutomationTest.h"
#include "Tests/CardPictures.h"
#include "UObject/StrongObjectPtr.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	/** Three views side by side with nothing in them but what lies behind everything, each made of large patches. */
	class FPatches
	{
	public:
		static constexpr int32 Side = 120;
		static constexpr int32 Scale = 5;
		static constexpr int32 Views = 3;

		FPatches()
			: Target(NewObject<UTextureRenderTarget2D>())
		{
			Frame.Width = Views * Side;
			Frame.Height = Side;
			Frame.Layers.push_back({0, 0, {0, 0, Frame.Width, Side}, Carrotus::FFrameLayer::Dry});
			Frame.Colours[0][0] = {200, 60, 40};
			Frame.Colours[0][1] = {40, 160, 90};
			Frame.Colours[0][2] = {90, 80, 220};
			Frame.Colours[0][3] = {240, 230, 120};
			for (int32 View = 0; View < Views; ++View)
			{
				Frame.Views.emplace_back().Window = {View * Side, 0, Side, Side};
			}

			Carrotus::FFrameGround& Ground = Frame.Views[0].Ground;
			Ground.Image = AddPatches(Carrotus::FFrameGround::Side, Carrotus::FFrameGround::Side, 64);
			Ground.U = 0x123456;
			Ground.V = 0x345678;
			Ground.Far = {140, 130, 120};
			Ground.Sway = 100;
			Ground.Below = 20;

			Carrotus::FFrameBackdrop& Backdrop = Frame.Views[1].Backdrop;
			Backdrop.Image = AddPatches(Carrotus::FFrameBackdrop::Side, Carrotus::FFrameBackdrop::Side, 16);
			Backdrop.StepU = 0x9000;
			Backdrop.StepV = -0x7000;

			constexpr int32 TileCount = 4;
			Carrotus::FFrameFloor& Floor = Frame.Views[2].Floor;
			Floor.Tiles = AddPatches(TileCount * Carrotus::FFrameFloor::TileSize, Carrotus::FFrameFloor::TileSize, 16);
			std::vector<uint8> Map(static_cast<std::size_t>(Carrotus::FFrameFloor::MapSize * Carrotus::FFrameFloor::MapSize));
			for (std::size_t Tile = 0; Tile < Map.size(); ++Tile)
			{
				Map[Tile] = static_cast<uint8>((Tile + Tile / Carrotus::FFrameFloor::MapSize) % TileCount);
			}
			Floor.Map = Sheet.Add(Carrotus::FFrameFloor::MapSize, Carrotus::FFrameFloor::MapSize, Map);
			Floor.FirstRow = 40;
			Floor.Horizon = 34;
			// Close to the map's edge, where it begins again.
			Floor.X = 30;
			Floor.Y = 8000;
			Floor.Column = Side / 2;
			Floor.Row = 100;
			Floor.AheadX = 6;
			Floor.AheadY = -9;
			Floor.AsideX = 9.0 / 4;
			Floor.AsideY = 6.0 / 4;
			Floor.ShadowX = Side / 2;
			Floor.ShadowY = 100;
			Floor.ShadowAcross = 20;
			Floor.ShadowDown = 5;

			Target->InitCustomFormat(Frame.Width * Scale, Side * Scale, PF_B8G8R8A8, true);
			Target->UpdateResourceImmediate(true);
		}

		TArray<FColor> ByCard(const Carrotus::FPictureLook& Look) { return DrawOnCard(Drawing, {Frame, nullptr, 1.0, Sheet, 1, Look}, {Scale, Scale}, *Target); }
		TArray<FColor> ByCore() const { return DrawByCore({Frame, nullptr, 1.0, Sheet, 1, {}}, {Scale, Scale}, {Frame.Width * Scale, Side * Scale}); }

		/** Of a view's pixels, in the middle of one of the game each, so many of a hundred have nearly the same colour in both. */
		static int32 Alike(const TArray<FColor>& One, const TArray<FColor>& Other, int32 View)
		{
			constexpr int32 Nearly = 24;
			int32 Found = 0;
			for (int32 Row = 0; Row < Side; ++Row)
			{
				for (int32 Column = View * Side; Column < (View + 1) * Side; ++Column)
				{
					const int32 Index = (Row * Scale + Scale / 2) * Views * Side * Scale + Column * Scale + Scale / 2;
					const FColor A = One[Index], B = Other[Index];
					Found += FMath::Max3(FMath::Abs(A.R - B.R), FMath::Abs(A.G - B.G), FMath::Abs(A.B - B.B)) <= Nearly ? 1 : 0;
				}
			}
			return Found * 100 / (Side * Side);
		}

		/** So many of the game's pixels in a view show more than one colour. */
		static int32 Divided(const TArray<FColor>& Drawn, int32 View)
		{
			int32 Found = 0;
			for (int32 Row = 0; Row < Side; ++Row)
			{
				for (int32 Column = View * Side; Column < (View + 1) * Side; ++Column)
				{
					const int32 First = Row * Scale * Views * Side * Scale + Column * Scale;
					bool bIsOne = true;
					for (int32 In = 0; In < Scale * Scale; ++In)
					{
						bIsOne &= Drawn[First + In / Scale * Views * Side * Scale + In % Scale] == Drawn[First];
					}
					Found += bIsOne ? 0 : 1;
				}
			}
			return Found;
		}

	private:
		int32 AddPatches(int32 Width, int32 Height, int32 Size)
		{
			std::vector<uint8> Pixels(static_cast<std::size_t>(Width * Height));
			for (int32 Index = 0; Index < Width * Height; ++Index)
			{
				const int32 Across = Index % Width / Size, Down = Index / Width / Size;
				Pixels[static_cast<std::size_t>(Index)] = static_cast<uint8>((Across + 2 * Down) % 4);
			}
			return Sheet.Add(Width, Height, Pixels);
		}

		Carrotus::FImageSheet Sheet;
		Carrotus::FFrame Frame;
		FFrameDrawing Drawing;
		TStrongObjectPtr<UTextureRenderTarget2D> Target;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFineBehindTest, "Carrotus.Presentation.SmoothingShowsWhatLiesBehindAsItIsOnlyFiner",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFineBehindTest::RunTest(const FString&)
{
	FPatches Patches;
	const TArray<FColor> Plain = Patches.ByCore();
	const TArray<FColor> Smooth = Patches.ByCard({true, false, false});
	const TCHAR* const Names[] = {TEXT("the ground"), TEXT("the backdrop"), TEXT("the floor")};
	for (int32 View = 0; View < FPatches::Views; ++View)
	{
		const int32 Alike = FPatches::Alike(Plain, Smooth, View);
		TestTrue(*FString::Printf(TEXT("%s is what it was: %d of 100"), Names[View], Alike), Alike >= 90);
		const int32 Divided = FPatches::Divided(Smooth, View);
		TestTrue(*FString::Printf(TEXT("%s has edges within pixels of the game: %d"), Names[View], Divided), Divided > FPatches::Side);
	}
	return true;
}

#endif
