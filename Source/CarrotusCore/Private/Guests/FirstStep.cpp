#include "FirstStep.h"

#include "FirstRegion.h"
#include "FirstSet.h"
#include "FirstShots.h"
#include "GuestArms.h"
#include "GuestGround.h"
#include "Handover.h"
#include "Jazz1/Play/Contacts.h"
#include "Jazz1/Play/Player.h"
#include "Jazz2/Play/Players.h"

#include <algorithm>
#include <cstdlib>
#include <iterator>
#include <limits>
#include <utility>

namespace Carrotus::Guests
{
	using Jazz2::Pixel;

	namespace
	{
		using FPlaced = FFirstThings::FPlaced;

		/** Where a region begins, by its first thing, of a level that is this long: with room before the things unless the level fits into it as a whole. */
		int32 BeginningOf(int32 First, int32 Length, int32 Room, int32 Margin) { return Length <= Room ? 0 : std::max(First - Margin, 0); }

		uint32 MarkOf(const std::vector<FPlaced>& Placed)
		{
			uint32 Mark = 0;
			for (const FPlaced& Each : Placed)
			{
				for (const int32 Part : {Each.TileX, Each.TileY, int32{Each.Number}})
				{
					constexpr uint32 Stir = 16777619;
					Mark = (Mark ^ static_cast<uint32>(Part)) * Stir;
				}
			}
			return Mark;
		}

		FFirstRegion RegionAt(const FFirstThings& Things, const Jazz2::FPlayWorld& World, int32 TileX, int32 TileY, uint32 Seed)
		{
			FFirstRegion Region;
			Region.TileX = TileX;
			Region.TileY = TileY;
			Jazz1::StartGame(Region.Play, static_cast<Jazz1::EDifficulty>(std::clamp(World.Difficulty, 0, 3)), 0, World.PlayerCount);
			Jazz1::StartLevel(Things.World, Region.Play);
			Region.Play.RandomSeed = Seed;
			for (int32 Index = 0; Index < World.PlayerCount; ++Index)
			{
				// They have not seen anything of it yet.
				Region.Play.Of(Index).Camera.WokenTileX = std::numeric_limits<int16>::min() / 2;
			}
			return Region;
		}

		/** The shields and the bird go along with their player from one region to the next. */
		void MoveCompanions(FFirstRegion& From, FFirstRegion& To, std::size_t Index)
		{
			const int32 Across = From.Left() - To.Left();
			const int32 Down = From.Top() - To.Top();
			const auto Moved = [&](Jazz1::FPoint Place) { return Jazz1::FPoint{static_cast<int16>(Place.X + Across), static_cast<int16>(Place.Y + Down)}; };
			Jazz1::FPlayer& Was = From.Play.Of(static_cast<int32>(Index)).Player;
			Jazz1::FPlayer& Is = To.Play.Of(static_cast<int32>(Index)).Player;
			Is.SmallShield = std::exchange(Was.SmallShield, int16{0});
			Is.ShieldHits = std::exchange(Was.ShieldHits, int16{0});
			Is.ShieldAngle = Was.ShieldAngle;
			Is.Bird = std::exchange(Was.Bird, int16{0});
			Is.BirdStep = static_cast<uint16>(To.Play.Step - (From.Play.Step - Was.BirdStep));
			Is.BirdColumn = static_cast<int16>(Was.BirdColumn + Across / Jazz1::PixelsPerColumn);
			Is.BirdY = static_cast<int16>(Was.BirdY + Down);
			Is.BirdPlace = Was.BirdPlace;
			std::ranges::transform(Was.BirdTrail, Is.BirdTrail.begin(), Moved);
		}

		void FindHome(Jazz2::FPlayState& State, std::size_t Index)
		{
			std::vector<FFirstRegion>& Regions = State.First.Regions;
			if (Regions.size() == 1)
			{
				return;
			}
			const auto AwayFrom = [&P = State.Players[Index]](const FFirstRegion& Region)
			{
				return std::abs(P.X / Pixel - Region.Left() - Jazz1::LevelColumns * Jazz1::FBlocks::Size / 2) + std::abs(P.Y / Pixel - Region.Top() - Jazz1::LevelRows * Jazz1::FBlocks::Size / 2);
			};
			const auto Nearest = static_cast<int32>(std::ranges::min_element(Regions, {}, AwayFrom) - Regions.begin());
			const int32 Before = std::exchange(State.First.Visitors[Index].Home, Nearest);
			if (Before != Nearest)
			{
				MoveCompanions(Regions[static_cast<std::size_t>(Before)], Regions[static_cast<std::size_t>(Nearest)], Index);
			}
		}

