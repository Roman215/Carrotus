#include "Presentation/FrameForCard.h"

#include <algorithm>
#include <cmath>

namespace Carrotus
{
	namespace
	{
		/** Whose pixels they are stands above their size, and whether what shines lights them up above that. */
		int32 PackScale(FPixelScale Scale, int32 Grid, bool bIsLit)
		{
			return Scale.X | Scale.Y << 8 | Grid << 16 | (bIsLit ? 1 << 24 : 0);
		}

		int32 PackInk(const FInk& Ink)
		{
			return static_cast<int32>(Ink.ClearFrom | static_cast<uint32>(Ink.ClearTo) << 8 | static_cast<uint32>(Ink.Keep) << 16 | static_cast<uint32>(Ink.Set) << 24);
		}

		int32 PackLaid(const FInk& Ink)
		{
			return static_cast<int32>(Ink.Colours | static_cast<uint32>(Ink.Own) << 8 | static_cast<uint32>(Ink.Below) << 16 | static_cast<uint32>(Ink.Shines) << 24);
		}

		/** Where a bubble looks lies no further away than this, in pixels of the game. */
		constexpr int32 BendsAcross = 128;

		FBox SeenThroughBy(const FFrameQuad& Quad, const FBox& Window, FPixelScale Scale)
		{
			const int32 Around = BendsAcross * std::max(Scale.X, Scale.Y);
			return Common({Quad.Box.X - Around, Quad.Box.Y - Around, Quad.Box.Width + 2 * Around, Quad.Box.Height + 2 * Around}, Window);
		}

		FFloats2 Point(double X, double Y) { return {static_cast<float>(X), static_cast<float>(Y)}; }

		FFloorForCard MakeFloor(const FFrameFloor& Floor, const FImageSheet& Sheet)
		{
			const FImageSheet::FPlace& Map = Sheet.Place(Floor.Map);
			const FImageSheet::FPlace& Tiles = Sheet.Place(Floor.Tiles);
			FFloorForCard Made;
			Made.Map = {Map.X, Map.Y};
			Made.Tiles = {Tiles.X, Tiles.Y, Tiles.Width};
			Made.FirstRow = Floor.FirstRow;
			Made.Horizon = static_cast<float>(Floor.Horizon - Floor.FirstRow);
			Made.Place = Point(Floor.X, Floor.Y);
			Made.SeenAt = Point(Floor.Column, Floor.Row - Floor.FirstRow);
			Made.Ahead = Point(Floor.AheadX, Floor.AheadY);
			Made.Aside = Point(Floor.AsideX, Floor.AsideY);
			Made.Known = Floor.Known;
			Made.Every = Floor.Every;
			const FFloats2 Middle = Point(Floor.ShadowX, Floor.ShadowY - Floor.FirstRow), Far = Point(Floor.ShadowAcross, Floor.ShadowDown);
			Made.Shadow = {Middle[0], Middle[1], Far[0], Far[1]};
			return Made;
		}

		void AddGround(FViewForCard& Made, const FFrameGround& Ground, const FImageSheet& Sheet, int32 Width, int32 Height)
		{
			constexpr int32 PartsAround = FFrameGround::Side << 16;
			constexpr float PartsOfPixel = 65536.0f;
			for (const FGroundRow& Row : FindGroundRows(Ground, Width, Height))
			{
				Made.GroundRows.push_back({Row.U, Row.V, Row.Step, Row.Fade});
			}
			const FImageSheet::FPlace& Place = Sheet.Place(Ground.Image);
			Made.GroundPlace = {Place.X, Place.Y};
			Made.GroundFar = {Ground.Far[0], Ground.Far[1], Ground.Far[2]};
			Made.GroundMiddle = {static_cast<float>(Ground.U & (PartsAround - 1)) / PartsOfPixel, static_cast<float>(Ground.V & (PartsAround - 1)) / PartsOfPixel};
			Made.GroundSeenAt = {static_cast<float>(Width / 2), static_cast<float>((Height - Ground.Below) / 2)};
			Made.GroundSway = static_cast<float>(Ground.Sway);
		}

		FViewForCard MakeView(const FFrameView& View, const FImageSheet& Sheet, FPixelScale Scale)
		{
			FViewForCard Made;
			Made.Window = View.Window;
			const int32 Height = View.Window.Height / Scale.Y;
			if (View.Ground.Image != FFrameGround::None)
			{
				AddGround(Made, View.Ground, Sheet, View.Window.Width / Scale.X, Height);
			}
			if (View.Floor.Map != FFrameFloor::None)
			{
				Made.Floor = MakeFloor(View.Floor, Sheet);
			}
			if (View.Backdrop.Image != FFrameBackdrop::None)
			{
				const FImageSheet::FPlace& Place = Sheet.Place(View.Backdrop.Image);
				Made.bHasBackdrop = true;
				Made.BackdropPlace = {Place.X, Place.Y};
				Made.BackdropStep = {View.Backdrop.StepU, View.Backdrop.StepV};
			}
			Made.WaterSurface = View.Window.Height;
			if (View.Water.bShown && View.Water.Surface < View.Window.Height)
			{
				Made.WaterSurface = View.Water.Surface;
				Made.WaterColours = View.Water.Colours;
				for (const FWaterRow& Row : FindWaterRows(View.Water, std::max(View.Water.Surface, 0) / Scale.Y, Height))
				{
					Made.WaterRows.push_back(Row.Aside | static_cast<uint32>(Row.Down) << 8);
				}
			}
			Made.LightCorners.assign(View.Light.Corners.begin(), View.Light.Corners.end());
			Made.LightAcross = View.Light.Corners.empty() ? 0 : View.Light.Across;
			return Made;
		}
	}

