#include "Editor/Palettes.h"

#include <algorithm>
#include <string>

namespace Carrotus::Editor
{
	namespace
	{
		constexpr int32 PictureHeight = 42;
		constexpr int32 CellHeight = PictureHeight + 14;
		constexpr int32 NumberHeight = 32;
		constexpr int32 HeadHeight = 22;

		void PaintPicture(const FPaletteContext& C, const FThingKind& Thing, const FBox& Box)
		{
			FUiPainter& Painter = C.Ui.Painter();
			if (Thing.Number == StartThing)
			{
				Painter.Icon(EIcon::Start, Box.X + (Box.Width - IconSize) / 2, Box.Y + (Box.Height - IconSize) / 2);
				return;
			}
			const FKitImages::FImage& Image = C.Images.Thing(Thing);
			if (Image.Image == FFrameItem::None)
			{
				Painter.Fill({Box.X + Box.Width / 2 - 20, Box.Y + 8, 40, Box.Height - 14}, Shade::PanelDark);
				C.Ui.TextInMiddle(Thing.Label[0], {Box.X, Box.Y + 10, Box.Width, 12}, Shade::Cream);
				C.Ui.TextInMiddle(Thing.Label[1], {Box.X, Box.Y + 21, Box.Width, 12}, Shade::Cream);
				return;
			}
			// Its middle, where it is larger than the place for it.
			const int32 Width = std::min(Thing.Picture.Width, Box.Width);
			const int32 Height = std::min(Thing.Picture.Height, Box.Height);
			const FBox Source{(Thing.Picture.Width - Width) / 2, (Thing.Picture.Height - Height) / 2, Width, Height};
			Painter.Image(Image.Image, Box.X + (Box.Width - Width) / 2, Box.Y + (Box.Height - Height) / 2, Image.Ink, Source);
		}

		/** The word that can be changed: of the thing in the level that was touched, or of the one in hand. */
		uint32 WordInHand(const FPaletteContext& C, const FDrawing& Drawing)
		{
			return C.View.Chosen ? ThingIn(Drawing, *C.View.Chosen) : C.View.Thing;
		}
	}

	void FThingPalette::StepSource(const FPaletteContext& C, FBox& Box)
	{
		constexpr int32 Height = 18;
		// Levels of the second game are brought the first's alone.
		const bool bIsSecond = C.Kit.Game == EGame::Jazz2;
		if (bIsSecond && !bHasFirstGame)
		{
			return;
		}
		const std::string Whose = C.View.Shelf != nullptr ? "Of " + C.View.Shelf->Name : std::string("Of This Level");
		const std::string_view Hint = bIsSecond ? "Things of the worlds of Jazz Jackrabbit" : "Things of other worlds, or of Jazz Jackrabbit 2";
		if (C.Ui.Button({Box.X, Box.Y, Box.Width, Height}, {.Icon = EIcon::Planet, .Text = Whose, .Hint = Hint, .bOn = C.View.Shelf != nullptr}))
		{
			AskWorld(C);
		}
		Box = {Box.X, Box.Y + Height + 2, Box.Width, Box.Height - Height - 2};
	}

