#include "FirstRegion.h"

#include "FirstShots.h"
#include "GuestArms.h"
#include "Handover.h"
#include "Jazz1/Play/Contacts.h"
#include "Jazz1/Play/Effects.h"
#include "Jazz1/Play/Objects.h"
#include "Jazz1/Play/Player.h"
#include "Jazz1/Play/Shots.h"
#include "Jazz1/Play/Waking.h"
#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/PlayerContacts.h"
#include "Jazz2/Play/Players.h"

#include <algorithm>
#include <cstdlib>

namespace Carrotus::Guests
{
	using Jazz2::Pixel;

	namespace
	{
		constexpr int32 TileSize = Jazz1::FBlocks::Size;

		/** The things of a region as shots of the whole level find them. */
		class FTargetsInLevel final : public Jazz1::IGuestTargets
		{
		public:
			FTargetsInLevel(Jazz1::IGuestTargets& InTargets, const FFirstRegion& Region) : Targets(InTargets), Left(Region.Left()), Top(Region.Top()) {}

			int32 FirstIn(const FBox& Box) const override { return Targets.FirstIn({Box.X - Left, Box.Y - Top, Box.Width, Box.Height}); }
			int32 Count() const override { return Targets.Count(); }
			std::optional<Jazz1::FPoint> MiddleOf(int32 Index) const override
			{
				const std::optional<Jazz1::FPoint> Middle = Targets.MiddleOf(Index);
				return Middle ? std::optional(Jazz1::FPoint{static_cast<int16>(Middle->X + Left), static_cast<int16>(Middle->Y + Top)}) : std::nullopt;
			}
			void Hurt(int32 Index, int32 Strength, Jazz1::FPoint Place, bool bToRight) override
			{
				Targets.Hurt(Index, Strength, {static_cast<int16>(Place.X - Left), static_cast<int16>(Place.Y - Top)}, bToRight);
			}
			bool IsFoe(int32 Index) const override { return Targets.IsFoe(Index); }
			bool Freeze(int32 Index, uint8 Steps) override { return Targets.Freeze(Index, Steps); }

		private:
			Jazz1::IGuestTargets& Targets;
			int32 Left;
			int32 Top;
		};

		/** Vines and hooks are only for hanging on to. */
		bool IsAir(int32 Event) { return Event == Jazz2::Event::Vine || Event == Jazz2::Event::Hook; }
	}

	bool FLevelGround::IsRowFree(int32 Y, int32 Column) const
	{
		constexpr uint32 Cell = 0x0f;
		const int32 X = Region.Left() + PixelsOfColumn(Column);
		const int32 Row = Region.Top() + Y;
		if (X < 0 || X >= C.World.TileColumns() * TileSize)
		{
			return false;
		}
		if (Row < 0 || Row >= C.World.TileRows() * TileSize)
		{
			return true;
		}
		const uint16 Tile = C.TileAt(X / TileSize, Row / TileSize);
		return Tile == 0 || IsAir(C.EventAt(X / TileSize, Row / TileSize)) || (C.SolidRow(Tile, Row % TileSize) >> (X % TileSize) & Cell) == 0;
	}

	bool FLevelGround::IsFree(int32 Y, int32 Column) const
	{
		// Nothing solid is thinner than this in the first game, whose things look for the ground two rows below their feet.
		constexpr int32 LeastThickness = 4;
		for (int32 Row = Y; Row > Y - LeastThickness; --Row)
		{
			if (!IsRowFree(Row, Column))
			{
				return false;
			}
		}
		return true;
	}

	std::optional<int32> FLevelGround::GroundFrom(int32 Y, int32 Column) const
	{
		const bool bIsWithin = !IsRowFree(Y - 1, Column);
		for (int32 Away = bIsWithin ? 1 : 0; Away < TileSize; ++Away)
		{
			if (bIsWithin ? IsRowFree(Y - 1 - Away, Column) : !IsRowFree(Y + Away, Column))
			{
				return bIsWithin ? -Away : Away;
			}
		}
		return std::nullopt;
	}

	Jazz1::EGuestTouch FHost::Touch(int32 Object, bool bInIce)
	{
		return TouchOf(Region.Blows[static_cast<std::size_t>(Index)], Me(), Object, bInIce, C.S.Steps);
	}

	void FHost::EndStrike(bool bGoesOn)
	{
		if (!bGoesOn && Me().Stomp < Jazz2::FPlayer::NoStomp)
		{
			Jazz2::HopOffStomp(Me());
		}
	}

	bool FHost::TakeHurt()
	{
		Jazz2::HurtPlayer(C, Index, 0);
		return true;
	}

	bool FHost::Say(Jazz1::EGuestWord Word)
	{
		if (!HasWord(Me().Character, Word))
		{
			return false;
		}
		SayWord(C, Me(), Word);
		return true;
	}

