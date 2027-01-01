#include "Presentation/ColourDepth.h"
#include "Presentation/FrameRaster.h"

#include <cmath>
#include <span>

namespace Carrotus
{
	namespace
	{
		template <typename FDepth>
		class TFramePainter
		{
		public:
			using FPixel = typename FDepth::FPixel;

			TFramePainter(const FFrame& InFrame, const FImageSheet& InSheet, FPixelScale InScale, TColourRaster<FPixel>& InRaster)
				: Frame(InFrame)
				, Sheet(InSheet)
				, Scale(InScale)
				, Raster(InRaster)
			{
				Raster.Width = Frame.Width * Scale.X;
				Raster.Height = Frame.Height * Scale.Y;
				Raster.Pixels.assign(static_cast<std::size_t>(Raster.Width) * static_cast<std::size_t>(Raster.Height), FPixel{});
			}

			void Draw(const FFrameQuad& Quad)
			{
				constexpr uint8 UpperHalf = 0x80;
				const FColourSet& Colours = Frame.Colours[Quad.Ink.Colours];
				for (int32 Row = 0; Row < Quad.Box.Height; ++Row)
				{
					for (int32 Column = 0; Column < Quad.Box.Width; ++Column)
					{
						if (Quad.MaskU != FFrameQuad::NoMask && Number(Quad, Quad.MaskU + Column, Quad.MaskV + Row) < UpperHalf)
						{
							continue;
						}
						const bool bOneColour = Quad.Ink.Keep == 0 && Quad.Ink.ClearFrom > Quad.Ink.ClearTo;
						const uint8 Found = bOneColour ? uint8{0} : Number(Quad, Quad.U + Column * Quad.StepU, Quad.V + Row);
						if (!Quad.Ink.IsClear(Found))
						{
							FPixel& Pixel = At(Quad.Box.X + Column, Quad.Box.Y + Row);
							Pixel = FDepth::Laid(Colours[Quad.Ink.Of(Found)], Quad.Ink, Pixel);
						}
					}
				}
			}

			/** Goes on by whole pixels from the start of each cell, so that the picture jumps a little from cell to cell. */
			void Backdrop(const FFrameView& View)
			{
				if (View.Backdrop.Image == FFrameBackdrop::None)
				{
					return;
				}
				constexpr int32 CellSize = 32;
				constexpr int32 Last = FFrameBackdrop::Side - 1;
				const FImageSheet::FPlace& Place = Sheet.Place(View.Backdrop.Image);
				const int32 StepU = View.Backdrop.StepU;
				const int32 StepV = View.Backdrop.StepV;
				const int32 MiddleX = View.Window.Width / Scale.X / 2;
				const int32 MiddleY = View.Window.Height / Scale.Y / 2;
				for (int32 Y = 0; Y < View.Window.Height; ++Y)
				{
					const int32 Down = Y / Scale.Y - MiddleY;
					for (int32 X = 0; X < View.Window.Width; ++X)
					{
						const int32 InCell = X / Scale.X % CellSize;
						const int32 Across = X / Scale.X - InCell - MiddleX;
						const int32 U = ((Across * StepU - Down * StepV) >> 16) + InCell * StepU / 0x10000;
						const int32 V = ((Across * StepV + Down * StepU) >> 16) + InCell * StepV / 0x10000;
						const FColour& Colour = Frame.Colours.front()[Sheet.At(Place.X + (U & Last), Place.Y + (V & Last))];
						At(View.Window.X + X, View.Window.Y + Y) = FDepth::Laid(Colour, FInk{}, FPixel{});
					}
				}
			}

			void Ground(const FFrameView& View)
			{
				if (View.Ground.Image == FFrameGround::None)
				{
					return;
				}
				/** Colours are looked up this often, and blended in between. */
				constexpr int32 Every = 4;
				constexpr int32 CellSize = 32;
				const FImageSheet::FPlace& Place = Sheet.Place(View.Ground.Image);
				const std::vector<FGroundRow> Rows = FindGroundRows(View.Ground, View.Window.Width / Scale.X, View.Window.Height / Scale.Y);
				for (int32 Y = 0; Y < View.Window.Height; ++Y)
				{
					const FGroundRow& Row = Rows[static_cast<std::size_t>(Y / Scale.Y)];
					const auto ColourAt = [&](int32 U)
					{
						FColour Colour = Frame.Colours.front()[Sheet.At(Place.X + (U & (FFrameGround::Side - 1)), Place.Y + Row.V)];
						for (std::size_t Part = 0; Part < Colour.size(); ++Part)
						{
							constexpr int32 Whole = 63;
							constexpr int32 Most = 0xf7;
							Colour[Part] = static_cast<uint8>(std::min((Colour[Part] * Row.Fade + View.Ground.Far[Part] * (Whole - Row.Fade)) / Whole, Most));
						}
						return Colour;
					};
					for (int32 X = 0; X < View.Window.Width; ++X)
					{
						const int32 Column = X / Scale.X;
						const auto Cell = static_cast<int32>(static_cast<uint32>(Row.U) + static_cast<uint32>(Column / CellSize * CellSize * Row.Step));
						const int32 Stop = Column % CellSize / Every * Every;
						const FColour From = ColourAt((Cell >> 16) + ((Stop * Row.Step + 0x8000) >> 16));
						const FColour To = ColourAt((Cell >> 16) + (((Stop + Every) * Row.Step + 0x8000) >> 16));
						const int32 Between = Column % Every;
						std::array<int32, 3> Twice{};
						for (std::size_t Part = 0; Part < Twice.size(); ++Part)
						{
							const int32 Middle = (From[Part] + To[Part]) >> 1;
							Twice[Part] = Between == 0 ? 2 * From[Part] : Between == 1 ? From[Part] + Middle : Between == 2 ? From[Part] + To[Part] : To[Part] + Middle;
						}
						At(View.Window.X + X, View.Window.Y + Y) = FDepth::Halved(Twice);
					}
				}
			}

