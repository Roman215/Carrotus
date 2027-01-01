#pragma once

#include "Jazz2/Formats/DataLibrary.h"
#include "Jazz2/Formats/LanguageFile.h"
#include "Jazz2/Picture/PlayPanel.h"
#include "Jazz2/Play/PlayOutput.h"
#include "Jazz2/Play/PlayState.h"
#include "Jazz2/Play/PlayWorld.h"
#include "Presentation/Frame.h"
#include "Presentation/GuideWishes.h"

#include <array>
#include <memory>
#include <vector>

namespace Carrotus::Jazz2
{
	class FCompass;
	class FLightGrid;
	class FPictureColours;
	class FPlayImages;
	class FFrontWalls;
	class FHiddenTiles;
	class FShieldPictures;
	class FSkyPicture;
	class IPlayCover;
	struct FViewContext;

	/** What a level is drawn with besides its own pictures. */
	struct FPlayArt
	{
		/** The texture of the fire shield. */
		std::vector<uint8> Fire;
		FLanguageFile Words;
		/** One word that is not in Words is shown in English alone. */
		bool bEnglish = true;
	};
	CARROTUSCORE_API TResult<FPlayArt> ReadPlayArt(const FDataLibrary& Library, FLanguageFile Words, bool bEnglish);

	/** How what stands on the screen lies over a level whose pixels are larger than usual: as large as ever, and all of it in sight. */
	struct FSignsFit
	{
		/** How large the level's pixels are, and those of the signs. */
		FPixelScale Level;
		FPixelScale Signs;
		/** What of the level's picture is in sight, but for the rows a panel stands in; in pixels of the display. */
		FBox Seen;

		/** Otherwise they are drawn in the level's pixels. */
		bool IsOwn() const { return Signs != Level; }
		/** A window of the level's picture in pixels of the display. */
		FBox OnDisplay(const FBox& Window) const
		{
			return Common({Window.X * Level.X, Window.Y * Level.Y, Window.Width * Level.X, Window.Height * Level.Y}, Seen);
		}
		/** The same as a picture of its own in pixels of the signs, the last ones perhaps only in part. */
		FBox InSigns(const FBox& Window) const
		{
			const FBox Shown = OnDisplay(Window);
			return IsOwn() ? FBox{0, 0, (Shown.Width + Signs.X - 1) / Signs.X, (Shown.Height + Signs.Y - 1) / Signs.Y} : Window;
		}
	};

	/** What a level looks like to everyone who plays on this screen: made anew after each step, with the step before kept to move on from. */
	class FPlayPicture
	{
	public:
		/** With a panel that can be shown, which outlives the picture. */
		CARROTUSCORE_API FPlayPicture(const FPlayWorld& InWorld, FPlayArt InArt, IPlayPanel* InPanel = nullptr);
		CARROTUSCORE_API ~FPlayPicture();
		FPlayPicture(const FPlayPicture&) = delete;
		FPlayPicture& operator=(const FPlayPicture&) = delete;

		CARROTUSCORE_API void Step(const FPlayState& State, const FPlayOutput& Output, const IPlayCover* Cover = nullptr);
		/** The views begin anew as bright as the first two players have it, and go from there to what they are to be. */
		CARROTUSCORE_API void BeginLight(const std::array<int32, 2>& OfPlayers);
		/** The next step has none before it. */
		void BeginAnew()
		{
			bHasPrevious = false;
			Frames[Newest].Clear();
		}
		/** Its first steps come out of the white that another screen has left. */
		void BeginWhite() { WhiteSteps = 8 * StepsOfWhite; }
		/** Without it everything is as bright as day. */
		void SetAmbientLight(bool bOn) { bAmbientLight = bOn; }
		/** Walls that one can walk behind are seen through from the next step on, or not. */
		CARROTUSCORE_API void SeeThroughPassages(bool bOn);
		/** Players are shown the way to these, and what walls hide of them shines through. */
		CARROTUSCORE_API void ShowWhatIsLeft(const FGuideWishes& Wishes);
		/** A recording plays: it has the game's name in place of the panel. */
		void SetRecorded() { bIsRecorded = true; }
		/** Shows the panel from the next step on, or not. */
		void FitPanel(const FPanelFit& Fit) { PanelFit = Fit; }
		void FitSigns(const FSignsFit& Fit) { SignsFit = Fit; }
		void SetPlace(const FPlaceInGame& InGame) { Place = InGame; }
		/** Speaks another language from now on. */
		void SetWords(const FLanguageFile& Words, bool bEnglish)
		{
			Art.Words = Words;
			Art.bEnglish = bEnglish;
		}

		CARROTUSCORE_API const FImageSheet& Sheet() const;
		/** The rows of all views together, above a panel. */
		int32 RowsOfLevel() const;
		const FFrame& Latest() const { return Frames[Newest]; }
		/** Nothing where there is no way from it to the latest. */
		const FFrame* Previous() const { return bHasPrevious && Frames[0].Width == Frames[1].Width && Frames[0].Height == Frames[1].Height ? &Frames[1 - Newest] : nullptr; }

	private:
		void FindFrontWalls();
		void DrawLevel(const FViewContext& C);
		void DrawPanel(const FPlayState& State, bool bGreets, FFrame& Frame);
		void DrawWhite(FFrame& Frame);

		const FPlayWorld& World;
		FPlayArt Art;
		IPlayPanel* Panel;
		FPanelFit PanelFit;
		FSignsFit SignsFit;
		FPlaceInGame Place;
		std::unique_ptr<FPlayImages> Images;
		std::unique_ptr<FPictureColours> Colours;
		std::unique_ptr<FSkyPicture> Sky;
		std::unique_ptr<FShieldPictures> Shields;
		/** Made for the first view that needs it. */
		std::unique_ptr<FHiddenTiles> Hidden;
		/** There while they are seen through or something is to shine through them. */
		std::unique_ptr<FFrontWalls> FrontWalls;
		bool bSeesThrough = false;
		std::unique_ptr<FCompass> Compass;
		/** One for each player. */
		std::vector<FLightGrid> Lights;
		std::array<FFrame, 2> Frames;
		/** Until the white is gone; so many of them are of one shade. */
		static constexpr int32 StepsOfWhite = 3;
		int32 WhiteSteps = 0;
		std::size_t Newest = 0;
		bool bHasPrevious = false;
		bool bAmbientLight = true;
		bool bIsRecorded = false;
	};
}
