#include "Editor/LevelWork.h"

#include <algorithm>
#include <ranges>
#include <type_traits>
#include <utility>

namespace Carrotus::Editor
{
	FLevelWork::FLevelWork(FDrawing InDrawing) : Now(std::move(InDrawing)) {}

	void FLevelWork::Close()
	{
		if (--Opened > 0 || Current.empty())
		{
			return;
		}
		if (Kept > Done && Kept != Never)
		{
			// The way to what was kept is gone.
			Kept = Never;
		}
		Steps.resize(Done);
		Steps.push_back(std::exchange(Current, {}));
		Done = Steps.size();
	}

	void FLevelWork::Add(FChange Change)
	{
		Open();
		Apply(Change, false);
		Current.push_back(std::move(Change));
		Close();
	}

	void FLevelWork::SetTile(std::size_t Index, FCell At, uint32 Tile)
	{
		const FTileLayer& Layer = Now.Layers[Index];
		if (!Layer.Has(At))
		{
			return;
		}
		Open();
		const int32 Every = Layer.bRepeatsX ? Layer.Width : Layer.Across;
		for (std::size_t Place = Layer.PlaceOf(At), End = Layer.PlaceOf({0, At.Y + 1}); Place < End; Place += static_cast<std::size_t>(Every))
		{
			if (Layer.Tiles[Place] != Tile)
			{
				Add(FCellChange{static_cast<int32>(Index), Place, Layer.Tiles[Place], Tile});
			}
		}
		Close();
	}

	void FLevelWork::SetThing(FCell At, uint32 Thing)
	{
		if (Now.PlayLayer().Has(At) && Now.ThingAt(At) != Thing)
		{
			Add(FCellChange{FCellChange::Things, Now.ThingPlace(At), Now.ThingAt(At), Thing});
		}
	}

	void FLevelWork::SetSettings(FLevelSettings Settings)
	{
		if (Settings != Now.Settings)
		{
			Add(FSettingsChange{Now.Settings, std::move(Settings)});
		}
	}

	void FLevelWork::Resize(std::size_t Layer, int32 Width, int32 Height)
	{
		const FTileLayer& Was = Now.Layers[Layer];
		if (Was.IsThere() && Was.Width == Width && Was.Height == Height)
		{
			return;
		}
		FDrawing Next = Now;
		Editor::Resize(Next, Layer, Width, Height);
		const bool bHasThings = Layer == Now.Play;
		Add(FLayerChange{Layer, Was, std::move(Next.Layers[Layer]), bHasThings ? Now.Things : std::vector<uint32>(), bHasThings ? std::move(Next.Things) : std::vector<uint32>()});
	}

	void FLevelWork::SetSource(uint32 Thing, const Episodes::FThingSource& Source) { Now.Sources[Thing] = Source; }

	bool FLevelWork::HasHad(uint32 Thing) const
	{
		const uint32 Kind = Episodes::KindOfCell(Thing);
		const auto IsIn = [Kind](const std::vector<uint32>& Things) { return std::ranges::find(Things, Kind, Episodes::KindOfCell) != Things.end(); };
		const auto Names = [Kind, &IsIn](const FChange& Change)
		{
			if (const auto* const Cell = std::get_if<FCellChange>(&Change))
			{
				return Cell->Layer == FCellChange::Things && (Episodes::KindOfCell(Cell->Was) == Kind || Episodes::KindOfCell(Cell->Is) == Kind);
			}
			const auto* const Layer = std::get_if<FLayerChange>(&Change);
			return Layer != nullptr && (IsIn(Layer->ThingsWere) || IsIn(Layer->ThingsAre));
		};
		return IsIn(Now.Things) || std::ranges::any_of(Current, Names) || std::ranges::any_of(Steps, [&Names](const FStep& Step) { return std::ranges::any_of(Step, Names); });
	}

	void FLevelWork::Apply(const FChange& Change, bool bBack)
	{
		++Versions;
		std::visit(
			[this, bBack](const auto& Each)
			{
				using FKind = std::remove_cvref_t<decltype(Each)>;
				if constexpr (std::is_same_v<FKind, FCellChange>)
				{
					std::vector<uint32>& Cells = Each.Layer == FCellChange::Things ? Now.Things : Now.Layers[static_cast<std::size_t>(Each.Layer)].Tiles;
					Cells[Each.Place] = bBack ? Each.Was : Each.Is;
				}
				else if constexpr (std::is_same_v<FKind, FSettingsChange>)
				{
					Now.Settings = bBack ? Each.Was : Each.Is;
				}
				else
				{
					Now.Layers[Each.Layer] = bBack ? Each.Was : Each.Is;
					if (Each.Layer == Now.Play)
					{
						Now.Things = bBack ? Each.ThingsWere : Each.ThingsAre;
					}
				}
			},
			Change);
	}

	void FLevelWork::Undo()
	{
		if (!CanUndo())
		{
			return;
		}
		const FStep& Step = Steps[--Done];
		std::ranges::for_each(Step | std::views::reverse, [this](const FChange& Change) { Apply(Change, true); });
	}

	void FLevelWork::Redo()
	{
		if (!CanRedo())
		{
			return;
		}
		std::ranges::for_each(Steps[Done++], [this](const FChange& Change) { Apply(Change, false); });
	}
}
