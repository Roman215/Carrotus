#include "Jazz2/Play/WhatIsLeft.h"

#include "Jazz2/Play/Objects.h"

#include <algorithm>
#include <cstdlib>
#include <optional>

namespace Carrotus::Jazz2
{
	namespace
	{
		using EKind = FThingLeft::EKind;

		/** What an object is to who wants everything; nothing for most. */
		std::optional<EKind> KindOf(const FPlayWorld& World, int32 Number)
		{
			switch (Number)
			{
			case Thing::SilverCoin:
			case Thing::GoldCoin:
			case Thing::RedGem:
			case Thing::GreenGem:
			case Thing::BlueGem:
			case Thing::PurpleGem:
			case Thing::RedSquareGem:
			case Thing::GreenSquareGem:
			case Thing::BlueSquareGem:
			case Thing::ThrownPickup:
			case Thing::SuperRedGem:
			case Thing::GemRing:
			case Thing::GemStomp:
			case Thing::GemCrate:
			case Thing::GemBarrel:
				return EKind::Item;
			case Thing::TufBoss:
			case Thing::BilsyBoss:
			case Thing::XmasBilsy:
			case Thing::QueenBoss:
			case Thing::RocketTurtle:
			case Thing::Bubba:
			case Thing::Uterus:
			case Thing::DevilDevan:
			case Thing::Devan:
			case Thing::Robot:
			case Thing::BollyBoss:
			case Thing::TweedleBoss:
				return EKind::Boss;
			case Thing::Bees:
			case Thing::Butterfly:
				// The original never shows these.
				return std::nullopt;
			default:
				// Whatever seekers fly after.
				return (World.Templates[static_cast<std::size_t>(Number)].Class & ObjectClass::Sought) != 0 ? std::optional(EKind::Enemy) : std::nullopt;
			}
		}

		bool IsCrate(int32 Number)
		{
			return Number == Thing::AmmoCrate || Number == Thing::CarrotCrate || Number == Thing::LifeCrate || Number == Thing::BombCrate || Number == Thing::SpringCrate;
		}

		/** The same for what stands in a cell of the level, a crate being what else it holds. */
		std::optional<EKind> KindIn(const FPlayWorld& World, uint32 Word)
		{
			const auto Number = static_cast<int32>(Word & EventWord::NumberMask);
			if (Number < Event::FirstObject)
			{
				return std::nullopt;
			}
			if (IsCrate(Number))
			{
				const auto Held = static_cast<int32>(Word >> EventWord::ParameterShift & 0xff);
				const bool bHoldsAny = (Word >> (EventWord::ParameterShift + 8) & 0x0f) != 0;
				// Where several play there is only the spring.
				const bool bIsOnlySpring = Number == Thing::SpringCrate && World.PlayerCount > 1;
				return Held >= Event::FirstObject && bHoldsAny && !bIsOnlySpring && KindOf(World, Held) == EKind::Item ? std::optional(EKind::Item) : std::nullopt;
			}
			return KindOf(World, Number);
		}

		/** Not on its way out: taken, beaten or broken open. */
		bool IsStillThere(const FObject& O)
		{
			const bool bIsTakenRing = O.Number == Thing::GemRing && O.State > ObjectState::Walks && O.State != ObjectState::Frozen;
			return O.Behaviour != EBehaviour::Vanishing && O.Kind() != ObjectClass::Broken && O.State != ObjectState::Defeated && !bIsTakenRing;
		}

		/** A boss who leaves the fight to a machine cannot be hurt. */
		bool HasMachine(const FPlayState& State, int32 Index)
		{
			const auto First = State.Objects.begin();
			return std::any_of(First + 1, First + State.ObjectEnd, [Index](const FObject& O) { return O.Number == Thing::Robot && O.Maker == Index && IsStillThere(O); });
		}

		/** Whether what another thing made counts as if the level had. */
		bool CountsAnyway(const FObject& O, EKind Kind)
		{
			// Coins and gems that fell out of something do, but nothing that a machine makes again and again.
			const bool bIsMadeAnew = O.Maker > ObjectMaker::Level && O.Maker < ObjectMaker::FirstPlayer;
			return Kind == EKind::Item ? !bIsMadeAnew : O.Number == Thing::BeeBoy || O.Number == Thing::Robot;
		}

		/** As much of the level as wakes up around a player. */
		bool WouldBeAwake(const FPlayState& State, int32 TileX, int32 TileY)
		{
			return std::ranges::any_of(State.Players, [=](const FPlayer& P) { return P.bPlays && std::abs(TileX - P.WokenTileX) <= TilesAwake && std::abs(TileY - P.WokenTileY) <= TilesAwake; });
		}

		FBox MiddleOf(int32 TileX, int32 TileY) { return {TileX * TileSize + TileSize / 2, TileY * TileSize + TileSize / 2, 0, 0}; }

		bool LeadsOut(const FPlayWorld& World, int32 Number)
		{
			return Number == Event::LevelEnds || Number == Event::LevelEndsByWarp || Number == Thing::EndSign || Number == Thing::BonusSign || (Number == Event::WarpToSideLevel && !World.bSideLevel);
		}

