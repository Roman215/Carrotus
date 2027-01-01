#include "Support/StepsBetween.h"

#include "Presentation/FrameLayout.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <format>
#include <iterator>

namespace Carrotus::Tests
{
	namespace
	{
		constexpr int32 FarAway = 1 << 20;

		bool Hides(const FFrameItem& Item)
		{
			return (Item.Kind == EFrameItem::Image || Item.Kind == EFrameItem::Strip || Item.Kind == EFrameItem::Fill) && Item.Ink.Below == 0;
		}

		uint64 ThingOf(const FFrameItem& Item)
		{
			return (uint64{Item.Layer} + 1) << 32 | Item.Key;
		}

		struct FPlace
		{
			int32 X = 0;
			int32 Y = 0;
		};

		/** Which item each pixel of the display shows, counted from 1. */
		struct FItemsSeen
		{
			int32 Width = 0;
			int32 Height = 0;
			std::vector<int32> Items;
			/** The colour set and the number in it. */
			std::vector<uint16> Colours;
			/** What each item is, from step to step: a thing by its key, all that stands in a layer the same. */
			std::vector<uint64> Things;

			FItemsSeen(FFrame Now, const FFrame* Then, double Alpha, const FImageSheet& Sheet, FPixelScale Scale)
				: Width(Now.Width * Scale.X)
				, Height(Now.Height * Scale.Y)
				, Items(static_cast<std::size_t>(Width * Height))
				, Colours(Items.size())
				, Things{0}
			{
				std::ranges::transform(Now.Items, std::back_inserter(Things), ThingOf);
				std::vector<uint8> Sets;
				std::ranges::transform(Now.Items, std::back_inserter(Sets), [](const FFrameItem& Item) { return Item.Ink.Colours; });
				for (std::size_t Index = 0; Index < Now.Items.size(); ++Index)
				{
					FFrameItem& Item = Now.Items[Index];
					Item.OffsetX += Hides(Item) ? 0 : FarAway;
					// These parts of an ink go along untouched and say nothing about where the item is.
					Item.Ink.Colours = static_cast<uint8>(Index + 1);
					Item.Ink.Own = static_cast<uint8>((Index + 1) >> 8);
					Item.Ink.Shines = static_cast<uint8>((Index + 1) >> 16);
				}
				FFrameLayout Layout;
				Layout.LayOut(Now, Then, Alpha, Sheet, Scale);
				for (const FFrameQuad& Quad : Layout.AllQuads())
				{
					Draw(Quad, Sheet, Sets);
				}
			}

			void Draw(const FFrameQuad& Quad, const FImageSheet& Sheet, const std::vector<uint8>& Sets)
			{
				const int32 Number = Quad.Ink.Colours | Quad.Ink.Own << 8 | Quad.Ink.Shines << 16;
				const bool bIsSolid = Quad.Ink.Keep == 0 && Quad.Ink.ClearFrom > Quad.Ink.ClearTo;
				for (int32 Row = 0; Row < Quad.Box.Height; ++Row)
				{
					const auto Line = static_cast<std::size_t>((Quad.Box.Y + Row) * Width + Quad.Box.X);
					for (int32 Column = 0; Column < Quad.Box.Width; ++Column)
					{
						const uint8 Pixel = bIsSolid ? uint8{0} : Sheet.At((Quad.U + Column * Quad.StepU) / Quad.Scale.X, (Quad.V + Row) / Quad.Scale.Y);
						if (bIsSolid || !Quad.Ink.IsClear(Pixel))
						{
							const std::size_t At = Line + static_cast<std::size_t>(Column);
							Items[At] = Number;
							Colours[At] = static_cast<uint16>(Sets[static_cast<std::size_t>(Number - 1)] << 8 | Quad.Ink.Of(Pixel));
						}
					}
				}
			}

			bool IsIn(int32 X, int32 Y) const { return X >= 0 && Y >= 0 && X < Width && Y < Height; }

			/** Whether an item is seen there or so far beside it: places are rounded, and gaps in what lies over it move. */
			bool IsSeen(uint64 Thing, int32 X, int32 Y, FPlace Reach = {1, 1}) const
			{
				for (int32 AtY = std::max(Y - Reach.Y, 0); AtY <= std::min(Y + Reach.Y, Height - 1); ++AtY)
				{
					for (int32 AtX = std::max(X - Reach.X, 0); AtX <= std::min(X + Reach.X, Width - 1); ++AtX)
					{
						if (Things[static_cast<std::size_t>(Items[static_cast<std::size_t>(AtY * Width + AtX)])] == Thing)
						{
							return true;
						}
					}
				}
				return false;
			}
		};

