#pragma once

#include "Jazz1/Picture/AnnexPicture.h"
#include "Jazz1/Picture/BroughtColours.h"
#include "Jazz1/Picture/Guide.h"
#include "Jazz1/Picture/HudPlace.h"
#include "Jazz1/Picture/LevelPicture.h"
#include "Jazz1/Picture/PanelPicture.h"
#include "Jazz1/Picture/PlayColours.h"
#include "Jazz1/Picture/PlayHud.h"
#include "Jazz1/Picture/PlayImages.h"
#include "Jazz1/Picture/PlayerColours.h"
#include "Jazz1/Picture/WaterPicture.h"
#include "Jazz1/Play/Play.h"
#include "Presentation/Frame.h"
#include "Presentation/ThingsByKey.h"

#include <array>
#include <memory>
#include <optional>
#include <vector>

namespace Carrotus::Jazz1
{
	/**
	 * What one player sees of a level: made anew after each step of play, with the step before kept to move on from. Whatever
	 * state and output it is given are looked at for the player whose turn it is there.
	 */
	class FViewPicture
	{
	public:
		FViewPicture(const FPlayWorld& InWorld, const FPlayArt& Art, const FPlayImages& InImages, std::shared_ptr<const FHiddenGround> Hidden);

		/** Others play from the next step on. Their pictures, as those of a HUD, are on the sheet already. */
		void SetPlayers(const FPlayState& State, const FGuests& NewGuests, const FHeroes& NewHeroes);
		/** What the level is drawn with from the next step on, which outlives the view. */
		void SetLooks(const FLevelImages& NewLooks) { Looks = &NewLooks; }
		void SetHud(const FPlayState& State, IPlayHud* NewHud);
		/** What the level has of the second game's things, whose pictures are on this sheet; nothing where it has none. Outlives the view. */
		void SetAnnex(const FPlayState& State, IAnnex* NewAnnex, FImageSheet& Sheet) { Annex.Set(World.Level, State, NewAnnex, &Sheet, ColoursOfPlayers); }
		bool HasPanel() const { return OtherHud == nullptr; }
		void SetFit(const FPlayFit& NewFit, FPixelScale NewHudScale);
		/** Those that are to be seen through, which outlive the view; none where they are to look like other walls. */
		void SetPassages(const FPassages* NewPassages);
		/** Shows the way to what is left in the level, and outlives the view; none where nothing does. */
		void SetGuide(const FPlayState& State, const FGuide* NewGuide, const FGuideWishes& NewWishes);
		bool IsOutdated() const { return bIsOutdated; }
		void Begin(const FPlayState& State, std::optional<FColour> From);
		void Step(const FPlayState& State, const FPlayOutput& Output);
		void DrawAgain(const FPlayState& State, const FPlayOutput& Output);
		void StepLastFade(const FPlayState& State);

		const FFrame& Latest() const { return Frames[Newest]; }
		/** Nothing where there is no way from it to the latest: that is the first, or shows more or less of the level. */
		const FFrame* Previous() const
		{
			const bool bAreAlike = Frames[0].Width == Frames[1].Width && Frames[0].Height == Frames[1].Height;
			return bHasPrevious && bAreAlike ? &Frames[1 - Newest] : nullptr;
		}

	private:
		FPictureContext ContextOf(const FPlayState& State, const FPlayOutput& Output);
		void Draw(const FPictureContext& C);
		void ShowColours(FFrame& Frame);
		/** For all colours but the level's. */
		template <typename TDo>
		void ForEachOther(TDo Do);
		void AddLayers(const FPictureContext& C) const;
		void DrawHud(const FPictureContext& C) const;
		void DrawPanel(const FPictureContext& C) const;

		const FPlayWorld& World;
		FPlayFit FittedTo;
		FPixelScale HudScale;
		bool bIsOutdated = false;
		FGuests Guests{};
		FHeroes Heroes{};
		FPlayerColours ColoursOfPlayers;
		/** Something stands in the ice of a guest's weapon. */
		bool bHasIce = false;
		IPlayHud* OtherHud = nullptr;
		const FPlayImages& Images;
		const FLevelImages* Looks;
		const FPassages* Passages = nullptr;
		const FGuide* Guide = nullptr;
		FGuideWishes Wishes;
		FGuidedTo GuidedTo;
		FPlayColours Colours;
		FPlayColours ColoursOfHud;
		FPlayColours GuidesColours;
		FBroughtColours ColoursOfBrought;
		FAnnexPicture Annex;
		std::array<FPlayColours, FPlayColours::SkySets> SkyColours;
		FPanelPicture PanelPicture;
		FLevelPicture Level;
		FWaterPicture Water;
		std::array<FFrame, 2> Frames;
		FThingsByKey ThingsBefore;
		std::size_t Newest = 0;
		bool bHasPrevious = false;
		/** A life is over, and the next one has not begun. */
		bool bAwaitsLife = false;
	};
}
