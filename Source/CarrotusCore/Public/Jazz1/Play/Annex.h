#pragma once

#include "Foundation/Colour.h"
#include "Foundation/Types.h"
#include "Presentation/Frame.h"

#include <span>
#include <vector>

namespace Carrotus
{
	class FImageSheet;
}

namespace Carrotus::Jazz1
{
	class IGuest;
	class IGuestTargets;
	struct FPlayContext;
	struct FPlayState;
	struct FPlayWorld;

	/** A shot of the first game, or what is left of one that goes off, in pixels of the level. */
	struct FAnnexShot
	{
		int32 MiddleX = 0;
		int32 MiddleY = 0;
		int32 SpeedX = 0;
		int32 SpeedY = 0;
		/** How far around it strikes where it goes off; 0 while it flies. */
		int32 Reach = 0;
	};

	/** What one player sees of the level, in its pixels. */
	struct FAnnexView
	{
		int32 Player = 0;
		int32 Left = 0;
		int32 Top = 0;
		int32 Width = 0;
		int32 Height = 0;
	};

	/** Things that are not of this game, but can be struck by its shots. */
	class ITakesShots
	{
	public:
		virtual ~ITakesShots() = default;
		/** A shot of the player whose turn it is strikes what it meets. Whether that is the end of it. */
		virtual bool MeetShot(FPlayContext& C, const FAnnexShot& Shot) = 0;
	};

	/**
	 * What a level has of the second game's things. They live by that game's rules in a world of their own, which lies over the level and is as solid as it. All players are
	 * guests, or the first game's Jazz with a guest beside him who is not seen: in every step they visit that world, and what is done to them there becomes the first game's.
	 */
	class IAnnex : public ITakesShots
	{
	public:
		/** All is where it was when the level began. The guests must have entered the level before. */
		virtual void EnterLevel(const FPlayWorld& World, const FPlayState& State, std::span<IGuest* const> Guests) = 0;
		/** Others go on with the level, who have entered it anew. */
		virtual void SetGuests(std::span<IGuest* const> Guests) = 0;
		/** All there is to it between two steps, which only another of its kind can read; and it goes on from there, unless a version of the port has written it that kept it otherwise. */
		virtual std::vector<uint8> Keep() const = 0;
		virtual void GoOn(std::span<const uint8> Kept) = 0;
		/** Its things move, and the players meet them. */
		virtual void Step(FPlayContext& C) = 0;

		/** All that the guest has fired whose turn it is strikes what it meets. */
		virtual void MeetGuestShots(FPlayContext& C) = 0;
		/** What is fired in it and goes off in it strikes the level's own things too. */
		virtual void Shoot(IGuestTargets& Targets) = 0;
		/** The first game's blast that strikes all there is in sight of the player whose turn it is. */
		virtual void BlowUpAll(FPlayContext& C) = 0;
		/** Whether a bird that was freed in it flies with a player and takes a hit in their place. It is gone then. */
		virtual bool LosesBird(int32 Player) = 0;

		virtual void PutOn(FImageSheet& Sheet) = 0;
		/** The second game's, in the shades of the first, from 0 to 63. */
		virtual const FColourSet& Colours() const = 0;
		/** Its pictures name sets that it numbers as they come: what one of them is, with its own colours as they are seen now. */
		virtual FColourSet Painted(uint8 Set, const FColourSet& Seen) const = 0;
		/** What the latest step shows of it in a view, in pixels of the level. Pictures that are there for a step alone go to the part of the sheet that was set aside. */
		virtual void Show(FImageSheet& Sheet, const FAnnexView& View, std::vector<FFrameItem>& Items) = 0;

		/** Up to 255, as the first game's. */
		virtual void SetVolume(int32 Volume) = 0;
		/** Mixes what is heard of it into sound that is there already. From any thread. */
		virtual void AddSound(std::span<int16> Out) = 0;
	};
}
