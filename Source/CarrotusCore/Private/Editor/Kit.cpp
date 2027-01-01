#include "Editor/Kit.h"

#include "Editor/Brush.h"
#include "Episodes/ThingSource.h"
#include "Jazz1/Formats/Level.h"
#include "Jazz2/Formats/LevelFile.h"

#include <algorithm>

namespace Carrotus::Editor
{
	namespace
	{
		uint32 MaskOf(const FThingNumber& Number)
		{
			return ((uint32{1} << Number.Bits) - 1) << Number.Shift;
		}
	}

	int32 FThingNumber::Least() const
	{
		return bSigned ? -(1 << (Bits - 1)) : 0;
	}

	int32 FThingNumber::Most() const
	{
		return !Meanings.empty() ? static_cast<int32>(Meanings.size()) - 1 : (1 << (bSigned ? Bits - 1 : Bits)) - 1;
	}

	int32 FThingNumber::In(uint32 Thing) const
	{
		const auto Value = static_cast<int32>((Thing & MaskOf(*this)) >> Shift);
		return bSigned && Value >> (Bits - 1) != 0 ? Value - (1 << Bits) : Value;
	}

	uint32 FThingNumber::Put(uint32 Thing, int32 Value) const
	{
		const auto Is = static_cast<uint32>(std::clamp(Value, Least(), Most()));
		return (Thing & ~MaskOf(*this)) | (Is << Shift & MaskOf(*this));
	}

	int32 FKit::NumberOf(uint32 Tile) const
	{
		return static_cast<int32>(Tile & (Game == EGame::Jazz1 ? Jazz1::Tile::BlockMask : Jazz2::TileWord::NumberMask));
	}

	bool FKit::IsFlipped(uint32 Tile) const
	{
		return Game == EGame::Jazz2 && (Tile & Jazz2::TileWord::Flipped) != 0;
	}

	uint32 FKit::Flipped(uint32 Tile) const
	{
		return Game == EGame::Jazz2 ? Tile ^ Jazz2::TileWord::Flipped : Tile;
	}

	const FKitTile* FKit::TileOf(uint32 Tile) const
	{
		const auto Number = static_cast<std::size_t>(NumberOf(Tile));
		return Number < Tiles.size() && Tiles[Number].Picture.IsThere() ? &Tiles[Number] : nullptr;
	}

	const FThingKind* FKit::KindOf(uint32 Thing) const
	{
		const uint32 Number = Game == EGame::Jazz1 || Episodes::IsOfFirstGame(Thing) ? Episodes::KindOfCell(Thing) : Thing & Jazz2::EventWord::NumberMask;
		const auto Latest = std::find_if(Brought.rbegin(), Brought.rend(), [Number](const std::shared_ptr<const FThingKind>& Kind) { return Kind->Number == Number; });
		if (Latest != Brought.rend())
		{
			return Latest->get();
		}
		const auto Found = std::ranges::find(Things, Number, &FThingKind::Number);
		return Found != Things.end() ? &*Found : nullptr;
	}

	void FKit::SortThings()
	{
		std::ranges::stable_sort(Things, {}, [](const FThingKind& Thing) { return std::pair(Thing.Group, !Thing.Picture.IsThere() && Thing.Number != StartThing); });
	}
}
