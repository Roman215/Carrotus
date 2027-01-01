#include "Jazz2/Picture/ShieldPictures.h"
#include "Jazz2/Picture/PlayPicture.h"
#include "Jazz2/Play/StepContext.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 TextureMask = FShieldPictures::TextureSide - 1;
		constexpr int32 WholeSize = 0x20;

		/** A ball that is pressed: a step of one pixel on the screen is one of so many 256ths on the ball. */
		struct FBall
		{
			int32 Size = WholeSize;
			int32 StepX = 0x10e;
			int32 StepY = 300;
			/** Whether rows are cut to the lesser whole number, not towards the middle as columns are. */
			bool bRowsFloor = false;

			int32 Across(int32 Column) const { return Column * StepX / 256; }
			int32 Down(int32 Row) const { return bRowsFloor ? Row * StepY >> 8 : Row * StepY / 256; }
			int32 HalfWidth() const { return Size * 256 / StepX; }
			int32 HalfHeight() const { return Size * 256 / StepY; }
			/** The original's own tables end here. */
			bool IsThere() const { return StepX > 0 && StepY > 0 && HalfWidth() > 0 && HalfWidth() <= 128 && HalfHeight() > 0 && HalfHeight() <= 128; }
		};

		/** It trembles when the screen shakes, and flattens with crouching and speed. */
		FBall BallOf(const FPlayer& P, FBall Ball)
		{
			constexpr int32 ShakenWidth = 0x10e;
			constexpr int32 ShakenHeight = 300;
			if (P.ShieldTime < 1)
			{
				Ball.Size = std::max(P.ShieldTime / 4 + WholeSize, 1);
			}
			if (P.ShakeY != 0)
			{
				const int32 Angle = Wrapped(int64{P.Shaking} * P.Shaking - int64{P.ShakeY} * P.ShakeY);
				const int32 Trembles = Wrapped(int64{Sine(Angle)} * (P.ShakeY / 4)) / 0x4000;
				Ball.StepX = ShakenWidth - Trembles;
				Ball.StepY = ShakenHeight + Trembles;
			}
			if (P.CrouchTime != 0)
			{
				Ball.StepY += Ball.StepY / 2;
			}
			Ball.StepY += std::abs(P.SpeedX) / 0x4000;
			return Ball;
		}

		int32 RootOf(int32 Square)
		{
			return static_cast<int32>(std::sqrt(static_cast<float>(Square)));
		}

		/** Goes over the pixels of a ball row by row: Each gets the pixel's column and row from the middle, and the way from the middle to the ball's front. */
		template <typename FEach>
		void EachPixel(const FBall& Ball, FEach&& Each)
		{
			for (int32 Row = -Ball.HalfHeight(); Row < Ball.HalfHeight(); ++Row)
			{
				const int32 B = Ball.Down(Row);
				for (int32 Column = -Ball.HalfWidth(); Column < Ball.HalfWidth(); ++Column)
				{
					const int32 A = Ball.Across(Column);
					if (const int32 Square = Ball.Size * Ball.Size - A * A - B * B; Square >= 0)
					{
						Each(Column, Row, RootOf(Square));
					}
				}
			}
		}

		/** Puts a shield's picture around its player, or where it ended. */
		void PlaceAround(FFrameItem& Item, const FPlayer& P, const FBall& Ball, uint32 Key)
		{
			const bool bEnded = P.ShieldTime < 1;
			Item.X = bEnded ? P.ShieldEndX : P.X;
			Item.Y = bEnded ? P.ShieldEndY : P.Y;
			Item.OffsetX = -Ball.HalfWidth();
			Item.OffsetY = -Ball.HalfHeight() + (bEnded ? 0x10 - Ball.Size / 2 : P.Hanging * 8) + (P.CrouchTime != 0 ? 10 : 0);
			Item.bFromCorner = true;
			Item.Key = Key;
		}

		const FPlayer& PlayerIn(const FViewContext& C, const FPicture& Picture)
		{
			return C.State.Players[Picture.Param];
		}

		bool IsBehind(const FPicture& Picture)
		{
			return Picture.Layer != PlayLayer;
		}
	}

	FShieldPictures::FShieldPictures(std::vector<uint8> InFire)
		: Waves(MakeWaves())
		, Fire(std::move(InFire))
	{
	}

	std::vector<uint8> FShieldPictures::MakeWaves()
	{
		std::vector<uint8> Waves(static_cast<std::size_t>(TextureSide) * TextureSide);
		constexpr int32 Middle = TextureSide / 2;
		constexpr int32 Wavelength = 64;
		constexpr int32 HeightOfStep = 0x2492;
		constexpr int32 First = 0x100;
		for (int32 Row = 0; Row < TextureSide; ++Row)
		{
			for (int32 Column = 0; Column < TextureSide; ++Column)
			{
				const int32 Between = std::abs(Column - Middle) * std::abs(Row - Middle) * 2 / Wavelength;
				const int32 Height = Sine(First + Row * 0x400 / Wavelength) + Sine(First + Column * 0x400 / Wavelength) + Sine(Between);
				Waves[static_cast<std::size_t>(Row * TextureSide + Column)] = static_cast<uint8>(std::abs(Height) / HeightOfStep);
			}
		}
		return Waves;
	}

	void FShieldPictures::Add(const FViewContext& C, const FPicture& Picture) const
	{
		switch (static_cast<int32>(Picture.Mode) - static_cast<int32>(EDrawMode::FirstShield))
		{
		case 0:
			AddBubble(C, Picture);
			break;
		case 1:
			AddShine(C, Picture);
			break;
		case 2:
			AddFire(C, Picture);
			break;
		default:
			AddPlasma(C, Picture);
			break;
		}
	}

	/** What is behind it is seen as through a drop of water. */
	void FShieldPictures::AddBubble(const FViewContext& C, const FPicture& Picture) const
	{
		constexpr int32 Near = 0x20;
		const FPlayer& P = PlayerIn(C, Picture);
		const FBall Ball = BallOf(P, {});
		if (!Ball.IsThere())
		{
			return;
		}
		const int32 Width = Ball.HalfWidth() * 2;
		const int32 Height = Ball.HalfHeight() * 2;
		std::vector<uint8> Ways(static_cast<std::size_t>(Width) * 2 * static_cast<std::size_t>(Height));
		EachPixel(Ball, [&](int32 Column, int32 Row, int32 Root)
		{
			const auto Way = [&](int32 From, int32 Step)
			{
				return static_cast<uint8>(std::clamp(From * Step / 256 * 2 * Near / (Root + Near) - From + FFrameItem::BubbleCentre, 1, 255));
			};
			const auto Place = static_cast<std::size_t>((Row + Ball.HalfHeight()) * Width * 2 + Column + Ball.HalfWidth());
			Ways[Place] = Way(Column, Ball.StepX);
			Ways[Place + static_cast<std::size_t>(Width)] = Way(Row, Ball.StepY);
		});
		const FSheetPicture Made = C.Images.AddOfStep(Width * 2, Height, Ways, 0);
		if (Made.Image != FFrameItem::None)
		{
			FFrameItem& Item = C.Add(ViewLayer::Things, Made);
			Item.Kind = EFrameItem::Bubble;
			PlaceAround(Item, P, Ball, Picture.Key);
		}
	}

	namespace
	{
		/** Adds a ball made of colour numbers, which SeenAt gives for a pixel's place from the middle and its way to the front. */
		template <typename FSeen>
		void AddBall(const FViewContext& C, const FPicture& Picture, const FBall& Ball, uint8 Clear, FInk Ink, FSeen&& SeenAt)
		{
			const int32 Width = Ball.HalfWidth() * 2;
			std::vector<uint8> Pixels(static_cast<std::size_t>(Width) * static_cast<std::size_t>(Ball.HalfHeight() * 2), Clear);
			EachPixel(Ball, [&](int32 Column, int32 Row, int32 Root)
			{
				Pixels[static_cast<std::size_t>((Row + Ball.HalfHeight()) * Width + Column + Ball.HalfWidth())] = SeenAt(Column, Row, Root);
			});
			const FSheetPicture Made = C.Images.AddOfStep(Width, Ball.HalfHeight() * 2, Pixels, Clear);
			if (Made.Image != FFrameItem::None)
			{
				FFrameItem& Item = C.Add(ViewLayer::Things, Made);
				Item.Ink.Colours = Ink.Colours;
				Item.Ink.Own = Ink.Own;
				Item.Ink.Below = Ink.Below;
				PlaceAround(Item, PlayerIn(C, Picture), Ball, Picture.Key);
			}
		}
	}

	void FShieldPictures::AddPlasma(const FViewContext& C, const FPicture& Picture) const
	{
		constexpr uint8 FirstBefore = 0x50;
		constexpr uint8 FirstBehind = 0x52;
		constexpr int32 Heights = 4;
		const FBall Ball = BallOf(PlayerIn(C, Picture), {});
		if (!Ball.IsThere())
		{
			return;
		}
		const int32 Now = C.State.Steps;
		const int32 Flow = IsBehind(Picture) ? -Now : Now;
		const uint8 First = IsBehind(Picture) ? FirstBehind : FirstBefore;
		const int32 Away = Sine((Now & 0x7f) * 8) / 0x400 + 0x50;
		const int32 Closeness = Sine(Now * 4) / 0x2000 + 0x28;
		FInk Ink;
		Ink.Own = 2;
		Ink.Below = 2;
		AddBall(C, Picture, Ball, 0, Ink, [&](int32 Column, int32 Row, int32 Root) -> uint8
		{
			const int32 U = Ball.Across(Column) * Closeness * 2 / (Root + Away) + Flow;
			const int32 V = Ball.Down(Row) * Closeness * 2 / (Root + Away) + Flow;
			const uint8 Height = Waves[static_cast<std::size_t>((V & TextureMask) * TextureSide + (U & TextureMask))];
			return Height < Heights ? static_cast<uint8>(First + Height) : uint8{0};
		});
	}

	void FShieldPictures::AddFire(const FViewContext& C, const FPicture& Picture) const
	{
		constexpr uint8 Outside = 0xff;
		constexpr int32 Closeness = 64;
		const FBall Ball = BallOf(PlayerIn(C, Picture), {WholeSize, 300, 0x10e, true});
		if (!Ball.IsThere())
		{
			return;
		}
		const int32 Now = C.State.Steps;
		const bool bBehind = IsBehind(Picture);
		const int32 Flow = bBehind ? -(Now >> 2) : Now >> 2;
		const int32 Away = (Cosine(bBehind ? Now * 4 : Now) + Sine(bBehind ? Now : Now * 4)) / 0x1000 + 0x32;
		// Two bands of light run through the texture's 256 heights.
		std::array<uint8, 256> Numbers{};
		const int32 Band = (bBehind ? Now + 0x10 : Now) & 0xff;
		for (int32 Height = 2; Height < 256; ++Height)
		{
			const int32 Apart = std::abs(Height - Band) & 0x7f;
			const int32 FromBand = Apart > 0x40 ? 0x80 - Apart : Apart;
			if (FromBand < (bBehind ? 0x0f : 0x0e))
			{
				Numbers[static_cast<std::size_t>(Height)] = static_cast<uint8>(bBehind ? FromBand / 3 + 0x2a : FromBand / 2 + 0x28);
			}
		}
		FInk Ink;
		Ink.Colours = C.Colours.Find(EColours::Fire);
		Ink.Below = FInk::AllQuarters;
		AddBall(C, Picture, Ball, Outside, Ink, [&](int32 Column, int32 Row, int32 Root)
		{
			const int32 U = Ball.Across(Column) * Closeness / (Root + Away);
			const int32 V = Ball.Down(Row) * Closeness / (Root + Away) + Flow;
			return Numbers[Fire[static_cast<std::size_t>((V & TextureMask) * TextureSide + (U & TextureMask))]];
		});
	}

	/** Rings of light around all places the player has just been at, the wider the later. */
	void FShieldPictures::AddShine(const FViewContext& C, const FPicture& Picture) const
	{
		constexpr uint32 FirstKey = 0x70000000;
		constexpr int32 Oldest = 0x15;
		constexpr int32 Widest = 0x20;
		constexpr int32 MostBetween = 6;
		const FPlayer& P = PlayerIn(C, Picture);
		const int32 Now = C.State.Steps;
		const int32 Breath = Sine((Now & 0x3f) * 0x10) / 0x2000;
		const int32 Rings = std::clamp((std::abs(P.SpeedY) >> 17) + (std::abs(P.SpeedX) >> 17), 1, MostBetween);
		const uint8 Light = C.Colours.Find(EColours::Shine);
		int32 X = 0;
		int32 Y = 0;
		for (int32 Back = Oldest; Back > 0; --Back)
		{
			const int32 Place = P.Path[static_cast<std::size_t>(Now - Back & (FPlayer::PathLength - 1))];
			const int32 ToX = Wrapped(int64{Place} * Pixel);
			const int32 ToY = Place & ~0xffff;
			if (Back == Oldest)
			{
				X = ToX;
				Y = ToY;
				continue;
			}
			const int32 Radius = std::clamp(Breath - Back + Widest, 0, FPlayImages::WidestRing);
			const int32 StepX = (ToX - X) / Rings;
			const int32 StepY = (ToY - Y) / Rings;
			for (int32 Ring = 0; Ring < Rings; ++Ring)
			{
				FFrameItem& Item = C.Add(ViewLayer::Things, C.Images.Ring(Radius));
				Item.Ink.Colours = Light;
				Item.Ink.Below = FInk::AllQuarters;
				Item.X = X;
				Item.Y = Y;
				Item.OffsetX = -Radius;
				Item.OffsetY = -Radius;
				Item.bFromCorner = true;
				Item.Key = FirstKey + uint32{Picture.Param} * 0x100 + static_cast<uint32>(Back * 8 + Ring);
				X += StepX;
				Y += StepY;
			}
		}
	}

	TResult<FPlayArt> ReadPlayArt(const FDataLibrary& Library, FLanguageFile Words, bool bEnglish)
	{
		TResult<std::vector<uint8>> Fire = Library.Read("Shield.Plasma");
		if (!Fire)
		{
			return Fire.Error();
		}
		if (Fire.Value().size() != static_cast<std::size_t>(FShieldPictures::TextureSide) * FShieldPictures::TextureSide)
		{
			return MakeError("the fire shield's texture has another size than it should");
		}
		return FPlayArt{std::move(Fire.Value()), std::move(Words), bEnglish};
	}
}