			void Floor(const FFrameView& View)
			{
				if (View.Floor.Map == FFrameFloor::None)
				{
					return;
				}
				constexpr int32 LastPixel = FFrameFloor::MapSize * FFrameFloor::TileSize - 1;
				constexpr int32 Size = FFrameFloor::TileSize;
				constexpr uint8 InShadow = 3;
				const FImageSheet::FPlace& Map = Sheet.Place(View.Floor.Map);
				const FImageSheet::FPlace& Tiles = Sheet.Place(View.Floor.Tiles);
				for (int32 Y = View.Floor.FirstRow * Scale.Y; Y < View.Window.Height; ++Y)
				{
					const double Row = (Y + 0.5) / Scale.Y - 0.5;
					for (int32 X = 0; X < View.Window.Width; ++X)
					{
						const double Column = (X + 0.5) / Scale.X - 0.5;
						const std::array<double, 2> Place = View.Floor.PlaceAt(Column, Row);
						const int32 U = static_cast<int32>(std::floor(Place[0])) & LastPixel;
						const int32 V = static_cast<int32>(std::floor(Place[1])) & LastPixel;
						const uint8 Tile = Sheet.At(Map.X + U / Size, Map.Y + V / Size);
						const uint8 Found = Sheet.At(Tiles.X + Tile * Size % Tiles.Width + U % Size, Tiles.Y + V % Size);
						const uint8 Seen = View.Floor.IsInShadow(Column, Row) ? static_cast<uint8>(Found & InShadow) : Found;
						At(View.Window.X + X, View.Window.Y + Y) = FDepth::Laid(Frame.Colours.front()[Seen], FInk{}, FPixel{});
					}
				}
			}

			void Water(const FFrameView& View)
			{
				const FFrameWater& Water = View.Water;
				if (!Water.bShown || Water.Surface >= View.Window.Height)
				{
					return;
				}
				/** What is seen in water lies this much further down. */
				constexpr int32 Lower = 5;
				const std::vector<FPixel> Behind = Raster.Pixels;
				const std::array<int32, 256>& Wave = WaterWave();
				const FColourSet& Glints = Frame.Colours[Water.Colours];
				const int32 First = std::max(Water.Surface, 0);
				const std::vector<FWaterRow> Rows = FindWaterRows(Water, First / Scale.Y, View.Window.Height / Scale.Y);
				for (int32 Y = First; Y < View.Window.Height; ++Y)
				{
					const FWaterRow& Row = Rows[static_cast<std::size_t>(Y / Scale.Y)];
					const int32 Lighter = std::max(FFrameWater::LightRows - (Y - Water.Surface) / Scale.Y, 0);
					for (int32 X = 0; X < View.Window.Width; ++X)
					{
						const int32 Quarter = X / Scale.X / 4;
						const int32 Aside = Wave[static_cast<uint8>(Row.Aside + Quarter * 4)];
						const int32 Down = Wave[static_cast<uint8>(Row.Down + Quarter)];
						const int32 FromX = std::clamp(X + (Aside >> 8) * Scale.X, 0, View.Window.Width - 1);
						const int32 FromY = std::min(Y + (Lower + (Down >> 8)) * Scale.Y, View.Window.Height - 1);
						const FColour& Glint = Glints[static_cast<std::size_t>((Aside + Down + 0x800) >> 7)];
						At(View.Window.X + X, View.Window.Y + Y) = FDepth::Watered(Behind[PlaceOf(View.Window.X + FromX, View.Window.Y + FromY)], Glint, Lighter);
					}
				}
			}

