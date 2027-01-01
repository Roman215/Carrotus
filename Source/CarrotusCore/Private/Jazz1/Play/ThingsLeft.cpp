#include "Jazz1/Play/ThingsLeft.h"

#include "Jazz1/Formats/Blocks.h"
#include "Jazz1/Play/Objects.h"
#include "Jazz1/Play/Waking.h"

#include <algorithm>
#include <array>
#include <optional>

namespace Carrotus::Jazz1
{
	namespace
	{
		using EKind = FThingLeft::EKind;

		/** What an event of a level is to its sums; nothing for most. */
		std::optional<EKind> CountsAs(const FEvent& Event)
		{
			// The levels' own counts leave out what takes a hundred hits or more: thorns, and other things that only look alive.
			constexpr int8 ForEver = 100;
			if (Event.Behaviour == ObjectBehaviour::BreakingBlock)
			{
				return std::nullopt;
			}
			if (Event.Kind == ObjectKind::Boss || Event.Behaviour == ObjectBehaviour::OfBlocks)
			{
				return EKind::Boss;
			}
			if (Event.Kind == ObjectKind::Item)
			{
				return EKind::Item;
			}
			return Event.Kind == ObjectKind::Enemy && Event.Health > 0 && Event.Health < ForEver ? std::optional(EKind::Enemy) : std::nullopt;
		}

		/** Which of the kinds that are wished for the level still wants for a full count. */
		struct FWanted
		{
			FWanted(const FLevel& Level, const FPlayState& S, const FGuideWishes& Wishes)
			{
				int32 Kills = 0;
				int32 Items = 0;
				for (int32 Index = 0; Index < S.PlayerCount; ++Index)
				{
					Kills += S.Of(Index).Player.Kills;
					Items += S.Of(Index).Player.Items;
				}
				bEnemies = Wishes.bEnemies && Kills < Level.Enemies[std::min<std::size_t>(static_cast<std::size_t>(S.Difficulty), 2)];
				bItems = Wishes.bItems && Items < Level.Items;
			}

			bool Has(EKind Kind) const { return Kind == EKind::Item ? bItems : bEnemies; }

			bool bEnemies;
			bool bItems;
		};

		/** What is looked for, by the numbers of the level's events. */
		using FKinds = std::array<std::optional<EKind>, LastWakingEvent + 1>;

		std::size_t EventOf(uint16 Word)
		{
			return (Word & Tile::EventMask) >> 8;
		}

		const FObject* FindAwake(const FPlayState& S, std::size_t Tile, uint8 Event)
		{
			for (std::size_t Index = 0; Index < S.Objects.size(); ++Index)
			{
				const FObject& Object = S.Objects[Index];
				if (S.ObjectUsed[Index] != 0 && Object.Number == Event && GridIndex(Object.TileX, Object.TileY) == Tile)
				{
					return &Object;
				}
			}
			return nullptr;
		}

		/** As it is when it wakes. */
		FObject Asleep(const FPlayWorld& World, std::size_t Tile, const FEvent& Event)
		{
			FObject Object;
			static_cast<FEvent&>(Object) = Event;
			Object.X = static_cast<int16>(Tile / LevelRows * (FBlocks::Size / PixelsPerColumn));
			Object.Y = static_cast<int16>((Tile % LevelRows + 1) * FBlocks::Size - World.Level.Animations[Event.AnimationLeft].Height);
			return Object;
		}

		void Add(const FPlayWorld& World, const FObject& Object, FThingLeft Thing, std::vector<FThingLeft>& Found)
		{
			const std::optional<FBox> Box = PictureOf(World, Object);
			// A few have no picture at first.
			Thing.Box = Box && !Box->IsEmpty() ? *Box : FBox{Thing.Tile / LevelRows * FBlocks::Size, Thing.Tile % LevelRows * FBlocks::Size, FBlocks::Size, FBlocks::Size};
			Found.push_back(Thing);
		}

