#include "Jazz1/Picture/Guide.h"

#include "Jazz1/Picture/PictureContext.h"
#include "Jazz1/Play/Guest.h"
#include "Jazz1/Play/Objects.h"
#include "Jazz1/Play/PlayContext.h"

#include <algorithm>
#include <iterator>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint32 KeyOfArrows = IGuest::LastKey + 1;

		/** What the arrows go around: the middle of who the view follows, and what circles there. */
		struct FMiddle
		{
			int32 X;
			int32 Y;
			int32 Radius;
		};

		FMiddle MiddleOf(const FPictureContext& C)
		{
			constexpr int32 HalfOfPlayer = 16;
			constexpr int32 AroundJazz = 32;
			constexpr int32 AroundGuest = 44;
			const FPlayer& Player = C.State.Player;
			const auto Turn = static_cast<std::size_t>(C.State.Turn);
			const bool bGuest = Turn < C.Guests.size() && LooksLikeGuest(C.World, Player, C.Guests[Turn]);
			return {Player.X + HalfOfPlayer, Player.Y + HalfOfPlayer - (bGuest ? GuestHeight::MiddleAbove : 0), bGuest ? AroundGuest : AroundJazz};
		}

		/** From there to the middle of a thing. */
		FGuideWay WayTo(const FPictureContext& C, const FThingLeft& Thing)
		{
			const FMiddle Middle = MiddleOf(C);
			return {Thing.Box.X + Thing.Box.Width / 2 - Middle.X, Thing.Box.Y + Thing.Box.Height / 2 - Middle.Y};
		}

		EGuided GuidedBy(FThingLeft::EKind Kind)
		{
			switch (Kind)
			{
			case FThingLeft::EKind::Item:
				return EGuided::Item;
			case FThingLeft::EKind::Exit:
				return EGuided::Exit;
			default:
				return EGuided::Enemy;
			}
		}

		bool IsWithin(const FBox& Box, int32 X, int32 Y)
		{
			return X >= Box.X && Y >= Box.Y && X < Box.X + Box.Width && Y < Box.Y + Box.Height;
		}
	}

	const FColourSet& FGuide::Colours()
	{
		constexpr int32 Brightest = 63;
		static const FColourSet All = FGuideArrows::Colours(Brightest);
		return All;
	}

	void FGuide::Show(const FPictureContext& C, const FGuideWishes& Wishes, FGuidedTo& To) const
	{
		const FPlayer& Player = C.State.Player;
		if (C.State.End.Phase != EEndPhase::None || C.State.LeaveTime != 0 || Player.bOut || Player.Dying != 0)
		{
			return;
		}
		if (const FThingLeft* const Thing = Choose(C, Wishes, To); Thing != nullptr)
		{
			Point(C, {Thing, 1}, To);
			return;
		}
		if (Wishes.bWaysOut)
		{
			FindWaysOut(C.World, C.State, To.Left);
			Point(C, To.Left, To);
		}
	}

	void FGuide::Point(const FPictureContext& C, std::span<const FThingLeft> Things, FGuidedTo& To) const
	{
		To.Ways.clear();
		std::ranges::transform(Things, std::back_inserter(To.Ways), [&C](const FThingLeft& Thing) { return WayTo(C, Thing); });
		FGuideArrows::Turn(To.Angles, To.Ways);
		const FMiddle Middle = MiddleOf(C);
		for (std::size_t Index = 0; Index < Things.size(); ++Index)
		{
			Arrows.Add(C.Frame, {.Layer = PlayLayer::InLevel, .Colours = ColoursOfGuide, .Key = KeyOfArrows + static_cast<uint32>(Index), .Guided = GuidedBy(Things[Index].Kind),
				.X = Middle.X, .Y = Middle.Y, .Radius = Middle.Radius, .Angle = To.Angles[Index], .Away = To.Ways[Index].Length()});
		}
	}

	const FThingLeft* FGuide::Choose(const FPictureContext& C, const FGuideWishes& Wishes, FGuidedTo& To) const
	{
		// It stays with one thing until another is clearly nearer.
		constexpr int32 ClearlyNearer = 24;
		// Something that went to sleep far from its tile is not back while that is in sight.
		constexpr int32 LastOfAll = LevelColumns * FBlocks::Size * 2;
		const FBox View{C.ViewLeft(), C.ViewTop(), C.World.ViewWidth, C.RowsInSight()};
		FindThingsLeft(C.World, C.State, Wishes, To.Left);
		const FThingLeft* Nearest = nullptr;
		int32 Least = 0;
		for (const FThingLeft& Thing : To.Left)
		{
			const bool bIsAway = !Thing.bIsAwake && IsWithin(View, Thing.Box.X + Thing.Box.Width / 2, Thing.Box.Y + Thing.Box.Height / 2);
			const int32 Way = WayTo(C, Thing).Length() - (Thing.Tile == To.Tile ? ClearlyNearer : 0) + (bIsAway ? LastOfAll : 0);
			if (Nearest == nullptr || Way < Least)
			{
				Nearest = &Thing;
				Least = Way;
			}
		}
		To.Tile = Nearest != nullptr ? Nearest->Tile : FGuidedTo::Nowhere;
		return Nearest;
	}
}