		/** All between the outermost spots of two places. */
		FBox Both(const FBox& A, const FBox& B)
		{
			const int32 X = std::min(A.X, B.X);
			const int32 Y = std::min(A.Y, B.Y);
			return {X, Y, std::max(A.X + A.Width, B.X + B.Width) - X, std::max(A.Y + A.Height, B.Y + B.Height) - Y};
		}

		/** Whether one tile lies beside another, or with a single one between them. */
		bool AreClose(const FBox& A, const FBox& B)
		{
			constexpr int32 Reach = 2 * TileSize;
			return A.X - Reach <= B.X + B.Width && B.X - Reach <= A.X + A.Width && A.Y - Reach <= B.Y + B.Height && B.Y - Reach <= A.Y + A.Height;
		}
	}

	FWhatIsLeft::FWhatIsLeft(const FPlayWorld& InWorld) : World(InWorld)
	{
		// The last column and row wake nobody.
		for (int32 TileY = 0; TileY < World.TileRows() - 1; ++TileY)
		{
			for (int32 TileX = 0; TileX < World.TileColumns() - 1; ++TileX)
			{
				const int32 Cell = TileY * World.TileColumns() + TileX;
				if (KindIn(World, World.Level.Events[static_cast<std::size_t>(Cell)]))
				{
					Cells.push_back(Cell);
				}
			}
		}
		Had = FBits(World.Level.Events.size());
		FindExits();
	}

	/** Places at a level's end stand side by side in many tiles, and are one way out. */
	void FWhatIsLeft::FindExits()
	{
		for (int32 TileY = 0; TileY < World.TileRows() - 1; ++TileY)
		{
			for (int32 TileX = 0; TileX < World.TileColumns() - 1; ++TileX)
			{
				const int32 Cell = TileY * World.TileColumns() + TileX;
				if (!LeadsOut(World, static_cast<int32>(World.Level.Events[static_cast<std::size_t>(Cell)] & EventWord::NumberMask)))
				{
					continue;
				}
				FThingLeft Exit{.Kind = EKind::Exit, .From = Cell, .Place = MiddleOf(TileX, TileY)};
				std::erase_if(Exits, [&Exit](const FThingLeft& Other) {
					const bool bIsSame = AreClose(Exit.Place, Other.Place);
					Exit.Place = bIsSame ? Both(Exit.Place, Other.Place) : Exit.Place;
					return bIsSame;
				});
				Exits.push_back(Exit);
			}
		}
	}

	void FWhatIsLeft::Find(const FPlayState& State, const FGuideWishes& Wishes, std::vector<FThingLeft>& Found)
	{
		Found.clear();
		const auto IsWished = [&](EKind Kind) { return Kind == EKind::Item ? Wishes.bItems : Wishes.bEnemies || (Kind == EKind::Boss && Wishes.bWaysOut && Exits.empty()); };
		const int32 Columns = World.TileColumns();
		for (const int32 Cell : Cells)
		{
			const uint32 Word = State.Events[static_cast<std::size_t>(Cell)];
			// What is awake is found among the objects, or has been had.
			if (const std::optional<EKind> Kind = KindIn(World, Word); Kind && IsWished(*Kind) && (Word & EventWord::Awake) == 0 && !Had.Has(static_cast<std::size_t>(Cell)))
			{
				const int32 TileX = Cell % Columns;
				const int32 TileY = Cell / Columns;
				Found.push_back({.Kind = *Kind, .From = Cell, .bIsAway = WouldBeAwake(State, TileX, TileY), .Place = MiddleOf(TileX, TileY)});
			}
		}
		for (int32 Index = 1; Index < State.ObjectEnd; ++Index)
		{
			const FObject& O = State.Objects[static_cast<std::size_t>(Index)];
			if (O.Behaviour == EBehaviour::None)
			{
				continue;
			}
			const bool bIsOfLevel = O.Maker == ObjectMaker::Level;
			const int32 Cell = TileOf(O.HomeY) * Columns + TileOf(O.HomeX);
			const bool bIsKnown = bIsOfLevel && std::ranges::binary_search(Cells, Cell);
			if (!IsStillThere(O))
			{
				if (bIsKnown)
				{
					Had.Add(static_cast<std::size_t>(Cell));
				}
				continue;
			}
			if ((bIsKnown && Had.Has(static_cast<std::size_t>(Cell))) || (O.Number == Thing::Devan && HasMachine(State, Index)))
			{
				continue;
			}
			const std::optional<EKind> Kind = bIsKnown && IsCrate(O.Number) ? KindIn(World, State.Events[static_cast<std::size_t>(Cell)]) : KindOf(World, O.Number);
			if (Kind && IsWished(*Kind) && (bIsOfLevel || CountsAnyway(O, *Kind)))
			{
				Found.push_back({.Kind = *Kind, .From = bIsOfLevel ? Cell : -Index, .Object = Index, .Place = {O.X / Pixel, O.Y / Pixel, 0, 0}});
			}
		}
		if (std::ranges::any_of(Found, [](const FThingLeft& Thing) { return Thing.Kind != EKind::Boss; }))
		{
			std::erase_if(Found, [](const FThingLeft& Thing) { return Thing.Kind == EKind::Boss; });
		}
		if (Found.empty() && Wishes.bWaysOut)
		{
			Found = Exits;
		}
	}
}