	void FHost::Shoot(Jazz1::IGuestTargets& Targets)
	{
		FTargetsInLevel InLevel(Targets, Region);
		ShootAt(C, InLevel, Jazz2::MakerOf(Index), C.S.First.RowsBelow);
		FGuestArms::FindQuarry(C.S, InLevel, C.Out.Quarry);
	}

	void FHost::BreakIce(Jazz1::FPoint Place, bool bByBlow)
	{
		Jazz2::ScatterIce(C, (Place.X + Region.Left()) * Pixel, (Place.Y + Region.Top()) * Pixel, bByBlow ? Jazz2::EShards::Many : Jazz2::EShards::Some);
	}

	const Jazz1::FGuestPortrait& FHost::Portrait() const
	{
		static const Jazz1::FGuestPortrait None;
		return None;
	}

	bool FLevelThings::MeetShot(Jazz1::FPlayContext& F, const Jazz1::FAnnexShot& Shot)
	{
		Jazz1::FAnnexShot There = Shot;
		There.MiddleX = static_cast<int16>(static_cast<uint16>(Shot.MiddleX)) + Region.Left();
		There.MiddleY += Region.Top();
		return MeetThings(C, Jazz2::MakerOf(F.S.Turn), There);
	}

	FRegionStep::FRegionStep(Jazz2::FStepContext& InC, const FFirstThings& InThings, int32 InNumber)
		: C(InC)
		, Things(InThings)
		, Number(InNumber)
		, Region(InC.S.First.Regions[static_cast<std::size_t>(InNumber)])
		, S(Region.Play)
		, Ground(InC, Region)
		, Others(InC, Region)
		, Hosts{FHost(InC, Region, 0), FHost(InC, Region, 1), FHost(InC, Region, 2), FHost(InC, Region, 3)}
		, Guests{&Hosts[0], &Hosts[1], &Hosts[2], &Hosts[3]}
		, F{InThings.World, S, Out}
	{
		F.Guests = Guests;
		F.Others = &Others;
		F.Ground = &Ground;
	}

	bool IsInSight(const Jazz2::FPlayWorld& World, const FFirstRegion& Region, const Jazz2::FPlayer& P)
	{
		constexpr int32 Around = 0x200;
		constexpr int32 Width = Jazz1::LevelColumns * TileSize;
		constexpr int32 Height = Jazz1::LevelRows * TileSize;
		const int32 Aside = World.AwakeWidth / 2 + Around;
		const int32 Across = P.X / Pixel - Region.Left();
		const int32 Down = P.Y / Pixel - Region.Top();
		return Across > -Aside && Across < Width + Aside && Down > -World.ViewHeight - Around && Down < Height + World.ViewHeight + Around;
	}

	/** Wakes what the view of the player whose turn it is has come near. */
	void FRegionStep::Wake()
	{
		Jazz1::FCamera& Camera = S.Camera;
		F.FindViewTile();
		Camera.MovedX = static_cast<int16>(Camera.TileX - Camera.WokenTileX);
		Camera.MovedY = static_cast<int16>(Camera.TileY - Camera.WokenTileY);
		if (std::abs(Camera.MovedX) > 1 || std::abs(Camera.MovedY) > 1)
		{
			Jazz1::WakeWindow(F);
		}
		else
		{
			Jazz1::WakeEdges(F);
		}
	}

	void FRegionStep::StepCompanions()
	{
		if (!IsHomeOf(S.Turn))
		{
			return;
		}
		Jazz1::FPlayer& Now = S.Player;
		Jazz1::StepSparks(F);
		if (Now.Bird == 0)
		{
			return;
		}
		Jazz1::StepBird(F);
		// To the left of the region it is not far to its right.
		Now.BirdColumn = static_cast<int16>(PixelsOfColumn(Now.BirdColumn) / Jazz1::PixelsPerColumn);
		for (int32 Index = 1; Index < C.S.ObjectEnd && !Now.bBirdSees; ++Index)
		{
			const Jazz2::FObject& O = C.S.Objects[static_cast<std::size_t>(Index)];
			const int32 Across = O.X / Pixel - Region.Left() - Now.BirdColumn * Jazz1::PixelsPerColumn;
			const int32 Down = O.Y / Pixel - Region.Top() - Now.BirdY;
			const bool bIsSought = O.Behaviour != Jazz2::EBehaviour::None && (O.Class & Jazz2::ObjectClass::Sought) != 0;
			Now.bBirdSees = bIsSought && std::abs(Across) < C.World.AwakeWidth / 2 && (Across > 0) == Now.bFacesRight && Down > -0x10 && Down < 0x30;
		}
	}

