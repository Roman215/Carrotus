#include "Annex.h"
#include "FirstShots.h"

#include "Jazz2/Play/FlyingShots.h"
#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/Players.h"

#include <algorithm>
#include <cstdlib>

// What is fired in the first game's level, and by the guests in it, meets the things of the annex, and theirs meets the level's.
namespace Carrotus::Guests
{
	using Jazz2::Pixel;
	using Jazz2::EBehaviour;
	namespace ObjectClass = Jazz2::ObjectClass;
	namespace ObjectState = Jazz2::ObjectState;

	bool FAnnex::MeetShot(Jazz1::FPlayContext& C, const Jazz1::FAnnexShot& Shot)
	{
		Jazz2::FStepContext Here = Things();
		bool bIsOver = false;
		Strike(C, [&] { bIsOver = MeetThings(Here, Jazz2::MakerOf(C.S.Turn), Shot); });
		return bIsOver;
	}

	void FAnnex::GoOff(Jazz2::FStepContext& Here, const Jazz2::FBlast& Blast, int32 Maker)
	{
		Jazz2::FObject& O = Here.Object(PlaceOfOthers(Here));
		O = {};
		O.X = Blast.X;
		O.Y = Blast.Y;
		O.Maker = Maker;
		// Where it went off it has thrown back the players already, and struck what is the first game's.
		std::array<bool, Jazz2::MostPlayers> Plays{};
		for (std::size_t Index = 0; Index < Plays.size(); ++Index)
		{
			Plays[Index] = std::exchange(Here.S.Players[Index].bPlays, false);
		}
		const std::size_t Blasts = Here.Out.Blasts.size();
		Jazz2::BlastAll(Here, PlaceOfOthers(Here), Blast.Reach);
		Here.Out.Blasts.resize(Blasts);
		for (std::size_t Index = 0; Index < Plays.size(); ++Index)
		{
			Here.S.Players[Index].bPlays = Plays[Index];
		}
	}

	/** Lies beside something it goes off for. */
	void FAnnex::SetOffTnt(Jazz2::FStepContext& Here, Jazz2::FObject& Tnt) const
	{
		constexpr int32 Reach = 0x40;
		const bool bLooks = Tnt.State == ObjectState::Walks && (Tnt.Counter & 3) == 0;
		const auto Awake = std::span(Here.S.Objects).first(static_cast<std::size_t>(Here.S.ObjectEnd));
		const bool bIsBeside = bLooks && std::ranges::any_of(Awake, [&Tnt](const Jazz2::FObject& O) {
			return O.Behaviour != EBehaviour::None && (O.Class & ObjectClass::SetsOffTnt) != 0 && std::abs((O.X - Tnt.X) / Pixel) < Reach && std::abs((O.Y - Tnt.Y) / Pixel) < Reach;
		});
		if (bIsBeside)
		{
			Tnt.Counter = 0;
			Tnt.State = ObjectState::Bursts;
		}
	}

	void FAnnex::MeetGuestShots(Jazz1::FPlayContext& C)
	{
		FVisitor& Visitor = VisitorOf(C);
		if (Visitor.Guest == nullptr)
		{
			return;
		}
		Jazz2::FStepContext Here = Things();
		FGuestGround& Theirs = Visitor.Guest->OwnGround();
		const int32 Maker = Jazz2::MakerOf(C.S.Turn);
		bool bSeeks = false;
		for (std::size_t Index = 1; Index < static_cast<std::size_t>(Theirs.State.ObjectEnd); ++Index)
		{
			Jazz2::FObject& Shot = Theirs.State.Objects[Index];
			bSeeks = bSeeks || Shot.Behaviour == EBehaviour::Seeker;
			if (Shot.Behaviour == EBehaviour::Tnt)
			{
				SetOffTnt(Here, Shot);
			}
			if (Shot.Behaviour == EBehaviour::None || Shot.Kind() != ObjectClass::Shot || Shot.State == ObjectState::Starts || Jazz2::Flight::IsOver(Shot))
			{
				continue;
			}
			Jazz2::FObject& There = Here.Object(PlaceOfOthers(Here));
			There = Shot;
			There.Frame = Visitor.There.Frame(Shot.Frame);
			There.Maker = Maker;
			Strike(C, [&] { Jazz2::StepShotContacts(Here, PlaceOfOthers(Here)); });
			There.Frame = Shot.Frame;
			There.Maker = Shot.Maker;
			Shot = There;
			There.Behaviour = EBehaviour::None;
		}
		for (const Jazz2::FBlast& Blast : Theirs.Output.Blasts)
		{
			Strike(C, [&] { GoOff(Here, Blast, Maker); });
		}
		for (std::size_t Index = 1; bSeeks && Index < static_cast<std::size_t>(Here.S.ObjectEnd); ++Index)
		{
			if (const Jazz2::FObject& O = Here.S.Objects[Index]; O.Behaviour != EBehaviour::None && (O.Class & ObjectClass::Sought) != 0)
			{
				Theirs.Output.Quarry.push_back({O.X, O.Y});
			}
		}
	}

	void FAnnex::Shoot(Jazz1::IGuestTargets& Targets)
	{
		Jazz2::FStepContext Here = Things();
		Arms.Shoot(Here, Targets);
	}

	void FAnnex::BlowUpAll(Jazz1::FPlayContext& C)
	{
		constexpr int32 Strength = 2;
		Jazz2::FStepContext Here = Things();
		const int32 Left = C.ViewColumn() * Jazz1::PixelsPerColumn;
		const auto IsSeen = [&](const Jazz2::FObject& O)
		{
			const int32 X = O.X / Pixel;
			const int32 Y = O.Y / Pixel;
			return X >= Left && X < Left + C.World.AwakeWidth && Y >= C.ViewTop() && Y < C.ViewBottom();
		};
		Strike(C,
			[&]
			{
				for (int32 Index = 1; Index < Here.S.ObjectEnd; ++Index)
				{
					if (IsStruckByBlasts(Here.Object(Index)) && IsSeen(Here.Object(Index)))
					{
						Jazz2::HitObject(Here, Index, {.Maker = Jazz2::MakerOf(C.S.Turn), .Strength = Strength, .bTnt = true});
					}
				}
			});
	}

	bool FAnnex::LosesBird(int32 Player) { return std::exchange(Ground.State.Players[static_cast<std::size_t>(Player)].bHasBird, false); }
}