		struct FPlaceOnDisplay
		{
			double X = 0;
			double Y = 0;
		};

		FPixelScale ScaleOf(const FFrameLayer& Layer, FPixelScale OfFrame)
		{
			return Layer.HasOwnScale() ? Layer.Scale : OfFrame;
		}

		FPlaceOnDisplay PlaceOf(double X, double Y, double LayerX, double LayerY, const FFrameLayer& Layer, int32 Parts, FPixelScale OfFrame)
		{
			const FPixelScale Scale = ScaleOf(Layer, OfFrame);
			const FPixelScale OfWindow = Layer.HasOwnScale() ? FPixelScale{} : OfFrame;
			return {Layer.Window.X * OfWindow.X + (X - LayerX) * Scale.X / Parts, Layer.Window.Y * OfWindow.Y + (Y - LayerY) * Scale.Y / Parts};
		}

		std::string NameOf(const FFrameItem& Item, const FImageSheet& Sheet)
		{
			if (Item.Image == FFrameItem::None)
			{
				return std::format("fill {}x{}", Item.Source.Width, Item.Source.Height);
			}
			const FImageSheet::FPlace& Place = Sheet.Place(Item.Image);
			return std::format("image {} ({}x{}){}", Item.Image, Place.Width, Place.Height, Item.Key != 0 ? std::format(" key {:x}", Item.Key) : "");
		}

		using FStanding = std::tuple<int32, int32, int32, int32, int32>;

		/** What stands still is told by its place. */
		std::map<FStanding, int32> AllStanding(const FFrame& Frame)
		{
			std::map<FStanding, int32> Found;
			for (std::size_t Index = 0; Index < Frame.Items.size(); ++Index)
			{
				const FFrameItem& Item = Frame.Items[Index];
				if (Item.Key == 0)
				{
					Found.insert_or_assign({Item.Layer, Item.X, Item.Y, Item.OffsetX, Item.OffsetY}, static_cast<int32>(Index));
				}
			}
			return Found;
		}
	}

	void FStepsBetween::Add(EFault Fault, int32 Layer, const std::string& What, int32 Step, const std::string& Where)
	{
		FFault& Found = Faults[{Fault, Layer, What}];
		++Found.Count;
		Found.InLatest = Found.LatestStep == Step ? Found.InLatest + 1 : 1;
		Found.LatestStep = Step;
		if (Found.InLatest > Found.Most)
		{
			Found.Most = Found.InLatest;
			Found.Example = Where;
		}
	}

	void FStepsBetween::Look(const IGameShell& Game, int32 Step)
	{
		const FFrame& Now = Game.Latest();
		const FFrame* const Then = Game.Previous();
		if (Then == nullptr || Then->Layers.size() != Now.Layers.size() || Then->Width != Now.Width || Then->Height != Now.Height)
		{
			Moves.clear();
			return;
		}
		LookAtKeys(Game, Now, *Then, Step);
		LookForFlashes(Game, Now, *Then, 0.5, Step);
	}

