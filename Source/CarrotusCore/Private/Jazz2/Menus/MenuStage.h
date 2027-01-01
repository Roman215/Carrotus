#pragma once

#include "FallingSnow.h"
#include "FlyingLetters.h"
#include "Jazz2/Formats/AnimationLibrary.h"
#include "Jazz2/Formats/DataLibrary.h"
#include "Jazz2/Formats/ProgramTables.h"
#include "Jazz2/Picture/LetterPictures.h"
#include "Jazz2/Play/PlayerState.h"
#include "Jazz2/Play/PlayWorld.h"
#include "MenuBackdrop.h"
#include "MenuLight.h"

#include <array>
#include <initializer_list>
#include <optional>
#include <string>
#include <string_view>

namespace Carrotus::Jazz2
{
	/** What the menus' pages are drawn with. */
	struct FMenuArt
	{
		static constexpr std::string_view ColoursName = "Menu.Palette";

		FAnimationBank Bank;
		FColourSet Colours{};
		FMenuBackdrop Backdrop;
		bool bIsForChristmas = false;
		std::shared_ptr<const FFirstJazz> FirstJazz;

		/** He is among those to choose from now on, where there is one. */
		void Add(std::shared_ptr<const FFirstJazz> Jazz);
		static TResult<FMenuArt> Read(const FAnimationLibrary& Animations, const FDataLibrary& Data, const FProgramTables& Tables);
	};

	/** How long menus have been shown, by both of the original's clocks. */
	class FMenuClock
	{
	public:
		static constexpr int32 TicksPerSecond = 70;

		void Step() { ++Now; }
		int32 Ticks() const { return Now; }
		/** When the picture was drawn that a key is an answer to; what the key sets going is that much further in the next. */
		int32 LastPicture() const { return Now - 1; }
		int32 Milliseconds() const { return static_cast<int32>(int64{Now} * 1000 / TicksPerSecond); }

	private:
		int32 Now = 0;
	};

	/**
	 * Where the menus' pages are shown, a picture a step. A page is laid out in a field in the middle that is no wider than the original's
	 * screen for its height; the background, the bar at the foot, the header and the game's name go to the edges.
	 */
	class FMenuStage
	{
	public:
		FMenuStage(FMenuArt InArt, FRandomNumbers InLuck);
		FMenuStage(const FMenuStage&) = delete;
		FMenuStage& operator=(const FMenuStage&) = delete;

		void SetSize(int32 InWidth, int32 InHeight);
		/** The field's size, and its left edge on the screen. */
		int32 Width() const { return Field.Width; }
		int32 Height() const { return Field.Height; }
		int32 Left() const { return Field.X; }
		/** Where the names on a page of settings begin: past the game's own on a lower picture than the original's, which would lie over the first of them. */
		int32 NamesX() const;

		/** A page begins, and its letters come in the next of the ways. */
		void BeginPage();
		/** All that was on the pages before is forgotten: the light, and what moves. */
		void Clear();
		/** To what it is where no lamp stands. */
		void ResetLight() { Light.Reset(); }

		/** The next picture, with nothing but the background so far. */
		void BeginPicture();
		/** Letters written between these two fly in with the page. */
		void BeginLetters() { Page->Written = Screen->Written = &Letters; }
		void EndLetters();
		/** Before the page's lights go on over what is drawn so far; the bar at the foot lies over them. Where there is one, it may snow too. */
		void EndPicture(std::initializer_list<FMenuLamp> Lamps, bool bHasFoot = true);
		/** A picture that has nothing of a page, but colours of its own, from the first to the last call for it. All of it is in one light. */
		void BeginPlain(FPictureColours& Own, int32 LightOfAll = FFrameLight::Full);
		void EndPlain();
		/** A black one. */
		void ShowNothing();