		/** All of these kinds that the level's tiles still have. */
		void FindOnTiles(const FPlayWorld& World, const FPlayState& S, const FKinds& Kinds, std::vector<FThingLeft>& Found)
		{
			for (std::size_t Tile = 0; Tile < S.Grid.size(); ++Tile)
			{
				const std::size_t Number = EventOf(S.Grid[Tile]);
				// What has been awake for the last time is gone.
				if (Number >= Kinds.size() || !Kinds[Number] || S.Awake[Tile] > 1)
				{
					continue;
				}
				const auto Event = static_cast<uint8>(Number);
				const FObject* const Awake = S.Awake[Tile] != 0 ? FindAwake(S, Tile, Event) : nullptr;
				Add(World, Awake != nullptr ? *Awake : Asleep(World, Tile, S.Events[Number]), {*Kinds[Number], static_cast<uint16>(Tile), Awake != nullptr, {}}, Found);
			}
		}
	}

	bool IsCounted(const FEvent& Event)
	{
		const std::optional<EKind> Kind = CountsAs(Event);
		return Kind == EKind::Item || Kind == EKind::Enemy;
	}

	bool IsBoss(const FEvent& Event) { return CountsAs(Event) == EKind::Boss; }

	void FindThingsLeft(const FPlayWorld& World, const FPlayState& S, const FGuideWishes& Wishes, std::vector<FThingLeft>& Found)
	{
		Found.clear();
		const FWanted Wanted(World.Level, S, Wishes);
		FKinds Kinds;
		for (std::size_t Number = 1; Number < Kinds.size(); ++Number)
		{
			const std::optional<EKind> Kind = CountsAs(World.Level.Events[Number]);
			Kinds[Number] = Kind && Wanted.Has(*Kind) && IsThere(S.Difficulty, S.Events[Number]) ? Kind : std::nullopt;
		}
		FindOnTiles(World, S, Kinds, Found);
		// Shot open, an item lies there without its tile knowing of it.
		for (std::size_t Index = 0; Wanted.bItems && Index < S.Objects.size(); ++Index)
		{
			const FObject& Object = S.Objects[Index];
			const std::size_t Tile = GridIndex(Object.TileX, Object.TileY);
			if (S.ObjectUsed[Index] != 0 && Object.Kind == ObjectKind::Item && EventOf(S.Grid[Tile]) == 0)
			{
				Add(World, Object, {EKind::Item, static_cast<uint16>(Tile), true, {}}, Found);
			}
		}
		if (std::ranges::any_of(Found, [](const FThingLeft& Thing) { return Thing.Kind != EKind::Boss; }))
		{
			std::erase_if(Found, [](const FThingLeft& Thing) { return Thing.Kind == EKind::Boss; });
		}
	}

	void FindWaysOut(const FPlayWorld& World, const FPlayState& S, std::vector<FThingLeft>& Found)
	{
		Found.clear();
		FKinds Kinds;
		const auto IsSign = [&](uint16 Word) {
			const std::size_t Number = EventOf(Word);
			return Number != 0 && Number < Kinds.size() && S.Events[Number].Kind == ObjectKind::EndSign;
		};
		const bool bHasSign = std::ranges::any_of(S.Grid, IsSign);
		for (std::size_t Number = 1; Number < Kinds.size(); ++Number)
		{
			const FEvent& Event = S.Events[Number];
			if (!IsThere(S.Difficulty, Event))
			{
				continue;
			}
			if (Event.Kind == ObjectKind::EndSign || Event.Kind == ObjectKind::Exit)
			{
				Kinds[Number] = EKind::Exit;
			}
			else if (!bHasSign && CountsAs(World.Level.Events[Number]) == EKind::Boss)
			{
				Kinds[Number] = EKind::Boss;
			}
		}
		FindOnTiles(World, S, Kinds, Found);
	}
}
