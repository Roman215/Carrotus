#include "BallScene.h"

#include "Jazz2/Formats/ByteReader.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr float Pi = std::numbers::pi_v<float>;
		constexpr int32 UsualHeight = 480;

		constexpr int32 RampCount = 0x20;

		/** From 0 to 1 while Way does, slowly at both ends. */
		float Ease(float Way)
		{
			return (1.0f - std::cos(std::clamp(Way, 0.0f, 1.0f) * Pi)) * 0.5f;
		}

		float Chance(FRandomNumbers& Luck)
		{
			return static_cast<float>(Luck.Next() >> 9) / 0x800000;
		}

		/** From a dark brown over a colour to white. */
		void AddRamp(FColourSet& Colours, std::size_t First, const FColour& Over)
		{
			constexpr FColour Darkest{82, 12, 22};
			constexpr int32 Bright = 20;
			for (std::size_t Part = 0; Part < Darkest.size(); ++Part)
			{
				int32 Step = Over[Part] - Darkest[Part];
				int32 Now = Darkest[Part] * Bright;
				for (int32 Index = 0; Index < RampCount; ++Index)
				{
					Colours[First + static_cast<std::size_t>(Index)][Part] = static_cast<uint8>(std::min(Now / Bright, 0xff));
					Now += Step;
					Step = Index == Bright - 1 ? (0xff * Bright - Now) / (RampCount - 1 - Bright) : Step;
				}
			}
		}

		FColourSet MakeColours()
		{
			constexpr FColour Black{0, 0, 0};
			constexpr FColour Orange{0xef, 0x9e, 0};
			constexpr FColour White{0xff, 0xff, 0xff};
			constexpr int32 DarkestGrey = 0x20;
			FColourSet Colours{};
			for (int32 Index = 0; Index < BallColours::SkyCount; ++Index)
			{
				Colours[static_cast<std::size_t>(BallColours::Sky + Index)] = {0, 0, static_cast<uint8>(Index * 0xff / (BallColours::SkyCount - 1))};
			}
			AddRamp(Colours, 0x60, Black);
			AddRamp(Colours, 0x80, Orange);
			AddRamp(Colours, 0xa0, White);
			for (int32 Index = 0; Index < RampCount; ++Index)
			{
				const uint8 Grey = static_cast<uint8>(DarkestGrey + Index * (0xff - DarkestGrey) / (RampCount - 1));
				Colours[static_cast<std::size_t>(BallColours::Greys + Index)] = {Grey, Grey, Grey};
			}
			return Colours;
		}
	}

	FBallScene::FBallScene(FBallPictures InPictures, const std::array<FLogoKey, 5>& InKeys) : Pictures(std::move(InPictures)), Keys(InKeys), Unmixed(MakeColours()) {}

	TResult<FBallScene> FBallScene::Read(const FDataLibrary& Data, const FProgramTables& Tables)
	{
		constexpr std::size_t BallSize = 40;
		constexpr std::size_t HomePlace = 36;
		constexpr float HomesPerUnit = 32.0f;
		TResult<std::vector<uint8>> Shapes = Data.Read("Balls.Dump");
		if (!Shapes)
		{
			return Shapes.Error();
		}
		const TResult<std::vector<uint8>> Homes = Data.Read("ogLogo.Balls");
		if (!Homes)
		{
			return Homes.Error();
		}
		FBallScene Scene(FBallPictures(std::move(Shapes.Value())), Tables.LogoKeys);
		if (!Scene.Pictures.IsWhole())
		{
			return MakeError("the balls of the makers' logo are not as they should be");
		}
		for (std::size_t Place = 0; Place + BallSize <= Homes.Value().size(); Place += BallSize)
		{
			FByteReader Reader(Homes.Value(), Place);
			FBall& Ball = Scene.Balls.emplace_back();
			Ball.Colours = Reader.U8();
			Ball.Size = Reader.U8();
			Reader.Skip(HomePlace - 2);
			Ball.HomeX = static_cast<float>(Reader.S16()) / HomesPerUnit;
			Ball.HomeY = static_cast<float>(Reader.S16()) / HomesPerUnit;
		}
		return Scene;
	}

	const FScreenPicture& FBallScene::Show(int32 Time, int32 Width, int32 Height, FRandomNumbers& Luck)
	{
		constexpr float UsualZoom = 250.0f;
		const int32 Passed = std::max(Time - Now, 0);
		Now += Passed;
		Zoom = UsualZoom * static_cast<float>(Height) / UsualHeight;
		Picture.Width = Width;
		Picture.Height = Height;
		Picture.Pixels.resize(static_cast<std::size_t>(Width) * static_cast<std::size_t>(Height));
		PlaceCamera();
		Throw(Luck);
		See();
		DrawShadows();
		Move(Passed);
		DrawFloor();
		DrawBalls();
		MixColours();
		return Picture;
	}

	void FBallScene::PlaceCamera()
	{
		constexpr float NearlyThere = 0.99f;
		const auto Next = std::ranges::find_if(Keys.begin() + 1, Keys.end(), [this](const FLogoKey& Key) { return Now < Key.Time; });
		const FLogoKey& To = Next != Keys.end() ? *Next : Keys.back();
		const FLogoKey& From = *(&To - 1);
		WayToKey = Next != Keys.end() ? 1.0f - static_cast<float>(To.Time - Now) / static_cast<float>(To.Time - From.Time) : NearlyThere;
		bMayWhirl = To.bWhirls;
		const float Way = Ease(WayToKey);
		const auto Glide = [Way](const FPlace& A, const FPlace& B)
		{
			return FPlace{(B[0] - A[0]) * Way + A[0], (B[1] - A[1]) * Way + A[1], (B[2] - A[2]) * Way + A[2]};
		};
		Eye = Glide(From.Eye, To.Eye);
		Light = Glide(From.Light, To.Light);
		const FPlace Turn = Glide(From.Turn, To.Turn);
		Axes = {FPlace{1.0f, 0.0f, 0.0f}, FPlace{0.0f, 1.0f, 0.0f}, FPlace{0.0f, 0.0f, 1.0f}};
		for (std::size_t About = 0; About < Turn.size(); ++About)
		{
			const std::size_t First = (About + 1) % Turn.size();
			const std::size_t Second = (About + 2) % Turn.size();
			const float Sine = std::sin(Turn[About] * Pi / 180.0f);
			const float Cosine = std::cos(Turn[About] * Pi / 180.0f);
			for (FPlace& Axis : Axes)
			{
				const float Before = Axis[First];
				Axis[First] = Before * Cosine - Axis[Second] * Sine;
				Axis[Second] = Before * Sine + Axis[Second] * Cosine;
			}
		}
	}

	FBallScene::FSeenPoint FBallScene::See(const FPlace& Point) const
	{
		const auto Along = [&](std::size_t Axis) { return Axes[Axis][0] * Point[0] + Axes[Axis][1] * Point[1] + Axes[Axis][2] * Point[2] - Eye[Axis]; };
		const float Nearness = 1.0f / Along(2);
		return {Zoom * Nearness * Along(0) + static_cast<float>(Picture.Width) * 0.5f, static_cast<float>(Picture.Height) * 0.5f - Zoom * Nearness * Along(1), Nearness};
	}

	/** Each corner of the floor throws every fourth ball, all of them on the first half of the way. */
	void FBallScene::Throw(FRandomNumbers& Luck)
	{
		constexpr float QuarterTurn = 0.785398163f;
		constexpr float Fan = 0.8f;
		constexpr uint32 BallsInFan = 32;
		if (Thrown < Balls.size())
		{
			const auto Until = std::min(static_cast<std::size_t>(static_cast<float>(Balls.size()) * WayToKey * 2.0f), Balls.size());
			for (; Thrown < Until; ++Thrown)
			{
				FBall& Ball = Balls[Thrown];
				const float SideX = (Thrown & 1) != 0 ? -1.0f : 1.0f;
				const float SideY = (Thrown & 2) != 0 ? -1.0f : 1.0f;
				const float InFan = (static_cast<float>(Thrown % BallsInFan) + Chance(Luck)) / (BallsInFan - 1);
				const float Angle = InFan * Fan + QuarterTurn - Fan / 2;
				const float Pace = (Chance(Luck) + 0.5f) * 4.0f;
				Ball.At = {SideX * FloorReach, SideY * FloorReach, FloorDepth - static_cast<float>(Ball.Size * 2)};
				Ball.Speed = {-SideX * std::sin(Angle) * Pace, -SideY * std::cos(Angle) * Pace, -3.0f * Pace};
			}
		}
		if (bMayWhirl && !bWhirls)
		{
			constexpr float LowestAbove = 60.0f;
			constexpr float Heights = 600.0f;
			constexpr float LeastRadius = 250.0f;
			constexpr float Radii = 50.0f;
			for (FBall& Ball : Balls)
			{
				Ball.Turned = (Luck.Next() & 0x7fff) << 8;
				Ball.WhirlHeight = Chance(Luck) * -Heights - LowestAbove;
				Ball.WhirlRadius = Chance(Luck) * Radii + LeastRadius;
			}
			bWhirls = true;
		}
	}

	void FBallScene::See()
	{
		constexpr float LargestSide = 60.0f;
		constexpr float DepthsPerUnit = 4.0f;
		constexpr float NoDepth = 32768.0f;
		const float Largest = LargestSide * static_cast<float>(Picture.Height) / UsualHeight;
		Seen.resize(Thrown);
		for (std::size_t Index = 0; Index < Thrown; ++Index)
		{
			const FBall& Ball = Balls[Index];
			const FSeenPoint Point = See(Ball.At);
			const float Side = Zoom * Point.Nearness * Ball.Size;
			Seen[Index] = {static_cast<int32>(Point.X - Side * 0.5f), static_cast<int32>(Point.Y - Side * 0.5f), static_cast<int32>(std::clamp(Side, 0.0f, Largest)),
				static_cast<uint16>(static_cast<int32>(DepthsPerUnit / Point.Nearness + NoDepth))};
		}
	}

	void FBallScene::Move(int32 Steps)
	{
		constexpr int32 GoesHomeFrom = 700;
		constexpr float GoesHomeFor = 475.0f;
		constexpr float HomeAbove = -40.0f;
		constexpr float Weight = 0.3f;
		constexpr float KeptByFloor = 0.7f;
		constexpr std::size_t Places = 32;
		/** How much of its speed a ball keeps, and how fast it is drawn to where it should be. */
		float Kept = 1.0f;
		float Drawn = 0.0f;
		float WhirlWidth = 0.0f;
		if (bWhirls)
		{
			constexpr float FullPace = 64.0f;
			constexpr float EndsAt = 0.18f;
			const float Pace = std::min(WhirlPace / FullPace, 1.0f);
			WhirlWidth = Ease(80000.0f / (WhirlPace * WhirlPace * WhirlPace * WhirlPace * WhirlPace));
			const float Keeps = Ease(1.2f - std::sqrt(WhirlPace) * 0.125f);
			Kept = Keeps * Keeps;
			Drawn = (1.0f - Kept) * Pace * Pace * 2.0f;
			if (Pace > EndsAt)
			{
				bWhirls = false;
				for (FBall& Ball : Balls)
				{
					Ball.Speed[0] *= 0.5f;
					Ball.Speed[1] *= 0.5f;
				}
			}
		}
		const bool bGoesHome = Now > GoesHomeFrom;
		if (bGoesHome)
		{
			const float Keeps = 1.0f - Ease(static_cast<float>(Now - GoesHomeFrom) / GoesHomeFor) * 0.2f;
			Kept = Keeps * Keeps;
			Drawn = (1.0f - Kept) / 32.0f;
		}
		const auto DrawTo = [&](FBall& Ball, const FPlace& To)
		{
			for (std::size_t Axis = 0; Axis < To.size(); ++Axis)
			{
				Ball.Speed[Axis] = Kept * Ball.Speed[Axis] + (To[Axis] - Ball.At[Axis]) * Drawn;
			}
		};
		for (std::size_t Index = 0; Index < Thrown; ++Index)
		{
			FBall& Ball = Balls[Index];
			for (int32 Step = 0; Step < Steps; ++Step)
			{
				Ball.Speed[2] += Weight;
				for (std::size_t Axis = 0; Axis < Ball.At.size(); ++Axis)
				{
					Ball.At[Axis] += Ball.Speed[Axis];
				}
				if (Ball.At[2] + static_cast<float>(Ball.Size) * 0.5f >= FloorDepth)
				{
					Ball.Speed = {Ball.Speed[0] * KeptByFloor, Ball.Speed[1] * KeptByFloor, Ball.Speed[2] * -KeptByFloor};
					Ball.At[2] = FloorDepth - (static_cast<float>(Ball.Size) + Ball.At[2] - FloorDepth);
				}
				if (bWhirls)
				{
					const auto Around = [&](std::size_t Ahead)
					{
						const std::size_t Place = ((Ball.Turned + static_cast<uint32>(WhirlAngle)) >> 16) + Ahead;
						return WhirlWidth * Ball.WhirlRadius * std::sin(static_cast<float>(Place % Places) * 2.0f * Pi / Places);
					};
					DrawTo(Ball, {Around(0), Around(Places / 4), Ball.WhirlHeight / WhirlWidth + FloorDepth});
				}
				else if (bGoesHome)
				{
					DrawTo(Ball, {Ball.HomeX, Ball.HomeY, HomeAbove});
				}
			}
		}
		for (int32 Step = 0; Step < Steps; ++Step)
		{
			constexpr float AnglePerPace = 5347.73779296875f;
			constexpr float Faster = 1.0042044f;
			WhirlAngle += static_cast<int32>(WhirlPace * AnglePerPace);
			WhirlPace *= Faster;
		}
	}

	void FBallScene::DrawBalls()
	{
		constexpr int32 Lights = FBallPictures::LightCount;
		constexpr uint16 Nothing = 0xffff;
		Depths.assign(Picture.Pixels.size(), Nothing);
		// Of two pixels that are equally far away, that of the ball further up and then of the later one is seen.
		Order.resize(Thrown);
		std::ranges::generate(Order, [Next = Thrown]() mutable { return --Next; });
		std::ranges::stable_sort(Order, {}, [this](std::size_t Index) { return std::max(Seen[Index].Top, 0); });
		const int32 LightAt = static_cast<int32>(See(Light).X);
		const int32 Reach = Picture.Height * 4 / 3;
		for (const std::size_t Index : Order)
		{
			const FSeenBall& Ball = Seen[Index];
			const bool bIsSeen = Ball.Side > 0 && Ball.Left < Picture.Width && Ball.Top < Picture.Height && Ball.Left + Ball.Side > 0 && Ball.Top + Ball.Side > 0;
			if (bIsSeen)
			{
				DrawBall(Balls[Index], Ball, std::min(std::clamp(Ball.Left - LightAt + Reach, 0, 2 * Reach) / (2 * Reach / Lights), Lights - 1));
			}
		}
	}

	void FBallScene::DrawBall(const FBall& Ball, const FSeenBall& Shown, int32 LitFrom)
	{
		const std::span<const uint8> Rows = Pictures.Rows(Shown.Side);
		const uint8* Relief = Pictures.Relief(Shown.Side).data();
		const uint8* Shade = Pictures.Shades(Shown.Side, LitFrom).data();
		for (int32 Row = 0; Row < Shown.Side; ++Row)
		{
			const int32 X = Shown.Left + Rows[static_cast<std::size_t>(Row * 2)];
			const int32 Y = Shown.Top + Row;
			const int32 Count = Rows[static_cast<std::size_t>(Row * 2 + 1)];
			for (int32 Index = std::max(-X, 0); Y >= 0 && Y < Picture.Height && Index < std::min(Count, Picture.Width - X); ++Index)
			{
				const std::size_t Place = static_cast<std::size_t>(Y) * static_cast<std::size_t>(Picture.Width) + static_cast<std::size_t>(X + Index);
				const int32 Depth = Shown.Depth - Relief[Index];
				if (Depth < Depths[Place])
				{
					Depths[Place] = static_cast<uint16>(Depth);
					Picture.Pixels[Place] = static_cast<uint8>(Shade[Index] + Ball.Colours);
				}
			}
			Relief += Count;
			Shade += Count;
		}
	}

	void FBallScene::MixColours()
	{
		constexpr int32 WhiteAfter = 50;
		constexpr int32 Whole = 0xffff;
		const int32 White = std::clamp((Now - WhiteFrom) * Whole / WhiteAfter, 0, Whole);
		Picture.Colours = Unmixed;
		for (FColour& Colour : Picture.Colours)
		{
			for (uint8& Part : Colour)
			{
				Part = static_cast<uint8>(((0xff - Part) * White >> 16) + Part);
			}
		}
	}
}