	void FStepsBetween::LookForFlashes(const IGameShell& Game, const FFrame& Now, const FFrame& Then, double Alpha, int32 Step)
	{
		const FImageSheet& Sheet = Game.Sheet();
		const FPixelScale Scale = Game.Scale();
		const FItemsSeen Before(Then, nullptr, 1.0, Sheet, Scale);
		const FItemsSeen Between(Now, &Then, Alpha, Sheet, Scale);
		const FItemsSeen After(Now, nullptr, 1.0, Sheet, Scale);
		FThingsByKey Things;
		Things.Fill(Then);

		struct FWays
		{
			bool bIsKnown = false;
			int32 BackX = 0;
			int32 BackY = 0;
			int32 OnX = 0;
			int32 OnY = 0;
		};
		std::vector<FWays> Ways(Now.Items.size() + 1);
		const auto WaysOf = [&](int32 Number)
		{
			FWays& Way = Ways[static_cast<std::size_t>(Number)];
			if (Way.bIsKnown)
			{
				return Way;
			}
			Way.bIsKnown = true;
			const FFrameItem& Item = Now.Items[static_cast<std::size_t>(Number - 1)];
			const FFrameItem* const Moved = Things.Before(Item);
			const FFrameLayer& Layer = Now.Layers[Item.Layer];
			const FFrameLayer& Earlier = Then.Layers[Item.Layer];
			const int32 Parts = Now.PartsOfPixel;
			const bool bLayerMoved = Earlier.Scale == Layer.Scale && IsStepAway(Earlier.X, Layer.X, Parts) && IsStepAway(Earlier.Y, Layer.Y, Parts);
			const FFrameLayer& From = bLayerMoved ? Earlier : Layer;
			const FFrameItem& Start = Moved != nullptr ? *Moved : Item;
			const FPlaceOnDisplay There = PlaceOf(Start.X + (static_cast<double>(Item.X) - Start.X) * Alpha, Start.Y + (static_cast<double>(Item.Y) - Start.Y) * Alpha,
				From.X + (static_cast<double>(Layer.X) - From.X) * Alpha, From.Y + (static_cast<double>(Layer.Y) - From.Y) * Alpha, Layer, Parts, Scale);
			const FPlaceOnDisplay Then2 = PlaceOf(Start.X, Start.Y, Earlier.X, Earlier.Y, Earlier, Parts, Scale);
			const FPlaceOnDisplay Now2 = PlaceOf(Item.X, Item.Y, Layer.X, Layer.Y, Layer, Parts, Scale);
			Way.BackX = static_cast<int32>(std::lround(Then2.X - There.X));
			Way.BackY = static_cast<int32>(std::lround(Then2.Y - There.Y));
			Way.OnX = static_cast<int32>(std::lround(Now2.X - There.X));
			Way.OnY = static_cast<int32>(std::lround(Now2.Y - There.Y));
			return Way;
		};

		for (int32 Y = 0; Y < Between.Height; ++Y)
		{
			for (int32 X = 0; X < Between.Width; ++X)
			{
				const int32 Number = Between.Items[static_cast<std::size_t>(Y * Between.Width + X)];
				if (Number == 0)
				{
					continue;
				}
				const FFrameItem& Item = Now.Items[static_cast<std::size_t>(Number - 1)];
				if (Item.Kind == EFrameItem::Strip)
				{
					continue;
				}
				const FWays Way = WaysOf(Number);
				const uint64 Thing = Between.Things[static_cast<std::size_t>(Number)];
				const FFrameLayer& Layer = Now.Layers[Item.Layer];
				const FPixelScale OfWindow = Layer.HasOwnScale() ? FPixelScale{} : Scale;
				const FBox Window{Layer.Window.X * OfWindow.X, Layer.Window.Y * OfWindow.Y, Layer.Window.Width * OfWindow.X, Layer.Window.Height * OfWindow.Y};
				const auto IsInWindow = [&](int32 AtX, int32 AtY)
				{ return AtX > Window.X && AtY > Window.Y && AtX < Window.X + Window.Width - 1 && AtY < Window.Y + Window.Height - 1 && Between.IsIn(AtX, AtY); };
				const bool bWasSeen = !IsInWindow(X + Way.BackX, Y + Way.BackY) || Before.IsSeen(Thing, X + Way.BackX, Y + Way.BackY);
				if (bWasSeen || !IsInWindow(X + Way.OnX, Y + Way.OnY) || After.IsSeen(Thing, X + Way.OnX, Y + Way.OnY))
				{
					continue;
				}
				const auto At = static_cast<std::size_t>((Y + Way.OnY) * After.Width + X + Way.OnX);
				const int32 HiddenBy = After.Items[At];
				const FWays Hider = HiddenBy != 0 ? WaysOf(HiddenBy) : FWays{};
				const FPlace Reach{std::abs(Way.OnX - Hider.OnX) + 1, std::abs(Way.OnY - Hider.OnY) + 1};
				if (After.Colours[At] == Between.Colours[static_cast<std::size_t>(Y * Between.Width + X)] || After.IsSeen(Thing, X + Way.OnX, Y + Way.OnY, Reach)
					|| Before.IsSeen(Thing, X + Way.BackX, Y + Way.BackY, Reach))
				{
					continue;
				}
				const std::string By = HiddenBy == 0 ? "nothing" : NameOf(Now.Items[static_cast<std::size_t>(HiddenBy - 1)], Sheet) + std::format(" of layer {}", Now.Items[static_cast<std::size_t>(HiddenBy - 1)].Layer);
				Add(EFault::Flashes, Item.Layer, Item.Key != 0 ? "a thing" : "what stands", Step, std::format("step {} at {},{} of {}x{}: {} behind {}", Step, X, Y, Between.Width, Between.Height, NameOf(Item, Sheet), By));
			}
		}
	}

