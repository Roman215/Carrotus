#pragma once

#include "Jazz2/Picture/LetterPictures.h"
#include "Jazz2/Picture/ViewContext.h"

namespace Carrotus::Jazz2
{
	/** The numbers of the language's texts that a level shows. */
	namespace TextNumber
	{
		inline constexpr int32 Battle = 38;
		inline constexpr int32 Race = 39;
		inline constexpr int32 TreasureHunt = 40;
		inline constexpr int32 LevelComplete = 51;
		inline constexpr int32 Total = 52;
		inline constexpr int32 Unfinished = 53;
		inline constexpr int32 Winner = 54;
		inline constexpr int32 Loser = 55;
		inline constexpr int32 PressFire = 58;
		inline constexpr int32 FirstHint = 113;
		inline constexpr int32 GetReady = 114;
		inline constexpr int32 FirstDeath = 119;
		inline constexpr int32 Roasts = 127;
		inline constexpr int32 FindExit = 128;
		inline constexpr int32 Need = 129;
		inline constexpr int32 NewLife = 130;
		inline constexpr int32 Lap = 131;
		inline constexpr int32 GameOver = 143;
		inline constexpr int32 SugarRush = 144;
		inline constexpr int32 Recorded = 279;
		inline constexpr int32 BlueScore = 295;
		inline constexpr int32 RedScore = 296;
	}

	/** Pictures that stand on the screen, before the level. */
	class FScreenPictures
	{
	public:
		explicit FScreenPictures(const FViewContext& InC) : C(InC), Width(InC.Window.Width), Height(InC.Window.Height) {}

		int32 AnimationOf(int32 Set, int32 Number) const { return C.Bank.First(Set) + Number; }
		/** Which picture of an animation it shows after a time, in a circle. */
		int32 FrameAfter(int32 Animation, int32 Time) const;
		const std::string& Text(int32 Number) const { return C.Art.Words.Texts[static_cast<std::size_t>(Number)]; }

		FFrameItem& Show(int32 X, int32 Y, int32 Frame, uint32 Key = 0) const;
		/** In the colours of a kind of gem. */
		FFrameItem& ShowGem(int32 X, int32 Y, int32 Frame, int32 Kind, uint32 Key = 0) const;
		/** In the colours that a player has chosen. */
		FFrameItem& ShowPlayers(const FPlayer& P, int32 X, int32 Y, int32 Frame) const;
		/** A player where they are in their view. */
		void ShowPlayer(const FPlayer& P, bool bMirrored) const;
		/** A picture with the look that one of the level's players wears. */
		int32 SeenOn(const FPlayer& P, int32 Frame) const;
		void Darken() const { C.AddFill(ViewLayer::Screen, FInk::Solid(0), Width, Height); }

	protected:
		const FViewContext& C;
		int32 Width;
		int32 Height;
	};

	/** The size of what a panel shows goes by the width of its view. */
	class FPanelPictures : public FScreenPictures
	{
	public:
		explicit FPanelPictures(const FViewContext& InC);

	protected:
		/** What stands apart from something does so twice as far in a large panel. */
		int32 Apart(int32 Length) const { return bLarge ? Length * 2 : Length; }
		/** The one beside a player's lives. */
		FFrameItem& ShowFace(int32 X) const;

		bool bLarge;
		int32 Margin;
		EFont Font;
		EFont TitleFont;
	};

	/** How far a line is on its way in, above 0, or out, below, in steps of 70; 0 while it stands. */
	int32 StepsAway(int32 Time, int32 Lasts);
	std::string LapText(int32 Steps);

	void AddMessages(const FViewContext& C);
	/** What a player has and is told while the level goes on. */
	void AddPanel(const FViewContext& C);
	/** The game's name in place of all that, while a recording plays. */
	void AddNameOfRecorded(const FViewContext& C);
	/** Whether a player still sees the level. */
	bool ShowsLevel(const FViewContext& C);
	/** What takes the place of the level or comes over it when a player dies, has no lives left or is done. */
	void AddEnds(const FViewContext& C);
	/** What parts the views of several players; the window is all of the screen here, with the first view in its corner. */
	void AddBars(const FViewContext& C);
}
