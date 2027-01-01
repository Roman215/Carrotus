#pragma once

#include "FirstGreeting.h"
#include "Jazz1/Picture/PanelPicture.h"
#include "Jazz2/Picture/PlayPanel.h"
#include "PanelFace.h"
#include "WeaponWindows.h"

#include <optional>

namespace Carrotus::Guests
{
	/** Shows what the second game's player has on the first one's panel, which is told of it in the first game's terms. */
	class FFirstPanel final : public Jazz2::IPlayPanel
	{
	public:
		FFirstPanel(Jazz1::FPanelPictures InPictures, const FWeaponWindows& InWindows, FFirstGreeting InGreeting, const FColourSet& InColours, const FColourSet& InFigureColours);

		void PutOn(FImageSheet& Sheet, const Jazz2::FLook* Look) override;
		const FColourSet& Colours() const override { return OwnColours; }
		void GoTo(const Jazz2::FPlayWorld& World, const Jazz2::FPlayState& Play, const Jazz2::FPlaceInGame& InGame) override;
		void Show(uint8 ColoursOfPanel, uint8 ColoursOfLook, std::vector<FFrameItem>& Items) const override;
		void Greet(uint8 ColoursOfPanel, std::vector<FFrameItem>& Items) const override { Greeting.Show(ColoursOfPanel, Items); }

	private:
		void Take(const Jazz2::FPlayWorld& World, const Jazz2::FPlayState& Play, int32 Step);

		Jazz1::FPanelPictures Pictures;
		FWeaponWindows Windows;
		FFirstGreeting Greeting;
		FColourSet OwnColours;
		FColourSet FigureColours;
		Jazz1::FPanelImages Images;
		std::array<FPanelFace, 3> Faces;
		/** That of one of the player's own characters, who has one of those rabbits' place. */
		std::optional<FPanelFace> FaceOfLook;
		int32 Character = Jazz2::Character::Jazz;
		Jazz2::FPlaceInGame Place;
		/** The first game's play as far as its panel looks at it. */
		Jazz1::FPlayState State;
		Jazz1::FPanelPicture Picture;
		/** The step of the level that is shown; none before the first. */
		int32 Shown = -1;
	};
}
