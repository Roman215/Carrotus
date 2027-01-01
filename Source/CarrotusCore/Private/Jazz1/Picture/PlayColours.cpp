#include "Jazz1/Picture/PlayColours.h"

#include "Jazz1/Picture/PlayImages.h"
#include "Jazz1/Picture/Shades.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int32 MostShade = 0x3f;
		constexpr std::size_t FirstWet = 0x80;
		constexpr std::size_t SkyBelow = 0x7f;
		constexpr std::size_t FirstTurning = 0x70;
		constexpr uint8 Deep = 0x0b;
		/** A sky begins so many lines above the view, and moves up by a colour as the view goes down by three lines. */
		constexpr int32 SkyAbove = 10;
		constexpr int32 LinesPerColour = 3;

		FColour MakeColour(int32 Red, int32 Green, int32 Blue)
		{
			return {static_cast<uint8>(Red), static_cast<uint8>(Green), static_cast<uint8>(Blue)};
		}

		/** What a colour is under the water of each background. */
		FColour Wet(uint8 Background, const FColour& Dry)
		{
			const int32 Red = Dry[0];
			const int32 Green = Dry[1];
			const int32 Blue = Dry[2];
			switch (Background)
			{
			case 4:
				return MakeColour(Red / 4, Green / 2 + 0x1e, Blue / 2 + 10);
			case 5:
				return MakeColour(0x17 - Red / 4, 0x2b - Green / 2, 0x21 - Blue / 2);
			case 6:
				return MakeColour(Red * 3 / 4 + 0x0f, Green * 2 / 3, Blue * 3 / 4 + 0x0f);
			case 7:
				return MakeColour(std::min(Red + Red / 4, MostShade), std::min(Green + Green / 4, MostShade), Blue / 4);
			default:
				return MakeColour(Red / 2, Green / 2 + 8, Blue - Blue / 4);
			}
		}

		/** Fifteen colours in three rings of their own length, each turned a place further than in the row before. */
		template <typename FRow>
		void MakeTurn(const FColourSet& Colours, std::size_t First, std::size_t Row, FRow& Out)
		{
			for (std::size_t Place = 0; Place < 4; ++Place)
			{
				Out[Place] = Colours[First + ((Row + 4 - Place) & 3)];
			}
			for (std::size_t Place = 0; Place < 8; ++Place)
			{
				Out[4 + Place] = Colours[First + 11 - ((Row + 8 - Place) & 7)];
			}
			for (std::size_t Place = 0; Place < 3; ++Place)
			{
				Out[12 + Place] = Colours[First + 12 + (Row + 3 - Place) % 3];
			}
		}
	}

	void FPlayColours::Set(std::size_t Number, FColour Colour)
	{
		Live[Number] = Colour;
		if (!bFades)
		{
			Screen[Number] = Colour;
		}
	}

	void FPlayColours::MakeWet(uint8 Background)
	{
		for (std::size_t Number = 0; Number < FirstWet; ++Number)
		{
			Base[FirstWet + Number] = Wet(Background, Base[Number]);
		}
	}

	void FPlayColours::SetOthers(const FColourSet& Colours)
	{
		Kind = EKind::Others;
		Base = Colours;
	}

	void FPlayColours::SetInWater(const FLevel& Level, const FColourSet& Colours)
	{
		Kind = EKind::InWater;
		std::ranges::transform(Colours, Base.begin(), [&Level](const FColour& Colour) { return Wet(Level.Background, Colour); });
	}

	void FPlayColours::TakeSky(const FBlocks& Blocks)
	{
		std::copy(Blocks.Sky.begin(), Blocks.Sky.end(), Sky.begin());
		std::copy(Blocks.LowSky.begin(), Blocks.LowSky.end(), Sky.begin() + 256);
		std::copy(Blocks.Sky.begin(), Blocks.Sky.end(), Sky.begin() + 512);
	}

	void FPlayColours::SetSky(const FBlocks& Blocks, int32 Number)
	{
		Kind = EKind::Sky;
		SkySet = Number;
		TakeSky(Blocks);
	}

	void FPlayColours::SetLevel(const FLevel& Level, const FBlocks& Blocks)
	{
		constexpr int32 DryLevel = 0x8a6;
		const uint8 Background = Level.Background;
		Base = Blocks.Colours;
		TakeSky(Blocks);
		SkyEnd = std::max((Level.WaterY > 0x7ff ? DryLevel : Level.WaterY) - PlayHeight, 0);
		if (Level.HasWater())
		{
			// The second and the third palette begin with a colour that is passed over.
			const int32 Place = SkyEnd / 3;
			Base[SkyBelow] = Sky[static_cast<std::size_t>(Place + Place / 256)];
			MakeWet(Background);
			if (Background == Deep)
			{
				Base[0xff] = {0, 0, MostShade};
			}
		}
		for (std::size_t Row = 0; Row < TurnCount; ++Row)
		{
			MakeTurn(Base, FirstTurning, Row, Turns[Row]);
			MakeTurn(Base, FirstTurning + FirstWet, Row, WetTurns[Row]);
		}
	}

	void FPlayColours::Begin(const FLevel& Level, const FPlayState& State, std::optional<FColour> From, const FColourView& View)
	{
		Live = Base;
		if (From)
		{
			Other.fill(*From);
		}
		else
		{
			Other = Live;
		}
		Screen = Other;
		bFades = From.has_value();
		bWasOdd = State.bOddStep;
		WaterBefore = State.WaterY;
		for (int32 Count = State.bOddStep ? TurnsWithView(State.Camera.Y) : 0; Count > 0; --Count)
		{
			Turn(Level, State, View);
		}
		Move(Level, State, View);
	}

	void FPlayColours::EndFade()
	{
		Screen = Live;
		bFades = false;
	}

	/** The sky keeps its place in the level while the view moves over it: each number goes on standing for its line. */
	void FPlayColours::MoveSky(int32 ViewY)
	{
		const int32 Top = std::max(ViewY - SkyAbove, 0);
		for (int32 Number = FirstSkyNumber; Number < FirstSkyNumber + SkyNumberCount; ++Number)
		{
			const int32 Below = (Number - SkyNumber(Top) + SkyNumberCount) % SkyNumberCount;
			Set(static_cast<std::size_t>(Number), Sky[static_cast<std::size_t>(Top / LinesPerColour + Below)]);
		}
	}

	void FPlayColours::FollowSky(const FColourView& View)
	{
		// What the step before had in sight above the view can still be seen on the way from there.
		constexpr int32 NumbersAbove = 32;
		constexpr int32 AllNumbers = SkySets * SkyNumberCount;
		const int32 Most = static_cast<int32>(Sky.size()) - 1;
		const int32 Top = View.Top / LinesPerSkyNumber;
		const int32 Middle = std::max(View.Y - SkyAbove, 0);
		// In the middle the colours the original has there; at the ends of the level the sky ends too, as far as it reaches.
		const int32 TopColour = std::clamp(Middle / LinesPerColour - (Middle / LinesPerSkyNumber - Top), 0, Most - View.Rows / LinesPerSkyNumber);
		const int32 First = Top - NumbersAbove;
		for (int32 Number = 0; Number < SkyNumberCount; ++Number)
		{
			const int32 Beyond = (SkySet * SkyNumberCount + Number - First) % AllNumbers;
			const int32 Colour = TopColour + (Beyond < 0 ? Beyond + AllNumbers : Beyond) - NumbersAbove;
			Set(static_cast<std::size_t>(FirstSkyNumber + Number), Sky[static_cast<std::size_t>(std::clamp(Colour, 0, Most))]);
		}
	}

	void FPlayColours::Darken(int32 Depth)
	{
		constexpr std::size_t FirstKept = 0xf0;
		const bool bIsLevel = Kind == EKind::Level;
		if (Depth < 0)
		{
			return;
		}
		const int32 Light = Depth < 0x1ff ? 0xff - (Depth >> 1) : 0;
		for (std::size_t Number = bIsLevel ? FirstWet : 0; Number < (bIsLevel ? FirstKept : Base.size()); ++Number)
		{
			const FColour& Full = Base[Number];
			Set(Number, MakeColour(Full[0] * Light >> 8, Full[1] * Light >> 8, Full[2] * Light >> 8));
		}
		// The last one is only darkened on the screen. A fade starts from its full shade, or comes back to it.
		if (!bFades && bIsLevel)
		{
			Screen[0xff] = MakeColour(0, 0, Light * MostShade >> 8);
		}
	}

	void FPlayColours::Turn(const FLevel& Level, const FPlayState& State, const FColourView& View)
	{
		if (Kind != EKind::Level)
		{
			return;
		}
		TurnPlace = (TurnPlace + 1) % TurnCount;
		const bool bWaterInSight = Level.HasWater() && State.WaterY <= View.Top + View.Rows;
		for (std::size_t Place = 0; Place < TurnSize; ++Place)
		{
			Set(FirstTurning + Place, Turns[TurnPlace][Place]);
			if (bWaterInSight)
			{
				Set(FirstTurning + FirstWet + Place, WetTurns[TurnPlace][Place]);
			}
		}
	}

	void FPlayColours::Move(const FLevel& Level, const FPlayState& State, const FColourView& View)
	{
		if (Kind == EKind::Sky)
		{
			FollowSky(View);
			return;
		}
		if (Kind == EKind::Others || (Kind == EKind::InWater && Level.Background != Deep))
		{
			return;
		}
		const auto TurnRing = [&](std::size_t First) {
			for (std::size_t Place = 0; Place < 32; ++Place)
			{
				Set(First + Place, Base[First + ((Place + State.Step) & 31)]);
			}
		};
		switch (Level.Background)
		{
		case ManySkies:
			// Only a step whose view was to move up or down brings the sky along.
			if (bFades || State.Camera.MovedY + State.Camera.MoveY != 0)
			{
				MoveSky(View.Y);
			}
			break;
		case 8:
			for (int32 Place = 0; Place < 64; ++Place)
			{
				const int32 Row = (Place / 8 + View.Y / 4) & 7;
				const int32 Column = (Place % 8 + View.X / 4) & 7;
				Set(static_cast<std::size_t>(0x80 + Row * 8 + Column), Base[static_cast<std::size_t>(0x80 + Place)]);
			}
			TurnRing(0xc0);
			break;
		case 9:
			for (int32 Place = 0; Place < 32; ++Place)
			{
				Set(static_cast<std::size_t>(0x80 + ((View.X / 2 + Place + View.Y) & 31)), Base[static_cast<std::size_t>(0x80 + Place)]);
			}
			TurnRing(0xc0);
			TurnRing(0xa0);
			break;
		case 10:
			TurnRing(0xc0);
			TurnRing(0xa0);
			TurnRing(0x80);
			break;
		case Deep:
			Darken(State.Camera.Y - State.WaterY);
			break;
		default:
			break;
		}
	}

	void FPlayColours::Fade(const FFade& Way)
	{
		// The step the fade shows is the one before it counts.
		const int32 Share = 0x100 / Way.Length * (Way.Step - 1) & 0xff;
		const bool bToLevel = Way.To == EFadeTo::Level || Way.To == EFadeTo::LevelFromBlack;
		const FColourSet& From = bToLevel ? Other : Live;
		const FColourSet& To = bToLevel ? Live : Other;
		for (std::size_t Number = 0; Number < Screen.size(); ++Number)
		{
			for (std::size_t Part = 0; Part < 3; ++Part)
			{
				Screen[Number][Part] = MixedShade(From[Number][Part], To[Number][Part], Share);
			}
		}
		if (!Way.bRuns)
		{
			bFades = false;
			Live = To;
		}
	}

	void FPlayColours::StartFade(const FLevel& Level, const FPlayState& State, const FPlayOutput& Output, const FColourView& View)
	{
		bFades = true;
		switch (State.Fade.To)
		{
		case EFadeTo::Black:
			Other.fill({});
			return;
		case EFadeTo::Colour:
			Other.fill(State.Fade.Colour);
			return;
		case EFadeTo::Blast:
			for (std::size_t Number = 0; Number < Other.size(); ++Number)
			{
				const FColour& Now = Live[Number];
				Other[Number] = MakeColour(std::min((Now[0] + 0x0f) * 2, MostShade), Now[1] >> 1, Now[2] >> 1);
			}
			return;
		case EFadeTo::LevelFromBlack:
			Other.fill({});
			break;
		case EFadeTo::Level:
			break;
		}
		// The original moves the colours once more before it brings the level back, while the step before still counts.
		const int32 Turned = Output.bViewPut ? TurnsWithView(State.Camera.Y - State.Camera.MovedY) : 1;
		for (int32 Count = bWasOdd ? Turned : 0; Count > 0; --Count)
		{
			Turn(Level, State, View);
		}
		if (Output.bViewPut && Level.Background == Deep && Kind != EKind::Others)
		{
			Darken(State.Camera.Y - State.Camera.MovedY - WaterBefore);
		}
	}

	void FPlayColours::Step(const FLevel& Level, const FPlayState& State, const FPlayOutput& Output, const FColourView& View)
	{
		const FFade& Way = State.Fade;
		// A level's own first fade has been started by Begin.
		if (Way.bRuns && Way.Step == 1 && (State.Step != 1 || Output.bViewPut))
		{
			StartFade(Level, State, Output, View);
		}
		Move(Level, State, View);
		if (State.bOddStep)
		{
			Turn(Level, State, View);
		}
		if (bFades)
		{
			Fade(Way);
		}
		bWasOdd = State.bOddStep;
		WaterBefore = State.WaterY;
	}

	void FPlayColours::StepLastFade(const FFade& Way)
	{
		if (bFades)
		{
			Fade(Way);
		}
	}

	FColourSet FPlayColours::Shown() const
	{
		return InFullShades(Screen);
	}
}
