#pragma once

#include "Jazz1/Picture/Passages.h"
#include "Jazz1/Picture/ViewPicture.h"
#include "Presentation/ColouredPicture.h"

#include <memory>
#include <optional>
#include <span>
#include <vector>

namespace Carrotus::Jazz1
{
	/** Something that stands in front of a level: a part of a picture as large as the original's screen, in the level's colours. */
	struct FPlayCover
	{
		std::span<const uint8> Pixels;
		FBox Part;
		/** Which of its numbers let the level be seen. */
		FInk Ink;
		/** Over all of the level, again and again where that takes more than the original's screen, and not in the middle alone. */
		bool bAllOver = false;
		/** A saved game's picture that lies over it in turn, in colours of its own, and where its corner is. */
		const FColouredPicture* Moment = nullptr;
		int32 MomentX = 0;
		int32 MomentY = 0;
	};

	/** What a level looks like to all who play it: a view for each of them, side by side in one picture. */
	class FPlayPicture
	{
	public:
		/** Guests who play in Jazz's stead outlive the picture. */
		CARROTUSCORE_API FPlayPicture(const FPlayWorld& InWorld, const FPlayArt& Art, int32 PlayerCount = 1);

		/** Another guest plays for one of them from the next step on, or Jazz again. */
		CARROTUSCORE_API void SetGuest(FPlayState& State, IGuest* NewGuest, int32 Player = 0);
		/** A character of the player's own is seen in Jazz's stead from the next step on, or nobody. It outlives the picture. */
		CARROTUSCORE_API void SetHero(FPlayState& State, const FHeroLook* Look, int32 Player = 0);
		/** Shows what a player has from the next step on; nothing for the panel. It outlives the picture. */
		CARROTUSCORE_API void SetHud(FPlayState& State, IPlayHud* NewHud, int32 Player = 0);
		/** The second game's things that the level has, once the players are known; nothing where it has none. They outlive the picture. */
		CARROTUSCORE_API void SetAnnex(FPlayState& State, IAnnex* NewAnnex);
		/** What it is drawn for from the next step on; the world's view shows as much. A HUD that is not the panel has pixels of its own size. */
		CARROTUSCORE_API void SetFit(const FPartyFit& NewFit, FPixelScale NewHudScale = {}, FPixelScale NewCoverScale = {});
		/** Walls one can walk behind are seen through from the next step on, or not any more. */
		CARROTUSCORE_API void SeeThroughPassages(bool bSeen);
		/** Arrows show the way to these from the next step on, and to nothing else any more. */
		CARROTUSCORE_API void ShowWhatIsLeft(FPlayState& State, const FGuideWishes& Wishes);
		/** The size of the level's pixels. */
		FPixelScale Scale() const { return FittedTo.Canvas.Scale; }
		/** What it shows is still made for another area. */
		CARROTUSCORE_API bool IsOutdated() const;
		/** Starts with a level's own start; its colours come up from From, or are there at once where that is nothing. */
		CARROTUSCORE_API void Begin(FPlayState& State, std::optional<FColour> From = FColour{});
		CARROTUSCORE_API void Step(FPlayState& State, FPlayOutput& Output);
		/** Shows the latest step anew, after the view became larger or smaller while the level stands still. */
		CARROTUSCORE_API void DrawAgain(FPlayState& State, FPlayOutput& Output);

		const FImageSheet& Sheet() const { return Images.Sheet; }
		/** The level stands still behind something. */
		CARROTUSCORE_API void Cover(const FPlayCover& Cover);
		void Uncover() { bCovered = false; }
		/** Play is over, and only its colours change. */
		CARROTUSCORE_API void StepLastFade(FPlayState& State);

		const FFrame& Latest() const { return bCovered ? Covered : Shown(); }
		/** Nothing where there is no way from it to the latest: that is the first, or shows more or less of the level. */
		CARROTUSCORE_API const FFrame* Previous() const;

	private:
		bool IsShared() const { return Views.size() > 1; }
		/** Where an annex makes pictures anew with every step, the room for them lies behind all others: what is put on the sheet now moves it. */
		template <typename TPut>
		void PutOnSheet(TPut Put);
		/** Tells every view who plays, and with whose face the level is seen in it. */
		void ShowPlayers(FPlayState& State);
		const FFrame& Shown() const { return IsShared() ? Together[Newest] : Views.front()->Latest(); }
		void BeginDrawing();
		/** Puts the views' pictures into one. */
		void Join();
		void AddBars(FFrame& All) const;
		FHudPlace PlaceOfCover() const;
		/** Again and again from the place it has on the original's screen, where it is to be all over. */
		void AddCover(const FPlayCover& Cover, const FBox& Window, const FHudPlace& Place);

		const FPlayWorld& World;
		/** The level's, as its file has them. */
		FColourSet LevelColours;
		FPlayImages Images;
		FPassages Passages;
		FGuide Guide;
		/** What windows for a guest's weapons are painted with. */
		std::vector<FPanelInk> PanelInks;
		std::vector<std::unique_ptr<FViewPicture>> Views;
		FPartyFit FittedTo;
		FPixelScale CoverScale;
		IAnnex* Annex = nullptr;
		/** The latest frame names pictures of a step that are not there any more. */
		bool bMovedRoom = false;
		FGuests Guests{};
		/** Whose pictures were put on the sheet last. */
		FGuests OnSheet{};
		/** The level's pictures with the faces of those guests. */
		std::array<FLevelImages, FPlayState::MostPlayers> LooksWith{};
		std::array<std::optional<FHeroImages>, FPlayState::MostPlayers> Heroes;
		std::array<const IPlayHud*, FPlayState::MostPlayers> HudsOnSheet{};
		std::array<FFrame, 2> Together;
		std::size_t Newest = 0;
		bool bHasPrevious = false;
		FFrame Covered;
		bool bCovered = false;
	};
}
