#pragma once

#include "Jazz1/Bonus/BonusColours.h"
#include "Jazz1/Bonus/BonusFloor.h"
#include "Jazz1/Bonus/BonusPage.h"
#include "Jazz1/Formats/Program.h"
#include "Presentation/Canvas.h"

#include <array>
#include <memory>
#include <string>
#include <vector>

namespace Carrotus::Jazz1
{
	class FFineStage;
	struct FBonusSight;
	struct FFineThing;

	/** What a bonus stage looks like, drawn anew after each step. */
	class FBonusPicture
	{
	public:
		CARROTUSCORE_API FBonusPicture(const FBonusWorld& InWorld, const FBonusWords& InWords);
		CARROTUSCORE_API ~FBonusPicture();

		/** Shows so many pixels side by side from the next step on; whether those are others than before. */
		CARROTUSCORE_API bool SetWidth(int32 Width);
		/** The stage that begins next is shown as finely as the display can. */
		void SetFine(bool bIsFine) { bWantsFine = bIsFine; }
		void SetFloorDetail(EFloorDetail Detail) { FloorDetail = Detail; }
		/** The ground is shown as it is to the horizon, which the original's does not know. */
		void SetWholeGround(bool bIsWhole) { bWholeGround = bIsWhole; }

		CARROTUSCORE_API void Begin(const FBonusState& State, const FBonusOutput& Output);
		CARROTUSCORE_API void Step(const FBonusState& State, const FBonusOutput& Output);

		/** Draws what lies Alpha of the way from the step before to the latest, which is the original's own picture at 1. */
		CARROTUSCORE_API void Draw(double Alpha, FCanvas& Canvas);
		/** The same for a stage that is shown finely, as a frame of images. */
		CARROTUSCORE_API void DrawFinely(double Alpha);
		/** Nothing for a stage that is drawn pixel by pixel. */
		const FFineStage* FineStage() const { return Fine.get(); }
		bool IsFine() const { return Fine != nullptr; }
		CARROTUSCORE_API FColourSet Colours() const;

	private:
		static constexpr int32 SizeCount = 32;

		struct FPlaced
		{
			int32 X = 0;
			int32 Y = 0;
			int32 Depth = 0;
			uint8 Sprite = 0;
			uint8 Stack = 0;
			bool bPlayer = false;
		};

		void MakeSizes();
		void StepFrames(const FBonusState& State);
		void FindThings(const FBonusState& State, const FBonusOutput& Output);
		void PlaceThings(const FBonusMoment& Now, bool bAsPlayed);
		void DrawStage(FBonusPage& Page, const FBonusMoment& Now, int32& Top, int32 WipedColumns) const;

		void DrawSky(FBonusPage& Page, const FBonusMoment& Now, int32 Top) const;
		static void DrawShadow(FBonusPage& Page);
		static void DrawSprite(FBonusPage& Page, const FBonusSprite& Sprite, int32 X, int32 Y);
		/** All that is placed, the farthest first; says how far up it reaches. */
		int32 DrawThings(FBonusPage& Page, const FBonusMoment& Now) const;
		/** For a stage that is shown finely: nothing is left of a page from this row on. */
		void ClearBelow(FBonusPage& Page, int32 Top) const;
		std::vector<FFineThing> ThingsSeenFrom(const FBonusSight& Now) const;
		/** Which of its sizes a thing is seen in. */
		static std::size_t SizeAt(double Depth, double Height);
		void WriteTime(int32 Seconds);
		void WriteTask();
		void WriteCounts(const FBonusState& State, const FBonusOutput& Output);
		void Write(FBonusPage& Page, const std::string& Text, int32 X, int32 Y) const;
		void WriteOnBoth(const std::string& Text, int32 X, int32 Y);
		static void WipeWords(FBonusPage& Page, int32 Columns);

		const FBonusWorld& World;
		FBonusWords Words;
		FBonusColours StageColours;
		EFloorDetail FloorDetail = EFloorDetail::Ones;
		bool bWholeGround = false;
		int32 Margin = 0;
		/** The scaled sprites in each of their sizes, the smallest first; empty for the others. */
		std::vector<std::vector<FBonusSprite>> Sizes;

		FBonusFloor Floor;
		std::array<FBonusPage, 2> Pages;
		FBonusPage Scratch;
		/** How far up each page has to be drawn anew. */
		std::array<int32, 2> Tops{};
		std::size_t LastPage = 0;
		std::size_t ShownPage = 0;

		/** What stands on the ground: first what the original sees, and then what else a wider view may show. */
		std::vector<FBonusObject> Things;
		std::size_t SeenByOriginal = 0;
		/** The frames of what only the wider view shows, for the original moves none that it does not see. */
		std::array<uint8, FBonusMap::KindCount> Frames{};
		std::array<uint8, FBonusMap::KindCount> OriginalFrames{};
		std::vector<FPlaced> Placed;
		uint8 PlayerSprite = 0;
		FBonusMoment Latest;
		FBonusMoment Before;
		bool bMoves = false;
		bool bDemo = false;

		bool bWantsFine = false;
		std::unique_ptr<FFineStage> Fine;
	};
}
