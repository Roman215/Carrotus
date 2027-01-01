#include "Presentation/FrameDrawing.h"

#include "Presentation/FramePasses.h"
#include "RHICommandList.h"
#include "RenderingThread.h"
#include "UnrealClient.h"

struct FSheetOnCard
{
	FTextureRHIRef Texture;
};

namespace
{
	/** A part of a sheet that has other pixels now, on its way to the card. */
	struct FSentImage
	{
		FUpdateTextureRegion2D Region;
		TArray<uint8> Pixels;
	};

	void SendWholeSheet(const Carrotus::FImageSheet& Sheet, const TSharedRef<FSheetOnCard, ESPMode::ThreadSafe>& Card)
	{
		const FIntPoint Size(Carrotus::FImageSheet::Width, Sheet.Height());
		ENQUEUE_RENDER_COMMAND(SendGameSheet)(
			[Card, Size, Pixels = TArray<uint8>(Sheet.AllPixels().data(), Size.X * Size.Y)](FRHICommandListImmediate& RHICmdList)
			{
				const FRHITextureCreateDesc Desc = FRHITextureCreateDesc::Create2D(TEXT("GameSheet"), Size, PF_R8_UINT)
					.SetFlags(ETextureCreateFlags::ShaderResource)
					.SetInitialState(ERHIAccess::SRVMask);
				Card->Texture = RHICmdList.CreateTexture(Desc);
				RHICmdList.UpdateTexture2D(Card->Texture, 0, FUpdateTextureRegion2D(0, 0, 0, 0, Size.X, Size.Y), Size.X, Pixels.GetData());
			});
	}

	FSentImage CopyPlace(const Carrotus::FImageSheet& Sheet, const Carrotus::FImageSheet::FPlace& Place)
	{
		FSentImage Image{FUpdateTextureRegion2D(Place.X, Place.Y, 0, 0, Place.Width, Place.Height), {}};
		Image.Pixels.Reserve(Place.Width * Place.Height);
		for (int32 Row = 0; Row < Place.Height; ++Row)
		{
			Image.Pixels.Append(Sheet.AllPixels().data() + (Place.Y + Row) * Carrotus::FImageSheet::Width + Place.X, Place.Width);
		}
		return Image;
	}
}

FFrameDrawing::FFrameDrawing()
	: Card(MakeShared<FSheetOnCard, ESPMode::ThreadSafe>())
{
}

FFrameDrawing::~FFrameDrawing() = default;

void FFrameDrawing::SendSheet(const Carrotus::FImageSheet& Sheet, uint32 Number)
{
	const Carrotus::FSheetSent::FNews News = Sent.Take(Sheet, Number);
	if (News.bIsAnother)
	{
		SendWholeSheet(Sheet, Card);
		return;
	}
	TArray<FSentImage> Images;
	for (const Carrotus::FImageSheet::FPlace& Place : News.Places)
	{
		Images.Add(CopyPlace(Sheet, Place));
	}
	if (!Images.IsEmpty())
	{
		ENQUEUE_RENDER_COMMAND(SendGameImages)(
			[Card = Card, Images = MoveTemp(Images)](FRHICommandListImmediate& RHICmdList)
			{
				for (const FSentImage& Image : Images)
				{
					RHICmdList.UpdateTexture2D(Card->Texture, 0, Image.Region, Image.Region.Width, Image.Pixels.GetData());
				}
			});
	}
}

void FFrameDrawing::Draw(const Carrotus::FFrameShown& Shown, Carrotus::FPixelScale Scale, FRenderTarget& Target)
{
	SendSheet(Shown.Sheet, Shown.SheetNumber);
	Layout.LayOut(Shown.Latest, Shown.Previous, Shown.Alpha, Shown.Sheet, Scale);
	ENQUEUE_RENDER_COMMAND(DrawGameFrame)(
		[Card = Card, Frame = Carrotus::FFrameForCard(Layout, Shown.Latest, Shown.Sheet, Scale, Shown.Look), &Target](FRHICommandListImmediate& RHICmdList)
		{
			if (const FTextureRHIRef& Texture = Target.GetRenderTargetTexture(); Texture.IsValid())
			{
				DrawFrameOnCard(RHICmdList, Frame, Card->Texture, Texture);
			}
		});
}
