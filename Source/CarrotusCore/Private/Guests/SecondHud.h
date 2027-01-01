#pragma once

#include "Jazz1/Picture/PlayHud.h"
#include "Jazz2/Picture/ScreenPictures.h"
#include "Jazz2/Picture/ShieldPictures.h"

namespace Carrotus::Guests
{
	/** Shows what the first game's player has as the second game does: with its own panel, over a world that has nothing but that player. */
	class FSecondHud final : public Jazz1::IPlayHud
	{
	public:
		FSecondHud(Jazz2::FProgramTables Tables, Jazz2::FAnimationBank Bank, std::shared_ptr<const Jazz2::FFirstJazz> FirstJazz, Jazz2::FLanguageFile Words, const FColourSet& InShades,
			uint32 Seed);

		void SetHero(Jazz1::EHero Hero) override;
		void PutOn(FImageSheet& Sheet) override;
		const FColourSet& Colours() const override { return Shades; }

		void Begin() override;
		void Greet() override;
		void Step(const Jazz1::FHudContent& Now) override;
		void Show(int32 Width, int32 Height, std::vector<FFrameItem>& Items) override;

	private:
		void StepBoss(const Jazz1::FHudContent& Now);

		Jazz2::FPlayWorld World;
		Jazz2::FPlayState State;
		Jazz2::FPlayOutput Output;
		Jazz2::FPlayImages Images;
		Jazz2::FPictureColours ColourSets;
		Jazz2::FShieldPictures Shields;
		Jazz2::FPlayArt Art;
		/** Which line it greets with. */
		Jazz2::FRandomNumbers Luck;
		FColourSet Shades;
		Jazz1::FHudContent Shown;
		/** Where each of its images is on the sheet of the latest level. */
		std::vector<int32> OnSheet;
		FFrame Frame;
	};
}
