#include "Jazz2/Picture/LightGrid.h"

#include "Jazz2/Play/StepContext.h"

#include <algorithm>
#include <cstdlib>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 LaserShield = 4;

		/** How an object shines. */
		enum class ELight : uint8
		{
			Spot = 1,
			BrightSpot = 2,
			Glow = 3,
			Flicker = 4,
			Disc = 5,
			Beam = 6,
			Plasma = 7,
			Ring = 8,
			BrightRing = 9,
		};

		/** Whole pixels, rounded towards 0. */
		int32 Whole(int32 Place)
		{
			return Place / Pixel;
		}
	}

	void FLightGrid::BeginWith(int32 Light)
	{
		LastColumn = LastRow = -1;
		First = static_cast<uint8>(std::clamp(Light, 0, Most));
	}

	void FLightGrid::GoTowards(int32 Light)
	{
		constexpr int32 Up = 4;
		constexpr int32 Down = 6;
		const int32 Count = LastColumn + 1;
		for (int32 Row = 0; Row <= LastRow; ++Row)
		{
			uint8* const InRow = &At(0, Row);
			for (int32 Column = 0; Column < Count; ++Column)
			{
				const int32 Cell = InRow[Column];
				InRow[Column] = static_cast<uint8>(Cell < Light - Up ? Cell + Up : Cell <= Light + Down ? Light : Cell - Down);
			}
		}
	}

	void FLightGrid::AddPoint(const FViewContext& C, int32 X, int32 Y, int32 Light)
	{
		const FPlayer& P = C.Player();
		const int32 Right = Whole(Wrapped(int64{X} - P.CameraX + Margin * CellSize * Pixel)) + CellSize / 2;
		const int32 Down = Whole(Wrapped(int64{Y} - P.CameraY + Margin * CellSize * Pixel)) + CellSize / 2;
		const int32 InX = Right & (CellSize - 1);
		const int32 InY = Down & (CellSize - 1);
		const auto Add = [&](int32 Column, int32 Row, int32 More)
		{
			if (IsInside(Column, Row))
			{
				uint8& Cell = At(Column, Row);
				Cell = static_cast<uint8>(std::min(Cell + More + Light, Most));
			}
		};
		const int32 Column = Right / CellSize;
		const int32 Row = Down / CellSize;
		Add(Column, Row, InX + InY);
		Add(Column + 1, Row, CellSize - InX + InY);
		Add(Column, Row + 1, CellSize - InY + InX);
		Add(Column + 1, Row + 1, 2 * CellSize - InX - InY);
	}

	void FLightGrid::AddPlasma(const FViewContext& C, int32 X, int32 Y, int32 Time)
	{
		constexpr int32 Lights = 16;
		constexpr int32 LongTime = 0xad1;
		const FPlayer& P = C.Player();
		const int32 Size = Time < 0x20 ? (0x20 - Time) * 8 : Time < LongTime ? 8 : Time * 8 - 0x5678;
		for (int32 Light = 0; Light < Lights; ++Light)
		{
			int32 Reach = Sine((Light * 0x20 + C.State.Steps & 0xff) * 4) / 0x800;
			Reach += Reach < 0 ? -Size : Size;
			const int32 Angle = (Light + 1) * C.State.Steps + Light * 0x80;
			const int32 Column = (Wrapped(int64{Sine(Angle)} * Reach - P.CameraX + X) + (Margin + 1) * CellSize * Pixel) / (CellSize * Pixel);
			const int32 Row = (Wrapped(int64{Cosine(Angle)} * Reach - P.CameraY + Y) + (Margin + 1) * CellSize * Pixel) / (CellSize * Pixel);
			if (IsInside(Column, Row))
			{
				uint8& Cell = At(Column, Row);
				Cell = static_cast<uint8>(std::min(Cell + 0x10 + 4 * Light, Most));
			}
		}
	}

	void FLightGrid::AddObject(const FViewContext& C, const FObject& O)
	{
		constexpr int32 IceRadius = 4;
		constexpr int32 IceLight = 0x50;
		constexpr int32 FlickerRadius = 12;
		const FPlayer& P = C.Player();
		const int32 X = Whole(Wrapped(int64{O.X} - P.CameraX + Margin * CellSize * Pixel));
		const int32 Y = Whole(Wrapped(int64{O.Y} - P.CameraY + Margin * CellSize * Pixel));
		const int32 Column = X / CellSize;
		const int32 Row = Y / CellSize;
		const auto MixWith = [](int32 Light) { return [Light](int32 Cell) { return (Cell + Light) / 2; }; };
		const auto AddRing = [&](int32 Light)
		{
			EachOnCircle(Column, Row, O.Light / 2, [&](int32 At, int32 Reach)
			{
				for (const int32 Each : {Column - Reach, Column + Reach})
				{
					if (IsInside(Each, At))
					{
						uint8& Cell = this->At(Each, At);
						Cell = static_cast<uint8>(std::min(Cell + Light - O.Light, Most));
					}
					if (Reach == 0)
					{
						break;
					}
				}
			});
		};
		if (O.Frozen != 0)
		{
			EachInDisc((X + CellSize / 2) / CellSize, (Y + CellSize / 2) / CellSize, IceRadius, MixWith(IceLight));
			return;
		}
		switch (static_cast<ELight>(O.LightType))
		{
		case ELight::Spot:
			AddPoint(C, O.X, O.Y, 8);
			break;
		case ELight::BrightSpot:
			AddPoint(C, O.X, O.Y, 0x10);
			break;
		case ELight::Glow:
			EachInDisc(Column, Row, O.Light / 2, [&](int32 Cell) { return std::min(Cell + O.Light + 0x10, Day); });
			break;
		case ELight::Flicker:
			EachInDisc(Column, Row, FlickerRadius, [&](int32 Cell)
			{
				const bool bDark = Cell < Day;
				const int32 Now = Cell - 4 + static_cast<int32>(C.Luck.Next() & (bDark ? 0xf : 7));
				return bDark ? (Now > Day ? Day : std::max(Now, P.LightNow)) : Now;
			});
			break;
		case ELight::Disc:
			EachInDisc(Column, Row, O.Light / 2, MixWith(O.Light * 2 + 0x3c));
			break;
		case ELight::Plasma:
			if (O.Light != 0)
			{
				AddPlasma(C, O.X, O.Y, 0x40);
			}
			break;
		case ELight::Ring:
			AddRing(0x28);
			break;
		case ELight::BrightRing:
			AddRing(0x8c);
			break;
		default:
			break;
		}
	}

	void FLightGrid::AddObjects(const FViewContext& C)
	{
		for (int32 Index = 1; Index < C.State.ObjectEnd; ++Index)
		{
			const FObject& O = C.State.Objects[static_cast<std::size_t>(Index)];
			if (O.Behaviour != EBehaviour::None && (O.LightType != 0 || O.Frozen != 0))
			{
				AddObject(C, O);
			}
		}
		AddBeams(C);
	}

	/** The rows that beams light from where they are on. */
	void FLightGrid::AddBeams(const FViewContext& C)
	{
		const FPlayer& P = C.Player();
		for (int32 Index = 1; Index < C.State.ObjectEnd; ++Index)
		{
			const FObject& O = C.State.Objects[static_cast<std::size_t>(Index)];
			if (O.Behaviour != EBehaviour::Lightning)
			{
				continue;
			}
			const int32 Column = (Whole(Wrapped(int64{O.X} - P.CameraX + Margin * CellSize * Pixel)) + CellSize / 2) >> 3;
			const int32 Row = (Whole(Wrapped(int64{O.Y} - P.CameraY + Margin * CellSize * Pixel)) + CellSize / 2) >> 3;
			const int32 From = O.Direction < 0 ? 0 : std::max(Column, 0);
			const int32 End = O.Direction < 0 ? std::min(Column, LastColumn + 1) : LastColumn + 1;
			for (int32 Each = From; Row >= 0 && Row <= LastRow && Each < End; ++Each)
			{
				At(Each, Row) = static_cast<uint8>(O.Light);
			}
		}
	}

	void FLightGrid::AddTrail(const FViewContext& C, const FPlayer& P)
	{
		const int32 Speed = Whole(std::abs(P.SpeedX) + std::abs(P.SpeedY));
		if (Speed == 0)
		{
			return;
		}
		for (int32 Back = 0; Back < P.LightTrail; Back += 2)
		{
			const int32 Place = P.Path[static_cast<std::size_t>(C.State.Steps - P.LightTrail - 2 + Back & (FPlayer::PathLength - 1))];
			AddPoint(C, Wrapped(int64{Place} * Pixel), Place & ~0xffff, std::min(2 * Back, Speed));
		}
	}

	void FLightGrid::AddPlayer(const FViewContext& C, const FPlayer& P)
	{
		constexpr int32 FurthestDown = 0xff;
		constexpr int32 FurthestAside = 0x40;
		constexpr int32 Reach = 0x32;
		const FPlayer& Viewer = C.Player();
		const int32 Light = Viewer.LightNow;
		AddTrail(C, P);
		const int32 Middle = (P.X - Viewer.CameraX) / (CellSize * Pixel) + Margin;
		constexpr int32 CellsAside = FurthestAside / CellSize + 1;
		for (int32 Row = 0; Row <= LastRow; ++Row)
		{
			const int32 Down = Whole((Row - Margin) * CellSize * Pixel - P.Y + Viewer.CameraY);
			if (std::abs(Down) >= FurthestDown)
			{
				continue;
			}
			uint8* const InRow = &At(0, Row);
			for (int32 Column = 0, Count = LastColumn + 1; Column < Count; ++Column)
			{
				InRow[Column] = std::min(InRow[Column], static_cast<uint8>(Most));
			}
			for (int32 Column = std::max(Middle - CellsAside, 0); Column <= std::min(Middle + CellsAside, LastColumn); ++Column)
			{
				const int32 Aside = Whole((Column - Margin) * CellSize * Pixel - P.X + Viewer.CameraX);
				const int32 Away = (Aside * Aside + Down * Down) >> 6;
				if (std::abs(Aside) < FurthestAside && Away < Reach)
				{
					const int32 Cell = InRow[Column];
					const int32 Lit = Cell > Day ? (Cell + Day - Away < Light ? Light : Cell) : std::max(std::min(Cell + Day - Away, std::max(Light, Day)), Light);
					InRow[Column] = static_cast<uint8>(std::min(Lit, Most));
				}
			}
		}
	}

	/** At a level's end the dark spreads from the middle. */
	void FLightGrid::AddClosing(const FPlayer& P, int32 Width, int32 Height)
	{
		constexpr int32 SmallWidth = 320;
		constexpr int64 UsualDiagonal = 640 * 640 + 480 * 480;
		if (P.ViewCloses <= 0)
		{
			return;
		}
		const int32 Steps = P.ViewCloses;
		int64 Reach = 2 * Steps * Steps;
		if (Width <= SmallWidth)
		{
			Reach = Steps < 40 ? Steps * Steps / 2 : Steps * Steps - 800;
		}
		// A view that shows more is dark just as soon.
		Reach = Reach * std::max(int64{Width} * Width + int64{Height} * Height, UsualDiagonal) / UsualDiagonal;
		for (int32 Row = 0; Row <= LastRow; ++Row)
		{
			for (int32 Column = 0; Column <= LastColumn; ++Column)
			{
				const int32 Down = Row - LastRow / 2;
				const int32 Aside = Column - LastColumn / 2;
				if (Aside * Aside + Down * Down < Reach)
				{
					At(Column, Row) = 0;
				}
			}
		}
	}

	void FLightGrid::Step(const FViewContext& C)
	{
		const FPlayer& Viewer = C.Player();
		const int32 Dusk = C.bIsDusk ? 0x10 : 0;
		const auto Light = static_cast<uint8>(std::clamp(Viewer.LightNow - Dusk, 0, Most));
		// Where more than two play, their number is known only when they stand in the level.
		const FBox Seen = C.Seen();
		Fit(Seen.Width, Seen.Height, C.World.PlayerCount > 2 ? Light : First);
		if (C.bIsDusk)
		{
			std::ranges::fill(Cells, Light);
			Show(C.View());
			return;
		}
		GoTowards(Light);
		AddObjects(C);
		for (const FPlayer& P : C.State.Players)
		{
			if (P.bPlays)
			{
				AddPlayer(C, P);
			}
		}
		AddClosing(Viewer, Seen.Width, Seen.Height);
		Blur();
		for (const FPlayer& P : C.State.Players)
		{
			if (P.bPlays && P.ShieldTime > 0 && P.Shield == LaserShield)
			{
				AddPlasma(C, P.X, P.Y, P.ShieldTime);
			}
		}
		Show(C.View());
	}
}
