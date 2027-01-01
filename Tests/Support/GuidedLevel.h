#pragma once

#include "Jazz2/Play/WhatIsLeft.h"
#include "Support/Jazz2Game.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <numbers>
#include <vector>

/** A level of the second game that shows what is left in it. */
namespace Carrotus::Tests::Guided
{
	using namespace Jazz2;

	using EKind = FThingLeft::EKind;

	inline constexpr int32 PixelUnits = 0x10000;
	/** What is painted beside the things of a level is told by the uppermost bits of its key. */
	inline constexpr uint32 KindOfKey = 0xf0000000;

	inline std::ptrdiff_t CountOf(const std::vector<FThingLeft>& Left, EKind Kind) { return std::ranges::count(Left, Kind, &FThingLeft::Kind); }

	/** In a level that has nothing else, these stand side by side. */
	inline std::function<void(FLevelFile&)> WithOnly(std::vector<uint32> Things, int32 Begins)
	{
		return [Things = std::move(Things), Begins](FLevelFile& File) {
			constexpr uint32 Start = 0x1d;
			std::ranges::replace_if(File.Events, [](uint32 Word) { return (Word & EventWord::NumberMask) != Start; }, 0u);
			std::ranges::copy(Things, File.Events.begin() + 2 * File.Layers[PlayLayer].Width + Begins);
		};
	}

	/** Everything that was found has been had. */
	inline void TakeAll(FPlayState& State, const std::vector<FThingLeft>& Left)
	{
		for (const FThingLeft& Thing : Left)
		{
			if (Thing.From >= 0)
			{
				State.Events[static_cast<std::size_t>(Thing.From)] |= EventWord::Awake;
			}
			if (Thing.Object != 0)
			{
				State.Objects[static_cast<std::size_t>(Thing.Object)] = {};
			}
		}
	}

	struct FWay
	{
		double X;
		double Y;

		double Length() const { return std::hypot(X, Y); }
		/** How far it is to turn from one way to the other. */
		double AngleTo(const FWay& Other) const { return std::abs(std::remainder(std::atan2(Y, X) - std::atan2(Other.Y, Other.X), 2.0 * std::numbers::pi)); }
	};

	/** The first level, played alone with what is left in it shown. */
	struct FGuidedLevel
	{
		explicit FGuidedLevel(const std::function<void(FLevelFile&)>& Change = {})
			: World(LoadLevel(Game, "castle1", EGameMode::Single, 1, 1, Change)), Level(World), Picture(World, ReadArt(Game))
		{
			BeginLevel(World, *State, std::array{FEntrant{}});
			Picture.ShowWhatIsLeft(FGuideWishes::Everything());
		}

		void Step(const FPlayerInput& Input = {}, int32 Count = 1)
		{
			for (; Count > 0; --Count)
			{
				StepGame(World, *State, Output, std::span(&Input, 1));
				Picture.Step(*State, Output);
			}
		}

		std::vector<FThingLeft> Left(const FGuideWishes& Wishes = FGuideWishes::Everything())
		{
			std::vector<FThingLeft> Found;
			Level.Find(*State, Wishes, Found);
			return Found;
		}

		std::vector<FFrameItem> Painted(uint32 Kind) const
		{
			std::vector<FFrameItem> Found;
			std::ranges::copy_if(Picture.Latest().Items, std::back_inserter(Found), [Kind](const FFrameItem& Item) { return (Item.Key & KindOfKey) == Kind; });
			return Found;
		}

		/** The way there from the player's middle, in pixels. */
		FWay WayTo(double X, double Y) const
		{
			const FPlayer& P = State->Players[0];
			return {X - static_cast<double>(P.X) / PixelUnits, Y - static_cast<double>(P.Y) / PixelUnits - 4.0};
		}
		FWay WayTo(const FThingLeft& Thing) const
		{
			const FWay First = WayTo(Thing.Place.X, Thing.Place.Y);
			return {std::max(First.X, std::min(First.X + Thing.Place.Width, 0.0)), std::max(First.Y, std::min(First.Y + Thing.Place.Height, 0.0))};
		}
		FWay WayTo(const FFrameItem& Arrow) const { return WayTo(static_cast<double>(Arrow.X) / PixelUnits, static_cast<double>(Arrow.Y) / PixelUnits); }

		FJazz2Game Game = OpenJazz2(EEdition::Jazz2);
		FPlayWorld World;
		FWhatIsLeft Level;
		std::unique_ptr<FPlayState> State = std::make_unique<FPlayState>();
		FPlayOutput Output;
		FPlayPicture Picture;
	};
}