	void FStepsBetween::LookAtKeys(const IGameShell& Game, const FFrame& Now, const FFrame& Then, int32 Step)
	{
		const FImageSheet& Sheet = Game.Sheet();
		const int32 Parts = Now.PartsOfPixel;
		// The same key at two places.
		std::map<uint64, const FFrameItem*> Keyed;
		for (const FFrameItem& Item : Now.Items)
		{
			if (Item.Key == 0)
			{
				continue;
			}
			const auto [Other, bIsNew] = Keyed.try_emplace(uint64{Item.Layer} << 32 | Item.Key, &Item);
			if (!bIsNew && (Other->second->X != Item.X || Other->second->Y != Item.Y))
			{
				Add(EFault::SameKey, Item.Layer, std::format("key {:x}", Item.Key), Step,
					std::format("step {}: {} at {},{} and {} at {},{}", Step, NameOf(*Other->second, Sheet), Other->second->X / Parts, Other->second->Y / Parts, NameOf(Item, Sheet), Item.X / Parts, Item.Y / Parts));
			}
		}
		// What has no key and is gone from its place, while the same picture is new nearby.
		const std::map<FStanding, int32> StoodThen = AllStanding(Then);
		const std::map<FStanding, int32> StandsNow = AllStanding(Now);
		std::multimap<std::pair<int32, int32>, const FFrameItem*> Gone;
		for (const auto& [Place, Index] : StoodThen)
		{
			const FFrameItem& Item = Then.Items[static_cast<std::size_t>(Index)];
			if (Item.Image != FFrameItem::None && !StandsNow.contains(Place))
			{
				Gone.emplace(std::pair{Item.Layer, Item.Image}, &Item);
			}
		}
		for (const auto& [Place, Index] : StandsNow)
		{
			const FFrameItem& Item = Now.Items[static_cast<std::size_t>(Index)];
			if (StoodThen.contains(Place))
			{
				continue;
			}
			const auto [From, To] = Gone.equal_range({Item.Layer, Item.Image});
			for (auto Other = From; Other != To; ++Other)
			{
				constexpr int32 Near = 24;
				const int32 X = Item.X + (Item.OffsetX - Item.Source.X) * Parts - Other->second->X - (Other->second->OffsetX - Other->second->Source.X) * Parts;
				const int32 Y = Item.Y + (Item.OffsetY - Item.Source.Y) * Parts - Other->second->Y - (Other->second->OffsetY - Other->second->Source.Y) * Parts;
				if ((X != 0 || Y != 0) && std::abs(X) <= Near * Parts && std::abs(Y) <= Near * Parts)
				{
					Add(EFault::Unkeyed, Item.Layer, NameOf(Item, Sheet), Step, std::format("step {}: from {},{} by {},{}", Step, Other->second->X / Parts, Other->second->Y / Parts, X, Y));
					break;
				}
			}
		}
		// A way far longer than those before and after it, though short enough to be shown.
		constexpr int32 Leap = 14;
		FThingsByKey Things;
		Things.Fill(Then);
		std::unordered_map<uint64, FMove> MovesNow;
		for (const auto& [Key, Item] : Keyed)
		{
			const FFrameItem* const Before = Things.Before(*Item);
			if (Before == nullptr)
			{
				continue;
			}
			FMove Move{Item->X - Before->X, Item->Y - Before->Y, Step};
			const auto Last = Moves.find(Key);
			if (Last != Moves.end())
			{
				const bool bIsOther = std::abs(int64{Move.X} - Last->second.X) > int64{Leap} * Parts || std::abs(int64{Move.Y} - Last->second.Y) > int64{Leap} * Parts;
				if (bIsOther && Last->second.bWasFar)
				{
					Add(EFault::Slides, Item->Layer, std::format("key {:x}", Item->Key), Step, std::format("step {}: {} by {},{}", Step - 1, NameOf(*Before, Sheet), Last->second.X / Parts, Last->second.Y / Parts));
				}
				Move.bWasFar = bIsOther && !Last->second.bWasFar;
			}
			MovesNow.insert_or_assign(Key, Move);
		}
		Moves = std::move(MovesNow);
	}
}
