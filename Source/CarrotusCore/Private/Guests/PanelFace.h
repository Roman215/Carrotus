#pragma once

#include "Foundation/Colour.h"
#include "Presentation/Frame.h"

#include <array>
#include <span>
#include <vector>

namespace Carrotus::Jazz1
{
	struct FGuestPortrait;
}

namespace Carrotus::Guests
{
	/** One of the second game's heroes beside the number of lives on the first game's panel: drawn for this port, as large as the face that is painted there. */
	class FPanelFace
	{
	public:
		/** By the second game's numbers. Of the first game's own Jazz there is nothing to show. */
		explicit FPanelFace(int32 InCharacter) : Character(InCharacter) {}

		bool IsOf(int32 Other) const { return Character == Other; }
		/** Somebody else has the hero's place there: their portrait, made smaller. */
		void Take(const Jazz1::FGuestPortrait& Portrait, const FColourSet& Colours);
		/** The same as it is painted on the panel, plate and all, in other numbers for the first game's colours: each so many further on. */
		void Take(std::span<const uint8> OnPanel, std::size_t Further);
		void PutOn(FImageSheet& Sheet);
		/** From the corner of its place on the panel. The face is in the second game's colours, the light around it in the panel's. */
		void Show(uint8 FaceColours, uint8 PanelColours, std::vector<FFrameItem>& Items) const;

	private:
		static constexpr int32 Width = 17;
		static constexpr int32 Height = 14;
		using FPixels = std::array<uint8, Width * Height>;

		int32 Character;
		/** Painted by somebody else; nothing where the drawing counts. */
		std::vector<FPixels> Painted;
		int32 Face = FFrameItem::None;
		int32 Edge = FFrameItem::None;
	};
}
