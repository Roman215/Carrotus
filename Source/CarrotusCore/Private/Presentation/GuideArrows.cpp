#include "Presentation/GuideArrows.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Carrotus
{
	namespace
	{
		constexpr float FullTurn = 2.0f * std::numbers::pi_v<float>;

		/** What an arrow is painted with: a dark line around it, and shades of metal from dark to light. The rest is clear. */
		namespace GuideInk
		{
			constexpr uint8 Line = 1;
			constexpr uint8 FirstShade = 2;
			constexpr uint8 LastShade = 7;
			constexpr uint8 All = 0x0f;
		}

		struct FSign
		{
			int32 Width = 0;
			int32 Height = 0;
			std::vector<uint8> Pixels;
		};

		/** The light comes from the upper left. */
		uint8 ShadeFacing(float X, float Y)
		{
			constexpr float LightX = -0.6f;
			constexpr float LightY = -0.8f;
			constexpr float Middle = (GuideInk::FirstShade + GuideInk::LastShade) / 2.0f;
			constexpr float Half = (GuideInk::LastShade - GuideInk::FirstShade) / 2.0f;
			return static_cast<uint8>(std::lround(Middle + Half * (X * LightX + Y * LightY)));
		}

		/** A dark line around all that is painted, outside of it. */
		void Outline(FSign& Sign)
		{
			const std::vector<uint8> Bare = Sign.Pixels;
			const auto IsPainted = [&](int32 X, int32 Y) { return X >= 0 && X < Sign.Width && Y >= 0 && Y < Sign.Height && Bare[static_cast<std::size_t>(Y * Sign.Width + X)] != 0; };
			for (int32 Y = 0; Y < Sign.Height; ++Y)
			{
				for (int32 X = 0; X < Sign.Width; ++X)
				{
					if (!IsPainted(X, Y) && (IsPainted(X - 1, Y) || IsPainted(X + 1, Y) || IsPainted(X, Y - 1) || IsPainted(X, Y + 1)))
					{
						Sign.Pixels[static_cast<std::size_t>(Y * Sign.Width + X)] = GuideInk::Line;
					}
				}
			}
		}

		/** Paint says the number of a pixel by the way from the sign's middle to its own. */
		template <typename TPaint>
		FSign Make(int32 Width, int32 Height, TPaint Paint)
		{
			FSign Sign{Width, Height, {}};
			for (int32 Place = 0; Place < Width * Height; ++Place)
			{
				Sign.Pixels.push_back(Paint(static_cast<float>(Place % Width) - static_cast<float>(Width - 1) / 2.0f, static_cast<float>(Place / Width) - static_cast<float>(Height - 1) / 2.0f));
			}
			Outline(Sign);
			return Sign;
		}

		FSign PaintArrow(int32 Size, float Angle)
		{
			const float Scale = static_cast<float>(Size) / 21.0f;
			const float TipAt = 8.0f * Scale;
			constexpr float HeadFrom = 0.0f;
			constexpr float HeadSlope = 0.8f;
			const float ShaftFrom = -7.0f * Scale;
			const float HalfOfShaft = 2.2f * Scale;
			const float WayX = std::cos(Angle);
			const float WayY = std::sin(Angle);
			return Make(Size, Size, [=](float X, float Y) -> uint8 {
				const float Along = X * WayX + Y * WayY;
				const float Across = Y * WayX - X * WayY;
				const float Half = Along >= HeadFrom ? (TipAt - Along) * HeadSlope : Along >= ShaftFrom ? HalfOfShaft : -1.0f;
				if (std::abs(Across) > Half)
				{
					return 0;
				}
				// Two faces that meet in an edge along the way.
				const float Side = Across < 0.0f ? -1.0f : 1.0f;
				return ShadeFacing(-WayY * Side, WayX * Side);
			});
		}

		/** An angle a step later, on its way to another. */
		float Turned(float Angle, const FGuideWay& Way)
		{
			// Right at the thing there is no way to show.
			constexpr int32 Near = 8;
			constexpr float MostOfStep = 0.2f;
			if (Way.Length() < Near)
			{
				return Angle;
			}
			// It goes around the shorter way.
			const float Left = std::remainder(Way.Angle() - Angle, FullTurn);
			return std::remainder(Angle + std::clamp(Left, -MostOfStep, MostOfStep), FullTurn);
		}
	}

	int32 FGuideWay::Length() const { return static_cast<int32>(std::lround(std::hypot(static_cast<double>(X), static_cast<double>(Y)))); }

	float FGuideWay::Angle() const { return std::atan2(static_cast<float>(Y), static_cast<float>(X)); }

	FGuideArrows::FGuideArrows(FImageSheet& Sheet, int32 InSize) : Size(InSize)
	{
		for (std::size_t Way = 0; Way < WayCount; ++Way)
		{
			const FSign Arrow = PaintArrow(Size, static_cast<float>(Way) * FullTurn / static_cast<float>(WayCount));
			Images[Way] = Sheet.Add(Arrow.Width, Arrow.Height, Arrow.Pixels);
		}
	}

	FColourSet FGuideArrows::Colours(int32 Brightest)
	{
		/** The colours are mixed in the first game's own steps of light. */
		constexpr int32 Steps = 63;
		FColourSet Made{};
		const auto Mix = [Brightest](int32 Dark, int32 Light, int32 Shade) {
			constexpr int32 Last = GuideInk::LastShade - GuideInk::FirstShade;
			return static_cast<uint8>((Dark + (Light - Dark) * Shade / Last) * Brightest / Steps);
		};
		const auto Paint = [&](EGuided Guided, const FColour& Dark, const FColour& Light) {
			constexpr FColour Line{3, 2, 5};
			const auto First = static_cast<std::size_t>(Guided);
			for (std::size_t Part = 0; Part < Dark.size(); ++Part)
			{
				Made[First + GuideInk::Line][Part] = Mix(Line[Part], Line[Part], 0);
				for (int32 Shade = 0; Shade <= GuideInk::LastShade - GuideInk::FirstShade; ++Shade)
				{
					Made[First + GuideInk::FirstShade + static_cast<std::size_t>(Shade)][Part] = Mix(Dark[Part], Light[Part], Shade);
				}
			}
		};
		Paint(EGuided::Item, {42, 22, 0}, {63, 58, 14});
		Paint(EGuided::Enemy, {32, 0, 2}, {63, 22, 14});
		Paint(EGuided::Exit, {0, 26, 6}, {26, 63, 18});
		// The first game's levels have the colours of the water there, in which it is all the same.
		std::copy_n(Made.begin(), Made.size() / 2, Made.begin() + static_cast<std::ptrdiff_t>(Made.size() / 2));
		return Made;
	}

	void FGuideArrows::Turn(std::vector<float>& Angles, std::span<const FGuideWay> Ways)
	{
		const std::size_t Shown = Angles.size();
		Angles.resize(Ways.size(), Shown != 0 ? Angles.front() : 0.0f);
		for (std::size_t Index = 0; Index < Ways.size(); ++Index)
		{
			Angles[Index] = Shown != 0 ? Turned(Angles[Index], Ways[Index]) : Ways[Index].Angle();
		}
	}

	void FGuideArrows::Add(FFrame& Frame, const FArrow& Arrow) const
	{
		constexpr int32 Close = 20;
		constexpr uint8 Half = FInk::AllQuarters / 2;
		constexpr auto Count = static_cast<int32>(WayCount);
		const auto Way = static_cast<int32>(std::lround(Arrow.Angle * static_cast<float>(Count) / FullTurn));
		const auto Radius = static_cast<float>(Arrow.Radius * Frame.PartsOfPixel);
		FFrameItem& Item = Frame.Items.emplace_back();
		Item.Layer = Arrow.Layer;
		Item.Key = Arrow.Key;
		Item.X = Arrow.X + static_cast<int32>(std::lround(std::cos(Arrow.Angle) * Radius));
		Item.Y = Arrow.Y + static_cast<int32>(std::lround(std::sin(Arrow.Angle) * Radius));
		Item.Image = Images[static_cast<std::size_t>((Way + Count) % Count)];
		Item.OffsetX = -Size / 2;
		Item.OffsetY = -Size / 2;
		Item.Ink = {0, 0, GuideInk::All, static_cast<uint8>(Arrow.Guided), Arrow.Colours};
		if (Arrow.Away < Arrow.Radius + Close)
		{
			Item.Ink.Own = Half;
			Item.Ink.Below = Half;
		}
	}
}
