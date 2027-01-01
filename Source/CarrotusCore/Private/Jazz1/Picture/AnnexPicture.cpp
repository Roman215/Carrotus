#include "Jazz1/Picture/AnnexPicture.h"

#include "Jazz1/Picture/PictureContext.h"
#include "Jazz1/Picture/PlayerColours.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		/** Four views are put together into one frame, which counts its sets up to 255. */
		constexpr std::size_t MostSetsOfView = 63;
	}

	void FAnnexPicture::Set(const FLevel& Level, const FPlayState& State, IAnnex* NewAnnex, FImageSheet* NewSheet, const FPlayerColours& Players)
	{
		Annex = NewAnnex;
		Sheet = NewSheet;
		OfPlayers = &Players;
		bHasWater = Level.HasWater();
		Sets.clear();
		if (Annex == nullptr)
		{
			return;
		}
		Dry.SetOthers(Annex->Colours());
		Wet.SetInWater(Level, Annex->Colours());
		ForEach(
			[&](FPlayColours& Colours)
			{
				Colours.Begin(Level, State, {}, {});
				Colours.EndFade();
			});
	}

	void FAnnexPicture::Add(FFrame& Frame, uint8 Set, bool bIsFirst) const
	{
		FWholeSet& Whole = Frame.WholeSets.emplace_back();
		Whole.Dry = static_cast<uint8>(Frame.Colours.size());
		Whole.Wet = Whole.Dry;
		Frame.Colours.push_back(Annex->Painted(Set, Dry.Shown()));
		if (bHasWater)
		{
			Whole.Wet = static_cast<uint8>(Frame.Colours.size());
			Frame.Colours.push_back(Annex->Painted(Set, Wet.Shown()));
		}
		Whole.InGlass = static_cast<uint8>((bIsFirst ? Whole.Dry : Sets.front().Number) + SetsOfOne());
		if (bIsFirst)
		{
			Frame.Colours.push_back(OfPlayers->InGlass(Frame.Colours.front()));
		}
	}

	uint8 FAnnexPicture::Find(FFrame& Frame, uint8 Set)
	{
		const auto Known = std::ranges::find(Sets, Set, &FInFrame::Set);
		if (Known != Sets.end())
		{
			return Known->Number;
		}
		if (!Sets.empty() && Frame.Colours.size() + SetsOfOne() > MostSetsOfView)
		{
			return Sets.front().Number;
		}
		const auto Number = static_cast<uint8>(Frame.Colours.size());
		Add(Frame, Set, Sets.empty());
		Sets.push_back({Set, Number});
		return Number;
	}

	void FAnnexPicture::ShowIn(FFrame& Frame) const
	{
		for (const FInFrame& Each : Sets)
		{
			Add(Frame, Each.Set, &Each == &Sets.front());
		}
	}

	void FAnnexPicture::Show(const FPictureContext& C)
	{
		constexpr uint8 Plain = 0;
		if (Annex == nullptr)
		{
			return;
		}
		// It comes first, as what there is no room for any more takes it instead.
		Find(C.Frame, Plain);
		const std::size_t First = C.Frame.Items.size();
		Annex->Show(*Sheet, {C.State.Turn, C.ViewLeft(), C.ViewTop(), C.World.ViewWidth, C.RowsInSight()}, C.Frame.Items);
		for (FFrameItem& Item : std::span(C.Frame.Items).subspan(First))
		{
			Item.Layer = PlayLayer::InLevel;
			Item.Ink.Colours = Find(C.Frame, Item.Ink.Colours);
		}
	}
}