	void FThingPalette::StepGroups(const FPaletteContext& C, FBox& Box) const
	{
		constexpr int32 LeastWidth = 50;
		constexpr int32 Height = 16;
		constexpr auto Count = static_cast<int32>(ThingGroupNames.size());
		const int32 Across = std::clamp(Box.Width / LeastWidth, 1, (Count + 1) / 2);
		const int32 Width = Box.Width / Across;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const auto Group = static_cast<EThingGroup>(Index);
			const FBox Button{Box.X + Index % Across * Width, Box.Y + Index / Across * (Height + 1), Width - 1, Height};
			if (C.Ui.Button(Button, {.Text = ThingGroupNames[static_cast<std::size_t>(Index)], .bOn = C.View.Group == Group}))
			{
				C.View.Group = Group;
				C.View.ThingScroll = {};
			}
		}
		const int32 Used = (Count + Across - 1) / Across * (Height + 1) + 2;
		Box = {Box.X, Box.Y + Used, Box.Width, Box.Height - Used};
	}

	void FThingPalette::AskWorld(const FPaletteContext& C)
	{
		const FThingShelf* const Shelf = C.View.Shelf.get();
		std::vector<FListDialog::FLine> Lines{{.Text = "This level"}};
		int32 Now = 0;
		for (const FLendingWorld& World : Lender.Worlds(C.Kit.Game))
		{
			Now = Shelf != nullptr && !World.Levels.empty() && World.Name == Shelf->Name ? static_cast<int32>(Lines.size()) : Now;
			Lines.push_back({.Text = World.Name, .Beside = World.Episode, .bIsHead = World.Levels.empty()});
		}
		Worlds.Open(0, "Whose Things", std::move(Lines), Now);
	}

	void FThingPalette::StepWorlds(FUi& Ui, FOpenLevel& Level)
	{
		if (const std::optional<int32> Answer = Worlds.Step(Ui))
		{
			Level.View.Shelf = *Answer == 0 ? nullptr : Lender.ShelfOf(Lender.Worlds(Level.Kit->Game)[static_cast<std::size_t>(*Answer - 1)], Level.Model);
			Level.View.ThingScroll = {};
		}
	}

	void FThingPalette::Gather(const FOpenLevel& Level)
	{
		Offers.clear();
		const EThingGroup Group = Level.View.Group;
		if (Level.View.Shelf != nullptr)
		{
			for (const FThingShelf::FEntry& Entry : Level.View.Shelf->Entries)
			{
				Entry.Kind->Group == Group ? Offers.push_back({Entry.Kind.get(), &Entry}) : void();
			}
			return;
		}
		for (const FThingKind& Kind : Level.Kit->Things)
		{
			Kind.Group == Group ? Offers.push_back({&Kind, nullptr}) : void();
		}
		// Those from elsewhere that it has are its own as well.
		for (const std::shared_ptr<const FThingKind>& Kind : Level.Kit->Brought)
		{
			const bool bIsUsed = Kind->Group == Group && Level.Kit->KindOf(Kind->Number) == Kind.get() && Level.Work.HasHad(Kind->Number);
			bIsUsed ? Offers.push_back({Kind.get(), nullptr}) : void();
		}
	}

	bool FThingPalette::IsInHand(const FPaletteContext& C, const FOpenLevel& Level, const FOffer& Offer) const
	{
		if (C.View.Chosen)
		{
			return false;
		}
		if (Offer.Entry == nullptr || Offer.Entry->IsOfSecondGame())
		{
			const FThingKind* const InHand = C.Kit.KindOf(C.View.Thing);
			return InHand != nullptr && InHand->Number == Offer.Kind->Number;
		}
		const Episodes::FThingSources& Sources = Level.Work.Drawing().Sources;
		const std::optional<uint32> Number = Episodes::SourceIn(C.View.Thing, C.Kit.Game);
		const auto Source = Number ? Sources.find(*Number) : Sources.end();
		return Source != Sources.end() && Source->second == Offer.Entry->Source;
	}

	bool FThingPalette::Step(const FPaletteContext& C, FOpenLevel& Level, const FBox& Whole)
	{
		constexpr int32 LeastWidth = 78;
		FUi& Ui = C.Ui;
		FBox Box = Whole;
		bool bIsHad = true;
		StepSource(C, Box);
		StepGroups(C, Box);
		Gather(Level);
		const auto Count = static_cast<int32>(Offers.size());
		const int32 Across = std::max((Box.Width - FUi::BarWidth) / LeastWidth, 1);
		const int32 Width = (Box.Width - FUi::BarWidth - 3) / Across;
		Ui.Field(Box);
		const FBox Inner{Box.X + 1, Box.Y + 1, Box.Width - 2, Box.Height - 2};
		const FBox Shown = Ui.ScrollArea("thing bar", Inner, C.View.ThingScroll, (Count + Across - 1) / Across * CellHeight, CellHeight);
		const int32 Top = C.View.ThingScroll.At;
		FUiPainter& Painter = Ui.Painter();
		Painter.Push(Shown);
		for (int32 Index = Top / CellHeight * Across; Index < std::min(Count, ((Top + Shown.Height) / CellHeight + 1) * Across); ++Index)
		{
			const FOffer& Offer = Offers[static_cast<std::size_t>(Index)];
			const FThingKind& Thing = *Offer.Kind;
			const FBox Cell{Shown.X + Index % Across * Width, Shown.Y + Index / Across * CellHeight - Top, Width, CellHeight};
			const bool bIsInHand = IsInHand(C, Level, Offer);
			const bool bIsOver = Ui.IsOver(Cell);
			if (bIsInHand || bIsOver)
			{
				Painter.Fill({Cell.X + 1, Cell.Y + 1, Cell.Width - 2, Cell.Height - 2}, bIsInHand ? Shade::OrangeDark : Shade::PanelDark);
			}
			PaintPicture(C, Thing, {Cell.X + 2, Cell.Y + 2, Cell.Width - 4, PictureHeight - 2});
			Ui.TextInMiddle(Thing.Name, {Cell.X + 2, Cell.Y + PictureHeight + 1, Cell.Width - 4, 10}, bIsInHand ? Shade::White : Shade::Light);
			Ui.Hint(Cell, Thing.Note.empty() ? Thing.Name : Thing.Name + ": " + Thing.Note);
			if (Ui.IsClicked(Cell))
			{
				const std::optional<uint32> Number = Offer.Entry != nullptr ? Lender.Bring(*Offer.Entry, Level) : std::optional(Thing.Number);
				bIsHad = Number.has_value();
				if (!bIsHad)
				{
					break;
				}
				C.View.Thing = *Number | Thing.Usual;
				C.View.Chosen.reset();
				C.View.Tool = C.View.Tool == ETool::Box ? ETool::Box : ETool::Brush;
			}
		}
		Painter.Pop();
		return bIsHad;
	}

	int32 HeightOfThing(const FPaletteContext& C, const FDrawing& Drawing)
	{
		const FThingKind* const Kind = C.Kit.KindOf(WordInHand(C, Drawing));
		return HeadHeight + (Kind != nullptr ? static_cast<int32>(Kind->Numbers.size() + 1) / 2 * NumberHeight : 0);
	}

	void StepThing(const FPaletteContext& C, FLevelWork& Work, const FBox& Box)
	{
		FUi& Ui = C.Ui;
		const uint32 Thing = WordInHand(C, Work.Drawing());
		const FThingKind* const Kind = C.Kit.KindOf(Thing);
		int32 Right = Box.X + Box.Width;
		if (C.View.Chosen && Thing != StartThing)
		{
			Right -= FUi::ButtonHeight;
			if (Ui.Button({Right, Box.Y, FUi::ButtonHeight, FUi::ButtonHeight}, {.Icon = EIcon::Trash, .Hint = "Take it out of the level"}))
			{
				PutThing(Work, *C.View.Chosen, 0);
				C.View.Chosen.reset();
				return;
			}
			Right -= FUi::ButtonHeight + 2;
			if (Ui.Button({Right, Box.Y, FUi::ButtonHeight, FUi::ButtonHeight}, {.Icon = EIcon::Copy, .Hint = "Paint with one just like it"}))
			{
				C.View.Thing = Thing;
				C.View.Chosen.reset();
				return;
			}
		}
		const std::string Name = Kind != nullptr ? Kind->Name : Thing != 0 ? "Event " + std::to_string(Thing) : std::string("Nothing in hand");
		const std::string Told = (C.View.Chosen ? "In the level: " : "") + Name + (Kind != nullptr && !Kind->Note.empty() ? ", " + Kind->Note : "");
		Ui.Text(Ui.Painter().Fitting(Told, Right - Box.X - 6), Box.X + 2, Box.Y + 6, C.View.Chosen ? Shade::OrangeLight : Shade::White);
		if (Kind == nullptr)
		{
			return;
		}
		const int32 Width = Box.Width / 2;
		uint32 Now = Thing;
		for (std::size_t Index = 0; Index < Kind->Numbers.size(); ++Index)
		{
			const FThingNumber& Number = Kind->Numbers[Index];
			const FBox Cell{Box.X + static_cast<int32>(Index % 2) * Width, Box.Y + HeadHeight + static_cast<int32>(Index / 2) * NumberHeight, Width - 3, NumberHeight};
			Ui.Text(Ui.Painter().Fitting(Number.Name, Cell.Width), Cell.X + 1, Cell.Y, Shade::Light);
			const int32 Value = Number.In(Now);
			const bool bHasMeaning = Value >= 0 && static_cast<std::size_t>(Value) < Number.Meanings.size();
			const std::string_view Shown = bHasMeaning ? std::string_view(Number.Meanings[static_cast<std::size_t>(Value)]) : std::string_view();
			Now = Number.Put(Now, Ui.Stepper({Cell.X, Cell.Y + 11, Cell.Width, 17}, Value, Number.Least(), Number.Most(), Shown));
		}
		if (Now != Thing && C.View.Chosen)
		{
			PutThing(Work, *C.View.Chosen, Now);
		}
		else if (Now != Thing)
		{
			C.View.Thing = Now;
		}
	}
}