		Jazz1::FPlayer& AtHome(Jazz2::FPlayState& State, std::size_t Index)
		{
			const auto Home = static_cast<std::size_t>(State.First.Visitors[Index].Home);
			return State.First.Regions[Home].Play.Of(static_cast<int32>(Index)).Player;
		}

		/** Where the first game measures a player from, in pixels of the level. */
		int32 CornerOf(const Jazz2::FPlayer& P) { return (P.Y >> 16) - BelowCorner; }

		void BeginStep(Jazz2::FPlayState& State, std::size_t Index)
		{
			/** Nobody falls as far in a step. */
			constexpr int32 FarDown = 0x40;
			const Jazz2::FPlayer& P = State.Players[Index];
			FFirstVisitor& Visitor = State.First.Visitors[Index];
			FindHome(State, Index);
			if (!P.bPlays || P.Health <= 0)
			{
				// They end with a life.
				Jazz1::FPlayer& Now = AtHome(State, Index);
				Now.Bird = 0;
				Now.SmallShield = 0;
				Now.ShieldHits = 0;
				Visitor.FastFeet = 0;
			}
			if (std::abs(CornerOf(P) - Visitor.Y) > FarDown)
			{
				Visitor.Y = CornerOf(P);
			}
		}

		void EndStep(Jazz2::FStepContext& C, std::size_t Index, const FDone& Done)
		{
			constexpr int32 FullRun = 0x20;
			Jazz2::FPlayer& P = C.S.Players[Index];
			FFirstVisitor& Visitor = C.S.First.Visitors[Index];
			if (Done.bCarried || Visitor.StandsOn != 0)
			{
				const int32 By = Done.bCarried ? PlaceOfOthers(C) : Visitor.StandsOn;
				Carry(P, Done.bCarried, By);
				Visitor.StandsOn = Done.bCarried ? By : 0;
			}
			if (!Done.bPushed && Visitor.bPushed)
			{
				EndPush(P);
			}
			Visitor.bPushed = Done.bPushed || (Visitor.bPushed && P.PushX != 0);
			if (Visitor.FastFeet > 0)
			{
				--Visitor.FastFeet;
				P.RunCharge = FullRun;
			}
			Visitor.bStruck = IsStriking(P);
			Visitor.Y = CornerOf(P);
		}
	}

	bool HasCompanions(const Jazz1::FPlayer& Now) { return Now.Bird != 0 || Now.SmallShield != 0 || Now.ShieldHits > 0; }

	void PlaceFirstThings(const Jazz2::FPlayWorld& World, Jazz2::FPlayState& State)
	{
		constexpr int32 AsideOfThings = 32;
		constexpr int32 AboveThings = 8;
		State.First = {};
		if (World.Level.Lent == nullptr)
		{
			return;
		}
		const FFirstThings& Things = *World.Level.Lent;
		State.First.Mark = MarkOf(Things.Placed);
		std::vector<FPlaced> Left = Things.Placed;
		while (!Left.empty())
		{
			const int32 Top = BeginningOf(std::ranges::min(Left, {}, &FPlaced::TileY).TileY, World.TileRows(), Jazz1::LevelRows, AboveThings);
			const int32 Bottom = Top + Jazz1::LevelRows - (World.TileRows() <= Jazz1::LevelRows ? 0 : AboveThings);
			std::vector<FPlaced> InBand;
			std::ranges::copy_if(Left, std::back_inserter(InBand), [=](const FPlaced& Each) { return Each.TileY < Bottom; });
			const int32 First = BeginningOf(std::ranges::min(InBand, {}, &FPlaced::TileX).TileX, World.TileColumns(), Jazz1::LevelColumns, AsideOfThings);
			const int32 Last = First + Jazz1::LevelColumns - (World.TileColumns() <= Jazz1::LevelColumns ? 0 : AsideOfThings);
			FFirstRegion& Region = State.First.Regions.emplace_back(RegionAt(Things, World, First, Top, static_cast<uint32>(State.First.Regions.size())));
			std::erase_if(Left,
				[&](const FPlaced& Each)
				{
					if (Each.TileY >= Bottom || Each.TileX >= Last)
					{
						return false;
					}
					const std::size_t Place = Jazz1::GridIndex(static_cast<uint32>(Each.TileX - First), static_cast<uint32>(Each.TileY - Top));
					Region.Play.Grid[Place] = static_cast<uint16>(Region.Play.Grid[Place] | Each.Number << 8);
					return true;
				});
		}
	}

