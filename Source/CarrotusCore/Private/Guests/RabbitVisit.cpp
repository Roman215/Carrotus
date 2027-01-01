#include "RabbitGuest.h"

#include "Jazz2/Play/Players.h"
#include "RabbitState.h"

#include <algorithm>
#include <cstdlib>
#include <utility>

// What the things of the second game that a level has do to a guest.
namespace Carrotus::Guests
{
	using Jazz2::Pixel;

	namespace
	{
		/** So long ago that the same pole can be caught again. */
		constexpr int32 LeftPoles = -0x23;
		/** Nobody walks faster by the first game's rules: who does was thrown along by something. */
		constexpr int32 FastestWalk = 6 * Pixel;
	}

	void FRabbitGuest::GoWith(Jazz2::FPlayState& Of)
	{
		Things = &Of;
		Ground.State.Events = Of.Events;
	}

	int32 FRabbitGuest::Lend(int32 Number, ELentPlace Place)
	{
		if (!IsWithThing(Number))
		{
			return Number;
		}
		const std::size_t Own = Ground.State.Objects.size() - 1 - Place;
		Lent[Place] = Number;
		Ground.State.Objects[Own] = Things->Objects[static_cast<std::size_t>(Number)];
		return static_cast<int32>(Own);
	}

	int32 FRabbitGuest::Return(int32 Number) const
	{
		const std::size_t Place = Ground.State.Objects.size() - 1 - static_cast<std::size_t>(std::max(Number, 0));
		return Number > 0 && Place < Lent.size() && Lent[Place] != 0 ? Lent[Place] : Number;
	}

	void FRabbitGuest::Borrow()
	{
		Jazz2::FPlayer& P = Me();
		P.StandsOn = Lend(P.StandsOn, Below);
		P.Swinging = Lend(P.Swinging, Held);
		P.TouchedObject = Lend(P.TouchedObject, Touched);
		P.Riding = Jazz2::RidesObject(P) ? Lend(P.Riding - 1, Ridden) + 1 : P.Riding;
	}

	void FRabbitGuest::HandBack()
	{
		Jazz2::FPlayer& P = Me();
		P.StandsOn = Return(P.StandsOn);
		P.Swinging = Return(P.Swinging);
		P.TouchedObject = Return(P.TouchedObject);
		P.Riding = Jazz2::RidesObject(P) ? Return(P.Riding - 1) + 1 : P.Riding;
		for (std::size_t Place = 0; Place < Lent.size(); ++Place)
		{
			if (const int32 Number = std::exchange(Lent[Place], 0); Number != 0)
			{
				Jazz2::FObject& O = Ground.State.Objects[Ground.State.Objects.size() - 1 - Place];
				// A rabbit pushes off from what carries it, and does nothing to the others.
				if (Place == Held || Place == Ridden)
				{
					Things->Objects[static_cast<std::size_t>(Number)] = O;
				}
				O = {};
			}
		}
	}

	bool FRabbitGuest::IsHeld() const
	{
		const Jazz2::FPlayer& P = Player();
		return Things != nullptr
			&& (P.HPoleTime > 0 || P.VPoleTime > 0 || P.Swinging != 0 || Jazz2::RidesObject(P) || P.TubeTime > 0 || P.WarpTarget != 0 || P.Helpless > 0 || P.DrawnToX != 0
				|| (P.StandsHow != 0 && IsWithThing(P.StandsOn)));
	}

	/** Whether a tile that the rabbit is in, stands on or is beside does something to who moves by the second game's rules. */
	bool FRabbitGuest::IsMovedByTile()
	{
		namespace Event = Jazz2::Event;
		const Jazz2::FStepContext C = Context();
		const Jazz2::FPlayer& P = Me();
		const int32 TileX = Jazz2::TileOf(P.X);
		const int32 TileY = Jazz2::TileOf(P.Y);
		const int32 Here = C.EventAt(TileX, TileY);
		if (Here == Event::HPole || Here == Event::VPole || Here == Event::Tube || Here == Event::Warp)
		{
			return true;
		}
		const int32 Under = C.EventAt(Jazz2::TileOf(P.X + 0x0f0000), Jazz2::TileOf(P.Y + 0x140000));
		if (!P.bRoomBelow && Under >= Event::BeltRight && Under <= Event::FastBeltLeft)
		{
			return true;
		}
		for (int32 Beside = 0; Beside < 4; ++Beside)
		{
			const int32 Number = C.EventAt(TileX + (Beside & 1), TileY + (Beside >> 1));
			if (Number == Event::WindLeft || Number == Event::WindRight || Number == Event::FloatUp)
			{
				return true;
			}
		}
		return false;
	}

	/** The first game moves the rabbit, and nothing of the second has hold of it. */
	void FRabbitGuest::LeaveThings()
	{
		if (Things == nullptr)
		{
			return;
		}
		Jazz2::FPlayer& P = Me();
		bTaken = false;
		P.Swinging = 0;
		P.TouchedObject = 0;
		P.Helpless = 0;
		P.DrawnToX = 0;
		P.WarpTarget = 0;
		P.Warping = 0;
		P.HPoleTime = LeftPoles;
		P.VPoleTime = LeftPoles;
	}

	const Jazz2::FPlayer& FRabbitGuest::SetOut(const Jazz1::FPlayer& Now)
	{
		Jazz2::FPlayer& P = Me();
		P.X += (Now.X - Given.X) * Pixel;
		P.Y += (Now.Y - Given.Y) * Pixel;
		P.SpeedX += (Now.SpeedX - Given.SpeedX) * Pixel;
		Given.X = Now.X;
		Given.Y = Now.Y;
		Given.SpeedX = Now.SpeedX;
		if (IsLed())
		{
			// Of who is led they only make the picture.
			P.TubeTime = 0;
			P.Spring = 0;
		}
		return P;
	}

	void FRabbitGuest::ComeBack(const Jazz2::FPlayer& Is, Jazz1::FPlayer& Now)
	{
		Jazz2::FPlayer& P = Me();
		const bool bMoved = Is.X != P.X || Is.Y != P.Y;
		const bool bThrown = Is.SpeedX != P.SpeedX || Is.SpeedY != P.SpeedY;
		P = Is;
		if (bMoved)
		{
			Now.X = static_cast<int16>((P.X >> 16) - AsideOfCorner);
			Now.Y = static_cast<int16>((P.Y >> 16) - BelowCorner);
			Now.Column = static_cast<int16>(static_cast<uint16>(Now.X) >> 2);
		}
		if (bThrown)
		{
			Now.SpeedX = static_cast<int16>(P.SpeedX / Pixel);
			Now.SpeedY = static_cast<int16>(P.SpeedY / Pixel);
			Now.JumpLeft = 0;
			Now.bJumping = false;
		}
		Given.X = Now.X;
		Given.Y = Now.Y;
		Given.SpeedX = Now.SpeedX;
		bTaken = Ground.World.Style == EPlayStyle::FirstGame && (bThrown || IsHeld() || IsMovedByTile() || (bTaken && (P.bRoomBelow || std::abs(P.SpeedX) > FastestWalk)));
	}

	void FRabbitGuest::ShowAfterVisit()
	{
		if (bIsSeenNow)
		{
			Jazz2::FStepContext C = Context();
			Jazz2::ShowPlayer(C, 0);
		}
	}
}