	void FRegionStep::ShowAll(int32 First, int32 End, bool bOverPlayers)
	{
		constexpr int32 NumbersOfKeys = 16;
		const int32 FirstFrame = C.World.Bank.Animation(C.World.Bank.First(FFirstThings::SetNumber)).FirstFrame;
		for (const bool bInFront : {false, true})
		{
			for (int32 Index = First; Index < End; ++Index)
			{
				const Jazz1::FPicture& Of = Out.Pictures[static_cast<std::size_t>(Index)];
				const bool bIsSprite = Of.Kind == Jazz1::EPicture::Sprite || Of.Kind == Jazz1::EPicture::BehindAll;
				if (!bIsSprite || ((Of.Mode & Jazz1::FPicture::InFront) != 0) != bInFront)
				{
					continue;
				}
				constexpr uint8 PlayLayer = 3;
				Jazz2::FPicture& Picture = (bOverPlayers ? C.Out.OverPlayers : C.Out.Pictures).emplace_back();
				const int32 Shift = Things.World.Sprites.Sprites[static_cast<std::size_t>(Of.Sprite)].bPlanes ? Of.Shift : 0;
				Picture.X = (Region.Left() + PixelsOfColumn(Of.Column - Of.FromColumn) + Shift) * Pixel;
				Picture.Y = (Region.Top() + Of.Y - Of.FromRow) * Pixel;
				Picture.FromX = static_cast<int16>(Of.FromColumn * Jazz1::PixelsPerColumn);
				Picture.FromY = Of.FromRow;
				Picture.Frame = FirstFrame + Of.Sprite;
				Picture.Layer = Of.Kind == Jazz1::EPicture::BehindAll ? PlayLayer + 1 : PlayLayer;
				Picture.Param = static_cast<uint8>(Of.Mode & ~Jazz1::FPicture::InFront);
				Picture.bShines = Jazz1::IsShot(Of);
				Picture.Mode = Of.bFrozen ? Jazz2::EDrawMode::Frozen : Jazz2::EDrawMode::Plain;
				Picture.Key = Of.Key == 0 ? 0 : Jazz2::FPicture::OfFirstThings | static_cast<uint32>(Number) << NumbersOfKeys | Of.Key;
			}
		}
	}

	void FRegionStep::MakeHeard()
	{
		for (const Jazz1::FSoundStart& Sound : std::span(Out.Sounds).first(static_cast<std::size_t>(Out.SoundCount)))
		{
			const Jazz2::FPlayer& P = PlayerOf(Sound.Who);
			const bool bIsFromThere = Sound.Place != Jazz1::FSoundStart::NoPlace;
			const int32 X = bIsFromThere ? (Region.Left() + S.Of(Sound.Who).Camera.X + Sound.Place * Jazz1::PixelsPerColumn) * Pixel : P.X;
			C.PlaySoundAt(X, P.Y, static_cast<int32>(Things.Set.FirstSample) + Sound.Sound - 1);
		}
	}

	void FRegionStep::Run(std::span<FDone> Done)
	{
		for (int32 Index = 0; Index < S.PlayerCount; ++Index)
		{
			Arrive(Index);
		}
		constexpr int32 DeepestWater = 0x7000;
		S.WaterY = static_cast<int16>(std::min(C.S.WaterLevel / Pixel - Region.Top(), DeepestWater));
		F.GiveTurn(0);
		F.ForEachPlayer(
			[&]
			{
				Jazz1::LandOnBridge(F, VisitorOf(S.Turn).Y - Region.Top());
				Jazz1::FireBird(F);
			});
		Jazz1::StepObjects(F);
		const int32 PicturesOfObjects = Out.PictureCount;
		F.ForEachPlayer([&] { Jazz1::CarryPlayer(F); });
		S.bOddStep = !S.bOddStep;
		++S.Step;
		S.bFourthStep = (S.Step & 3) == 0;
		F.ForEachView(
			[&]
			{
				if (bAreNear[static_cast<std::size_t>(S.Turn)])
				{
					Wake();
				}
			});
		F.ForEachPlayer(
			[&]
			{
				Jazz1::TouchObjects(F);
				TakeSafety();
			});
		Jazz1::StepShots(F);
		F.ForEachPlayer([&] { Jazz1::StepGuestShots(F); });
		Jazz1::StepEffects(F);
		Jazz1::StepPieces(F);
		F.ForEachPlayer(
			[&]
			{
				StepCompanions();
				Given[static_cast<std::size_t>(S.Turn)].bWasPushed = S.Player.bPushed;
				Jazz1::TouchBlocks(F);
			});
		for (int32 Index = 0; Index < S.PlayerCount; ++Index)
		{
			Depart(Index, Done[static_cast<std::size_t>(Index)]);
		}
		S.End = {};
		S.LeaveTime = 0;
		ShowAll(0, PicturesOfObjects, false);
		ShowAll(PicturesOfObjects, Out.PictureCount, true);
		MakeHeard();
	}
}