	FFrameForCard::FFrameForCard(const FFrameLayout& Layout, const FFrame& Frame, const FImageSheet& Sheet, FPixelScale InScale, const FPictureLook& InLook)
		: Look(InLook)
		, bIsFineBehind(InLook.bSmooths && std::max(InScale.X, InScale.Y) > 1)
		, Size{Frame.Width * InScale.X, Frame.Height * InScale.Y}
		, Scale(InScale)
	{
		constexpr std::size_t PartsOfQuad = 3;
		const std::vector<FFrameQuad>& AllQuads = Layout.AllQuads();
		Quads.reserve(AllQuads.size() * PartsOfQuad);
		for (std::size_t Index = 0; Index < AllQuads.size(); ++Index)
		{
			const FFrameQuad& Quad = AllQuads[Index];
			Quads.push_back({Quad.Box.X, Quad.Box.Y, Quad.Box.Width, Quad.Box.Height});
			Quads.push_back({Quad.U, Quad.V, Quad.StepU, PackInk(Quad.Ink)});
			Quads.push_back({Quad.MaskU, Quad.MaskV, PackLaid(Quad.Ink), PackScale(Quad.Scale, GridOf(Quad.Scale), Quad.bIsLit)});
			std::vector<FRun>& Its = Index < Layout.FrontFrom() ? Runs : FrontRuns;
			if (Its.empty() || Quad.bBends || Its.back().bBends)
			{
				Its.push_back({static_cast<int32>(Index), 0, Quad.bBends, Quad.bBends ? SeenThroughBy(Quad, Layout.WindowAround(Quad), InScale) : FBox()});
			}
			++Its.back().Count;
		}
		Colours.reserve(Frame.Colours.size() * Frame.Colours.front().size());
		for (const FColourSet& Set : Frame.Colours)
		{
			for (const FColour& Colour : Set)
			{
				Colours.push_back(Colour[0] | static_cast<uint32>(Colour[1]) << 8 | static_cast<uint32>(Colour[2]) << 16);
			}
		}
		LitWindows = Layout.AllLitWindows();
		if (LitWindows.size() < 2)
		{
			LitWindows = {{0, 0, Size[0], Size[1]}};
		}
		for (const FFrameView& View : Layout.AllViews())
		{
			Views.push_back(MakeView(View, Sheet, InScale));
		}
	}

	bool FFrameForCard::NeedsPicture() const
	{
		return std::ranges::any_of(Views, [](const FViewForCard& View) { return View.IsChanged(); })
			|| std::ranges::any_of(Runs, [](const FRun& Run) { return Run.bBends; });
	}

	bool FFrameForCard::HasRoomBesideViews() const
	{
		int32 Covered = 0;
		for (const FViewForCard& View : Views)
		{
			Covered += View.Window.Width * View.Window.Height;
		}
		return Covered < Size[0] * Size[1];
	}

	bool FFrameForCard::HasStepsToSmooth() const
	{
		return Look.bSmooths && std::max({Scale.X, Scale.Y, OwnScales[0].X, OwnScales[0].Y, OwnScales[1].X, OwnScales[1].Y}) > 1;
	}

	int32 FFrameForCard::TubeLines() const
	{
		// The monitors of the time drew each of 200 rows twice.
		constexpr int32 MostRowsDrawnTwice = 240;
		return !Look.bIsOnTube ? 0 : Size[1] / Scale.Y <= MostRowsDrawnTwice ? 2 : 1;
	}

	int32 FFrameForCard::GridOf(FPixelScale Pixels)
	{
		if (Pixels == Scale)
		{
			return 0;
		}
		for (int32 Index = 0; Index < MostOwnScales; ++Index)
		{
			FPixelScale& Own = OwnScales[static_cast<std::size_t>(Index)];
			if (Own == Pixels || Own == NoScale)
			{
				Own = Pixels;
				return Index + 1;
			}
		}
		// A frame has no more of them.
		return MostOwnScales;
	}

	FShrunkWindow ShrinkWindow(const FBox& Window, const FInts2& FrameSize, const FInts2& Size)
	{
		const auto Nearest = [](int32 Place, int32 From, int32 To)
		{
			return static_cast<int32>(std::floor(static_cast<float>(Place) * (static_cast<float>(To) / static_cast<float>(From)) + 0.5f));
		};
		const int32 Left = Nearest(Window.X, FrameSize[0], Size[0]), Top = Nearest(Window.Y, FrameSize[1], Size[1]);
		const int32 Right = Nearest(Window.X + Window.Width, FrameSize[0], Size[0]), Bottom = Nearest(Window.Y + Window.Height, FrameSize[1], Size[1]);
		return {{Left, Top, Right - Left, Bottom - Top},
			{static_cast<float>(Left) + 0.5f, static_cast<float>(Top) + 0.5f, static_cast<float>(Right) - 0.5f, static_cast<float>(Bottom) - 0.5f}};
	}

	FSpreadSteps SpreadStepsFor(FPixelScale Scale, float Reach)
	{
		constexpr float UsualScale = 3.0f;
		return {{Reach * static_cast<float>(Scale.X) / UsualScale, 0.0f}, {0.0f, Reach * static_cast<float>(Scale.Y) / UsualScale}};
	}
}
