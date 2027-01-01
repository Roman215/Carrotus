#include "Jazz2/Picture/ScreenPictures.h"
#include "Jazz2/Mods/Look.h"
#include "Jazz2/Play/StepContext.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	int32 FScreenPictures::FrameAfter(int32 Animation, int32 Time) const
	{
		const FLoadedAnimation& Found = C.Bank.Animation(Animation);
		return Found.FirstFrame + Time % std::max<int32>(Found.Count, 1);
	}

	FFrameItem& FScreenPictures::Show(int32 X, int32 Y, int32 Frame, uint32 Key) const
	{
		const FLoadedFrame& Found = C.Bank.Drawn(Frame);
		FFrameItem& Item = C.Add(ViewLayer::Screen, C.Images.Sprite(Frame));
		Item.X = X * Pixel;
		Item.Y = Y * Pixel;
		Item.OffsetX = Found.Hot.X;
		Item.OffsetY = Found.Hot.Y;
		Item.Key = Key;
		return Item;
	}

	FFrameItem& FScreenPictures::ShowGem(int32 X, int32 Y, int32 Frame, int32 Kind, uint32 Key) const
	{
		FFrameItem& Item = Show(X, Y, Frame, Key);
		Item.Ink.Colours = C.Colours.Find(EColours::Gem, Kind);
		Item.Ink.Below = 1;
		return Item;
	}

	FFrameItem& FScreenPictures::ShowPlayers(const FPlayer& P, int32 X, int32 Y, int32 Frame) const
	{
		FFrameItem& Item = Show(X, Y, Frame);
		Item.Ink.Colours = C.Colours.FindPlayer(C.Bank, Frame, P.OwnColours);
		return Item;
	}

	int32 FScreenPictures::SeenOn(const FPlayer& P, int32 Frame) const
	{
		return C.Bank.Seen(C.World.Wears[static_cast<std::size_t>(&P - C.State.Players.data())], Frame);
	}

	void FScreenPictures::ShowPlayer(const FPlayer& P, bool bMirrored) const
	{
		constexpr uint32 OwnKey = 0x71000000;
		const int32 Shown = SeenOn(P, P.Frame);
		FFrameItem& Item = ShowPlayers(P, 0, 0, Shown);
		Item.Layer = C.LayerOf(ViewLayer::InView);
		Item.X = P.X - P.CameraX;
		Item.Y = P.Y - P.CameraY;
		Item.Key = OwnKey;
		if (bMirrored)
		{
			const FLoadedFrame& Frame = C.Bank.Drawn(Shown);
			Item.bMirrored = true;
			Item.OffsetX = -Frame.Hot.X - Frame.Width + 1;
		}
	}

	FPanelPictures::FPanelPictures(const FViewContext& InC)
		: FScreenPictures(InC)
		, bLarge(InC.Window.Width > 400)
		, Margin(bLarge ? 10 : 5)
		, Font(bLarge ? EFont::Large : EFont::Small)
		, TitleFont(bLarge ? EFont::Title : EFont::Large)
	{
	}

	FFrameItem& FPanelPictures::ShowFace(int32 X) const
	{
		constexpr int32 StepsEach = 6;
		const FPlayer& P = C.Player();
		const int32 Animation = P.Character == Character::FirstJazz ? AnimationOf(Character::FirstJazz, FFirstJazz::Face) : AnimationOf(AnimationSet::Explosions, FaceOf(P.Character));
		return ShowPlayers(P, X, Height, SeenOn(P, FrameAfter(Animation, C.State.Steps / StepsEach)));
	}

	int32 StepsAway(int32 Time, int32 Lasts)
	{
		constexpr int32 Slides = 70;
		return Time < Slides ? Slides - Time : std::min(Lasts - Slides - Time, 0);
	}

	std::string LapText(int32 Steps)
	{
		constexpr int32 PerSecond = 70;
		constexpr int32 PerMinute = 60 * PerSecond;
		return Filled("%2u:%02u:%02u", {Steps / PerMinute, Steps / PerSecond % 60, Steps % PerSecond * 100 / PerSecond});
	}
}
