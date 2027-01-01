#include "FirstSet.h"

#include "FirstJazzPictures.h"
#include "Jazz1/Formats/BroughtArt.h"
#include "PaintedPictures.h"

#include <algorithm>
#include <iterator>

namespace Carrotus::Guests
{
	Jazz2::FSample InSixteenBits(const Jazz1::FWave& Wave)
	{
		Jazz2::FSample Sample;
		Sample.Rate = Wave.Rate;
		if (!Wave.Fine.empty())
		{
			Sample.Values = Wave.Fine;
			return Sample;
		}
		Sample.Values.resize(Wave.Samples.size());
		std::ranges::transform(Wave.Samples, Sample.Values.begin(), [](int8 Value) { return static_cast<int16>(Value * 0x100); });
		return Sample;
	}

	std::size_t FirstSampleOfOthers(const Jazz2::FAnimationLibrary& Library)
	{
		const TResult<std::shared_ptr<const Jazz2::FAnimationSet>> Last = Library.ReadSet(Library.SetCount() - 1);
		return Last ? Last.Value()->FirstSample + Last.Value()->Samples.size() : 0;
	}

	std::size_t FirstSampleOfThings(const Jazz2::FAnimationLibrary& Library, const Jazz2::FFirstJazz* Jazz)
	{
		return Jazz != nullptr ? Jazz->Set.FirstSample + Jazz->Set.Samples.size() : FirstSampleOfOthers(Library);
	}

	std::shared_ptr<const FFirstThings> MakeFirstThings(Jazz1::FPlayWorld World, const FColourSet& Colours, const Jazz1::FSoundSet& Sounds, std::vector<FFirstThings::FPlaced> Placed)
	{
		auto Things = std::make_shared<FFirstThings>();
		Things->World = std::move(World);
		Things->Placed = std::move(Placed);
		const std::vector<Jazz1::FSprite>& Sprites = Things->World.Sprites.Sprites;

		const auto InShades = [](const FColourSet& Of)
		{
			FColourSet Set;
			std::ranges::transform(Of, Set.begin(), InAllShades);
			return Set;
		};
		Things->Colours.push_back(InShades(Colours));
		Things->ColoursOf.assign(Sprites.size(), 0);
		if (const Jazz1::FBroughtArt* const Brought = Things->World.Level.Brought.get())
		{
			std::ranges::transform(Brought->Colours, std::back_inserter(Things->Colours), InShades);
			for (const Jazz1::FBroughtArt::FPicture& Picture : Brought->Pictures)
			{
				Things->ColoursOf[Picture.Number] = static_cast<uint8>(1 + Picture.World);
			}
		}

		Things->Set.Animations.push_back({0, static_cast<uint16>(Sprites.size()), 1});
		for (const Jazz1::FSprite& Sprite : Sprites)
		{
			const FBox Box = Sprite.ShownBox();
			const std::vector<int16>& Pixels = Sprite.ShownPixels();
			// Some have a size, but nothing that is drawn.
			const bool bIsDrawn = Pixels.size() == static_cast<std::size_t>(Box.Width) * static_cast<std::size_t>(Box.Height);
			const FPainted Painted = bIsDrawn ? Trimmed({Box, Pixels}) : FPainted{};
			Jazz2::FSprite& There = Things->Set.Sprites.emplace_back(Pack(Painted, 0, Things->Set));
			There.Hot = {static_cast<int16>(Painted.Box.X), static_cast<int16>(Painted.Box.Y)};
			There.bTouchable = false;
		}
		std::ranges::transform(Sounds.Waves, std::back_inserter(Things->Set.Samples), InSixteenBits);
		return Things;
	}
}