		void Write(FTextPlace Place, std::string_view Text, EFont Font = EFont::MenuLarge) { FLetters(*Page, Font, NextKey()).Write(Place, Text); }
		void WriteGrey(FTextPlace Place, std::string_view Text, EFont Font = EFont::MenuLarge) { FLetters(*Page, Font, NextKey()).WriteGrey(Place, Text); }
		/** A letter by itself, its left edge at X. */
		void PutLetter(char Letter, int32 X, int32 Y, int32 Colour, int32 Grey, uint32 Key);
		/** What is chosen circles, the wider the smaller Calm is. */
		void WriteChosen(FTextPlace Place, std::string_view Text, int32 Calm = Lively, EFont Font = EFont::MenuLarge);
		/** One of a page's lines. */
		void WriteLine(FTextPlace Place, std::string_view Text, bool bIsChosen, int32 Calm = Lively);
		/** What the page is about, at the right end of the foot, and the game's name in the corner. */
		void WriteHeader(std::string_view Text);
		/** At the top right corner; nothing for an empty text. */
		void WriteHeadline(std::string_view Text);
		/** Writes into a picture itself, in ink of its own colours and larger than the pages' letters. */
		void WriteInto(FScreenPicture& Picture, FTextPlace Place, std::string_view Text);
		/** Puts another into it, a pixel for a pixel. */
		void PutInto(FScreenPicture& Picture, int32 Frame, int32 X, int32 Y) const;
		/** The number of the space among the pictures of the large letters, which the others follow. */
		int32 FirstLetter() const { return Drawn.Bank.Animation(Drawn.Bank.First(AnimationSet::MenuFont)).FirstFrame; }
		/** The number of a picture of the menus' own set. */
		int32 FrameOf(int32 Animation, int32 Frame) const { return Drawn.Bank.Animation(Drawn.Bank.First(AnimationSet::MenuPictures) + Animation).FirstFrame + Frame; }

		/** One of the first game's Jazz, who has to be there. */
		int32 FrameOfFirstJazz(int32 Pose, int32 Frame) const { return Drawn.Bank.Animation(Drawn.Bank.First(Character::FirstJazz) + Pose).FirstFrame + Frame; }
		bool HasFirstJazz() const { return Drawn.FirstJazz != nullptr; }

		static constexpr int32 Lively = 0x4000;
		static constexpr int32 Gentle = 0x8000;

		const FDrawContext& OnPage() const { return *Page; }
		const FDrawContext& OnScreen() const { return *Screen; }
		/** Where the light of something on the page is. */
		FMenuLamp LampAt(int32 X, int32 Y, FMenuLamp::EKind Kind = FMenuLamp::EKind::Spot, int32 Size = 0) const { return {Field.X + X, Y, Kind, Size}; }
		/** How the page's letters come. */
		FFlyingLetters::EWay Way() const { return Flying.Now(); }
		/** Another number for every text and picture of a step, the same in each, by which what moves is known again. */
		uint32 NextKey();

		FMenuClock Clock;
		FRandomNumbers Luck;
		const FMenuArt& Art() const { return Drawn; }

		const FFrame& Latest() const { return Frames[Newest]; }
		const FFrame* Previous() const;
		const FImageSheet& Sheet() const { return Images.Sheet(); }

	private:
		void Open(FPictureColours& Used);
		void AddFoot();

		FMenuArt Drawn;
		FPlayImages Images;
		FPictureColours Colours;
		FPictureColours Black{FColourSet{}};
		FMenuLight Light;
		FFallingSnow Snow;
		std::array<FFrame, 2> Frames;
		std::size_t Newest = 0;
		/** Pictures since the last one that has nothing to do with the next. */
		int32 PicturesShown = 0;

		FBox Field;
		FBox Whole;
		/** For the picture that is being drawn. */
		std::optional<FDrawContext> Page;
		std::optional<FDrawContext> Screen;
		std::vector<FWrittenLetter> Letters;
		int32 PagesBegun = 0;
		FFlyingLetters Flying{FFlyingLetters::EWay::Grow};
		uint32 KeysGiven = 0;
	};
}