			void Light(const FFrameView& View)
			{
				const std::vector<uint8>& Corners = View.Light.Corners;
				if (Corners.empty())
				{
					return;
				}
				const int32 Across = FFrameLight::CellSize * Scale.X;
				const int32 Down = FFrameLight::CellSize * Scale.Y;
				for (int32 Row = 0; Row < View.Window.Height; ++Row)
				{
					const uint8* const Line = Corners.data() + Row / Down * View.Light.Across;
					const int32 Y = Row % Down;
					for (int32 Column = 0; Column < View.Window.Width; ++Column)
					{
						const uint8* const Top = Line + Column / Across;
						const uint8* const Bottom = Top + View.Light.Across;
						if (Top[0] == FFrameLight::Full && Top[1] == FFrameLight::Full && Bottom[0] == FFrameLight::Full && Bottom[1] == FFrameLight::Full)
						{
							continue;
						}
						const int32 X = Column % Across;
						const int32 Sum = (Top[0] * (Across - X) + Top[1] * X) * (Down - Y) + (Bottom[0] * (Across - X) + Bottom[1] * X) * Y;
						FPixel& Pixel = At(View.Window.X + Column, View.Window.Y + Row);
						Pixel = FDepth::Lit(Pixel, Sum * 256 / (Across * Down));
					}
				}
			}

			/** Shows what lies below bent, but nothing from outside the window. */
			void Bend(const FFrameQuad& Quad, const FBox& Window)
			{
				const std::vector<FPixel> Below = Raster.Pixels;
				for (int32 Row = 0; Row < Quad.Box.Height; ++Row)
				{
					for (int32 Column = 0; Column < Quad.Box.Width; ++Column)
					{
						const uint8 Across = Number(Quad, Quad.U + Column, Quad.V + Row);
						if (Across == 0)
						{
							continue;
						}
						const int32 Down = Number(Quad, Quad.MaskU + Column, Quad.MaskV + Row);
						const int32 X = Quad.Box.X + Column + (Across - FFrameItem::BubbleCentre) * Quad.Scale.X;
						const int32 Y = Quad.Box.Y + Row + (Down - FFrameItem::BubbleCentre) * Quad.Scale.Y;
						const bool bInside = !Common(Window, {X, Y, 1, 1}).IsEmpty();
						const FPixel Seen = bInside ? Below[PlaceOf(X, Y)] : FPixel{};
						const bool bHasTint = Quad.Ink.Below == 0 && bInside;
						At(Quad.Box.X + Column, Quad.Box.Y + Row) = bHasTint ? FDepth::Bubbled(Seen) : FDepth::Laid(FColour{}, Quad.Ink, Seen);
					}
				}
			}

		private:
			uint8 Number(const FFrameQuad& Quad, int32 U, int32 V) const { return Sheet.At(U / Quad.Scale.X, V / Quad.Scale.Y); }
			std::size_t PlaceOf(int32 X, int32 Y) const { return static_cast<std::size_t>(Y) * static_cast<std::size_t>(Raster.Width) + static_cast<std::size_t>(X); }
			FPixel& At(int32 X, int32 Y) { return Raster.Pixels[PlaceOf(X, Y)]; }

			const FFrame& Frame;
			const FImageSheet& Sheet;
			FPixelScale Scale;
			TColourRaster<FPixel>& Raster;
		};

		template <typename FDepth>
		void DrawAll(const FFrameLayout& Layout, const FFrame& Frame, const FImageSheet& Sheet, FPixelScale Scale, TColourRaster<typename FDepth::FPixel>& Raster)
		{
			TFramePainter<FDepth> Painter(Frame, Sheet, Scale, Raster);
			const std::span<const FFrameQuad> Quads = Layout.AllQuads();
			const auto DrawQuads = [&](std::span<const FFrameQuad> Some)
			{
				for (const FFrameQuad& Quad : Some)
				{
					if (Quad.bBends)
					{
						Painter.Bend(Quad, Layout.WindowAround(Quad));
					}
					else
					{
						Painter.Draw(Quad);
					}
				}
			};
			for (const FFrameView& View : Layout.AllViews())
			{
				Painter.Backdrop(View);
				Painter.Ground(View);
				Painter.Floor(View);
			}
			DrawQuads(Quads.first(Layout.FrontFrom()));
			for (const FFrameView& View : Layout.AllViews())
			{
				Painter.Water(View);
				Painter.Light(View);
			}
			DrawQuads(Quads.subspan(Layout.FrontFrom()));
		}
	}

	void DrawFrame(const FFrameLayout& Layout, const FFrame& Frame, const FImageSheet& Sheet, FPixelScale Scale, FColourRaster& Raster)
	{
		DrawAll<FFullColour>(Layout, Frame, Sheet, Scale, Raster);
	}

	void DrawFrame(const FFrameLayout& Layout, const FFrame& Frame, const FImageSheet& Sheet, FPixelScale Scale, FHighColourRaster& Raster)
	{
		DrawAll<FHighColour>(Layout, Frame, Sheet, Scale, Raster);
	}
}
