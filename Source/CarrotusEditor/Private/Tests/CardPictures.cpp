#include "Tests/CardPictures.h"

#include "Engine/TextureRenderTarget2D.h"
#include "Presentation/FrameRaster.h"
#include "RenderingThread.h"
#include "TextureResource.h"

TArray<FColor> DrawOnCard(FFrameDrawing& Drawing, const Carrotus::FFrameShown& Shown, Carrotus::FPixelScale Scale, UTextureRenderTarget2D& Target)
{
	FTextureRenderTargetResource* const Resource = Target.GameThread_GetRenderTargetResource();
	FlushRenderingCommands();
	Drawing.Draw(Shown, Scale, *Resource);
	FlushRenderingCommands();
	TArray<FColor> Pixels;
	Resource->ReadPixels(Pixels);
	return Pixels;
}

TArray<FColor> DrawByCore(const Carrotus::FFrameShown& Shown, Carrotus::FPixelScale Scale, FIntPoint Size)
{
	Carrotus::FFrameLayout Layout;
	Layout.LayOut(Shown.Latest, Shown.Previous, Shown.Alpha, Shown.Sheet, Scale);
	Carrotus::FColourRaster Raster;
	Carrotus::DrawFrame(Layout, Shown.Latest, Shown.Sheet, Scale, Raster);
	TArray<FColor> Pixels;
	Pixels.Init(FColor::Black, Size.X * Size.Y);
	const FIntPoint Corner((Size.X - Raster.Width) / 2, (Size.Y - Raster.Height) / 2);
	for (int32 Y = FMath::Max(Corner.Y, 0); Y < FMath::Min(Corner.Y + Raster.Height, Size.Y); ++Y)
	{
		for (int32 X = FMath::Max(Corner.X, 0); X < FMath::Min(Corner.X + Raster.Width, Size.X); ++X)
		{
			const Carrotus::FColour& Colour = Raster.Pixels[static_cast<std::size_t>((Y - Corner.Y) * Raster.Width + X - Corner.X)];
			Pixels[Y * Size.X + X] = FColor(Colour[0], Colour[1], Colour[2]);
		}
	}
	return Pixels;
}
