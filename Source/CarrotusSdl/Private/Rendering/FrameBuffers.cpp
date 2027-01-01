#include "Rendering/FrameBuffers.h"

#include "Presentation/FrameView.h"

namespace Carrotus::Sdl
{
	bool FFrameBuffers::Send(SDL_GPUCopyPass* Copy, const FFrameForCard& Frame)
	{
		if (!Nothing)
		{
			constexpr FInts4 Zeroes{};
			const auto Wave = Carrotus::WaterWave();
			const std::vector<int32> Numbers(Wave.begin(), Wave.end());
			WaterWave = SdlKit::MakeFilledBuffer(Device, Copy, SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ, std::as_bytes(std::span(Numbers)));
			Nothing = WaterWave ? SdlKit::MakeFilledBuffer(Device, Copy, SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ, std::as_bytes(std::span(Zeroes))) : SdlKit::FGpuBuffer();
		}
		bool bSent = Nothing && AllQuads.SendList(Device, Copy, Frame.Quads) && AllColours.SendList(Device, Copy, Frame.Colours);
		if (Views.size() < Frame.Views.size())
		{
			Views.resize(Frame.Views.size());
		}
		for (std::size_t View = 0; bSent && View < Frame.Views.size(); ++View)
		{
			const FViewForCard& From = Frame.Views[View];
			FListsOfView& To = Views[View];
			bSent = SendTo(To.GroundRows, Copy, From.GroundRows) && SendTo(To.WaterRows, Copy, From.WaterRows) && SendTo(To.LightCorners, Copy, From.LightCorners);
		}
		return bSent;
	}

	FFrameBuffers::FOfView FFrameBuffers::OfView(std::size_t View) const
	{
		const FListsOfView& Its = Views[View];
		return {Read(Its.GroundRows), Read(Its.WaterRows), Read(Its.LightCorners)};
	}
}