	namespace
	{
		/** Others may go on with the level as it was before. */
		std::shared_ptr<FFirstThings> InViewOf(const Jazz2::FPlayWorld& World)
		{
			auto Seen = std::make_shared<FFirstThings>(*World.Level.Lent);
			Seen->World.SetView(World.AwakeWidth, World.ViewHeight, true, World.ViewBelow);
			return Seen;
		}
	}

	void FitViewOfFirstThings(Jazz2::FPlayWorld& World)
	{
		if (World.Level.Lent != nullptr)
		{
			World.Level.Lent = InViewOf(World);
		}
	}

	void LoadFirstThings(const Jazz2::FAnimationLibrary& Library, Jazz2::FPlayWorld& World)
	{
		if (World.Level.Lent == nullptr)
		{
			return;
		}
		const std::shared_ptr<FFirstThings> Things = InViewOf(World);
		Things->Set.FirstSample = FirstSampleOfThings(Library, World.FirstJazz.get());
		World.Level.Lent = Things;
		World.Bank.Add(FFirstThings::SetNumber, {Things, &Things->Set});
	}

	void NoteShotsAtFirstThings(Jazz2::FStepContext& C)
	{
		if (C.S.First.Regions.empty())
		{
			return;
		}
		const Jazz1::FLevel& Level = C.World.Level.Lent->World.Level;
		C.S.First.RowsBelow.resize(C.S.Objects.size());
		for (int32 Index = 0; Index < C.World.PlayerCount; ++Index)
		{
			const Jazz2::FPlayer& P = C.Player(Index);
			const std::size_t Fires = P.CrouchTime > 0 ? Jazz1::PlayerMove::CrouchRight : Jazz1::PlayerMove::FireRight;
			NoteShots(C, Jazz2::MakerOf(Index), CornerOf(P) + Level.Animations[Level.PlayerAnimations[0][Fires]].MuzzleRow, C.S.First.RowsBelow);
		}
	}

	void StepFirstThings(Jazz2::FStepContext& C)
	{
		C.Out.Quarry.clear();
		FFirstPlay& First = C.S.First;
		if (First.Regions.empty())
		{
			return;
		}
		const auto Players = static_cast<std::size_t>(C.World.PlayerCount);
		std::array<FDone, Jazz2::MostPlayers> Done{};
		for (std::size_t Index = 0; Index < Players; ++Index)
		{
			BeginStep(C.S, Index);
		}
		for (int32 Number = 0; Number < static_cast<int32>(First.Regions.size()); ++Number)
		{
			const FFirstRegion& Region = First.Regions[static_cast<std::size_t>(Number)];
			bool bIsAnybodyNear = false;
			for (std::size_t Index = 0; Index < Players; ++Index)
			{
				const bool bComesAlong = First.Visitors[Index].Home == Number && HasCompanions(Region.Play.Of(static_cast<int32>(Index)).Player);
				bIsAnybodyNear = bIsAnybodyNear || (C.S.Players[Index].bPlays && (bComesAlong || IsInSight(C.World, Region, C.S.Players[Index])));
			}
			if (bIsAnybodyNear)
			{
				FRegionStep(C, *C.World.Level.Lent, Number).Run(Done);
			}
		}
		for (std::size_t Index = 0; Index < Players; ++Index)
		{
			EndStep(C, Index, Done[Index]);
		}
	}

	bool TakesHit(Jazz2::FPlayState& State, int32 Player)
	{
		if (State.First.Regions.empty())
		{
			return false;
		}
		Jazz1::FPlayer& Now = AtHome(State, static_cast<std::size_t>(Player));
		if (Now.Bird != 0)
		{
			Jazz1::ScareBird(Now);
			return true;
		}
		return Jazz1::LoseShield(Now);
	}

	void KeepPlaceForAll(Jazz2::FStepContext& C, int32 X, int32 Y)
	{
		for (Jazz2::FPlayer& P : C.S.Players)
		{
			if (P.bPlays)
			{
				P.HomeX = X;
				P.HomeY = Y;
				Jazz2::KeepBelongings(P);
			}
		}
	}
}
