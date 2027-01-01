#include "Jazz1/Menus/StageMap.h"

#include "Jazz1/Menus/PlanetScreen.h"
#include "Presentation/FewerColours.h"

#include <algorithm>
#include <cstdlib>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint8 SkyNumber = 0xff;
		constexpr int32 PartsOfPixel = 256;
		/** From one planet to the next. */
		constexpr int32 Apart = 128;
		constexpr int32 FlightSize = FPlanet::Width;

		/** The letters' shades lie between those of the planets and of the stars: of what is chosen, and of what is not. */
		constexpr std::size_t ShadeCount = 8;
		constexpr uint8 LitShades = 0xd0;
		constexpr uint8 DimShades = 0xd8;

		constexpr int32 TitleRow = 11;
		constexpr int32 EpisodeRow = 36;
		constexpr int32 PlanetRow = 80;
		constexpr int32 FirstLevelRow = 126;
		constexpr int32 LevelRowHeight = 14;
		constexpr int32 NameRow = 0xbb;

		FColour InLight(const FColour& Colour, int32 Light, int32 Full)
		{
			const auto Part = [=](uint8 Shade) { return static_cast<uint8>(Shade * Light / Full); };
			return {Part(Colour[0]), Part(Colour[1]), Part(Colour[2])};
		}

		FColourSet ColoursOfWords()
		{
			constexpr std::array<uint8, ShadeCount> Greys{0x04, 0x0c, 0x15, 0x1d, 0x26, 0x2e, 0x37, 0x3f};
			FColourSet Colours{};
			AddStarColours(Colours);
			for (std::size_t Shade = 0; Shade < ShadeCount; ++Shade)
			{
				const uint8 Grey = Greys[Shade];
				Colours[LitShades + Shade] = {Grey, Grey, Grey};
				Colours[DimShades + Shade] = InLight(Colours[LitShades + Shade], 2, 5);
			}
			return Colours;
		}

		void PutInMiddle(FMenuPage& Page, const FFlyingPicture& Line, int32 Row)
		{
			DrawFlying(Page, Line, {.MiddleY = Row, .Width = Line.Width, .Height = Line.Height}, true);
		}
	}

	FStageMap::FStageMap(FMenus& InMenus, std::vector<FStageWorld> InWorlds, FStagePlace First)
		: Menus(InMenus), Worlds(std::move(InWorlds)), Chosen(First), Stars(InMenus.Screen.Dice), Sky(InMenus.Screen.Margin())
	{
		std::ranges::transform(Worlds, std::back_inserter(Globes), [](const FStageWorld& World) { return GlobeOf(World.Planet); });
		At = static_cast<int32>(Chosen.World) * Apart * PartsOfPixel;
		Title = Written("STAGE SELECT", true, LitShades);
		NameSize = FlightSize;
		Sky.Fill({-Sky.Margin(), 0, FMenuPage::Width + Sky.Margin() - 1, FMenuPage::Height - 1}, SkyNumber);
		Write();
	}

	FStageMap::FGlobe FStageMap::GlobeOf(const FPlanet& Planet)
	{
		constexpr std::size_t PixelCount = std::size_t{FPlanet::Width} * FPlanet::SeenHeight;
		const std::span<const uint8> Pixels = std::span(Planet.Pixels).first(PixelCount);
		std::vector<FColour> Seen;
		for (const uint8 Number : Pixels)
		{
			if (Number != 0)
			{
				Seen.push_back(Planet.Colours[Number]);
			}
		}
		FFewerColours Few = WithFewerColours(Seen, ColoursOfWorld);
		FGlobe Globe{{FPlanet::Width, FPlanet::SeenHeight, std::vector<uint8>(PixelCount)}, std::move(Few.Colours)};
		auto Next = Few.Numbers.begin();
		std::ranges::transform(Pixels, Globe.Picture.Pixels.begin(), [&Next](uint8 Number) { return Number != 0 ? static_cast<uint8>(*Next++ + 1) : uint8{0}; });
		return Globe;
	}

	FFlyingPicture FStageMap::Written(std::string_view Text, bool bIsLarge, uint8 FirstShade) const
	{
		constexpr int32 LineHeight = 14;
		constexpr uint8 FirstOfLetters = 0xf0;
		const FFont& Font = bIsLarge ? Menus.Art.TravelFont : Menus.Art.Font;
		// The small letters of the smaller font are as high as those of a title.
		const ELetters Letters = bIsLarge ? ELetters::Mixed : ELetters::Capitals;
		const std::string Fitting = Shortened(Font, std::string(Text), Letters);
		FFlyingPicture Line = bIsLarge ? MakeTravelLine(Font, Fitting) : MakeFlyingText(Font, Fitting, LineHeight, Letters);
		for (uint8& Number : Line.Pixels)
		{
			// A travelling line has every other number.
			const int32 Shade = bIsLarge ? (Number & 0x0f) / 2 : Number & 0x07;
			Number = Number == 0 || (!bIsLarge && Number < FirstOfLetters) ? uint8{0} : static_cast<uint8>(FirstShade + Shade);
		}
		return Line;
	}

	void FStageMap::Write()
	{
		const FStageWorld& World = Worlds[Chosen.World];
		Name = Written(World.Planet.Name, true, LitShades);
		Episode = Written(World.Episode, false, DimShades);
		Levels.clear();
		for (std::size_t Level = 0; Level < World.Levels.size(); ++Level)
		{
			Levels.push_back(Written(World.Levels[Level], false, Level == Chosen.Level ? LitShades : DimShades));
		}
	}

	TScript<bool> FStageMap::Choose()
	{
		constexpr int32 FirstNameSize = 8;
		FMenuKeys& Keys = Menus.Keys;
		Menus.bIsMenuDrawn = false;
		Menus.bAreColoursSet = false;
		Keys.Forget();
		while (true)
		{
			Light = std::min(Light + 1, FullLight);
			co_await Fly();
			const int32 Across = Keys.Take(MenuKey::Right) ? 1 : Keys.Take(MenuKey::Left) ? -1 : 0;
			const int32 Down = Keys.Take(MenuKey::Down) ? 1 : Keys.Take(MenuKey::Up) ? -1 : 0;
			const bool bGoesBack = Keys.Take(MenuKey::Escape);
			bIsChosen = !bGoesBack && Keys.Take(MenuKey::Enter | MenuKey::Space);
			const auto Last = static_cast<int32>(Worlds.size()) - 1;
			const int32 World = Keys.Take(MenuKey::Home) ? 0 : Keys.Take(MenuKey::End) ? Last : std::clamp(static_cast<int32>(Chosen.World) + Across, 0, Last);
			Keys.Forget();
			if (bGoesBack || bIsChosen)
			{
				Menus.Host.StartSound(EMenuSound::Choose);
				break;
			}
			if (World != static_cast<int32>(Chosen.World))
			{
				Chosen = {static_cast<std::size_t>(World), 0};
				NameSize = FirstNameSize;
			}
			else if (const auto LevelCount = static_cast<int32>(Worlds[Chosen.World].Levels.size()); Down != 0 && LevelCount > 1)
			{
				Chosen.Level = static_cast<std::size_t>((static_cast<int32>(Chosen.Level) + Down + LevelCount) % LevelCount);
			}
			else
			{
				continue;
			}
			Menus.Host.StartSound(EMenuSound::Move);
			Write();
		}
		if (bIsChosen)
		{
			Title = Written(Menus.Art.Words.Approaching, true, LitShades);
			NameSize = FlightSize;
			co_return true;
		}
		constexpr int32 DarkensBy = 2;
		for (; Light > 0; Light -= DarkensBy)
		{
			co_await Fly();
		}
		co_await Fly();
		Menus.Screen.Shown.Clear();
		co_return false;
	}

	void FStageMap::Move()
	{
		constexpr int32 Quick = 6;
		constexpr int32 LeastMove = PartsOfPixel;
		constexpr int32 NameGrowsBy = 4;
		const int32 Goal = static_cast<int32>(Chosen.World) * Apart * PartsOfPixel;
		const int32 Way = Goal - At;
		At += std::abs(Way) <= LeastMove ? Way : Way / Quick + (Way > 0 ? LeastMove : -LeastMove) / 2;
		NameSize = std::min(NameSize + NameGrowsBy, FlightSize);
		// On the way to one of them the others drift off.
		Spread += bIsChosen ? 1 + (Spread - FlightSize) / 8 : 0;
	}

	TScript<> FStageMap::Fly()
	{
		co_await Menus.Screen.NextCount();
		if (Sky.Margin() != Menus.Screen.Margin())
		{
			Sky.SetMargin(Menus.Screen.Margin());
			Sky.Fill({-Sky.Margin(), 0, FMenuPage::Width + Sky.Margin() - 1, FMenuPage::Height - 1}, SkyNumber);
			Stars = FFlyingStars(Menus.Screen.Dice);
		}
		Stars.Grow();
		Stars.Step(Sky);
		Move();
		Draw();
	}

	void FStageMap::Draw()
	{
		static const FColourSet OfWords = ColoursOfWords();
		FColourSet Colours = OfWords;
		FMenuPage& Page = Menus.Screen.Shown;
		Page = Sky;
		DrawGlobes(Page, Colours);
		DrawWords(Page);
		std::ranges::transform(Colours, Colours.begin(), [this](const FColour& Colour) { return InLight(Colour, Light, FullLight); });
		Menus.Screen.SetColours(Colours);
	}

	void FStageMap::DrawGlobes(FMenuPage& Page, FColourSet& Colours) const
	{
		constexpr int32 Away = Apart * PartsOfPixel;
		const int32 First = std::max(At / Away - static_cast<int32>(SeenWorlds / 2) + 1, 0);
		const auto Last = std::min(First + static_cast<int32>(SeenWorlds), static_cast<int32>(Worlds.size()));
		for (int32 World = First; World < Last; ++World)
		{
			const FGlobe& Globe = Globes[static_cast<std::size_t>(World)];
			const int32 Aside = (World * Away - At) / PartsOfPixel * Spread / FlightSize;
			const bool bIsGoal = World == static_cast<int32>(Chosen.World);
			// Those beside the chosen one lie in the dusk.
			constexpr int32 Bright = Apart * 2;
			const int32 Seen = Bright - std::min(std::abs(Aside), Apart);
			const std::size_t FirstNumber = 1 + static_cast<std::size_t>(World) % SeenWorlds * ColoursOfWorld;
			std::ranges::transform(Globe.Colours, Colours.begin() + static_cast<std::ptrdiff_t>(FirstNumber), [Seen](const FColour& Colour) { return InLight(Colour, Seen, Bright); });
			FFlyingPicture Picture = Globe.Picture;
			std::ranges::transform(Picture.Pixels, Picture.Pixels.begin(), [FirstNumber](uint8 Number) { return Number != 0 ? static_cast<uint8>(Number + FirstNumber - 1) : uint8{0}; });
			const int32 Width = bIsGoal ? Size : FlightSize;
			// It comes to the middle of the screen as it grows.
			const int32 Row = bIsGoal ? PlanetRow + (FMenuPage::Height / 2 - PlanetRow) * std::min(Size - FlightSize, FlightSize) / FlightSize : PlanetRow;
			DrawFlying(Page, Picture, {FMenuPage::Width / 2 + Aside, Row, Width, Width * Picture.Height / Picture.Width}, true);
		}
	}

	void FStageMap::DrawWords(FMenuPage& Page) const
	{
		if (Size > FlightSize)
		{
			return;
		}
		PutInMiddle(Page, Title, TitleRow);
		DrawFlying(Page, Name, {.MiddleY = NameRow, .Width = Name.Width * NameSize / FlightSize, .Height = Name.Height * NameSize / FlightSize}, true);
		if (!bIsChosen)
		{
			PutInMiddle(Page, Episode, EpisodeRow);
		}
		for (std::size_t Level = 0; Level < Levels.size(); ++Level)
		{
			if (!bIsChosen || Level == Chosen.Level)
			{
				PutInMiddle(Page, Levels[Level], FirstLevelRow + static_cast<int32>(Level) * LevelRowHeight);
			}
		}
	}

	TScript<> FStageMap::Land()
	{
		constexpr int32 FlightSteps = 60;
		constexpr int32 LargestSize = 200;
		constexpr uint8 White = 0x3f;
		FMenuKeys& Keys = Menus.Keys;
		Light = FullLight;
		Keys.Forget();
		Menus.Host.StartLevelSound(TravelSound::Planet);
		for (int32 Step = 0; Step < FlightSteps && !Keys.IsWaiting(MenuKey::Escape); ++Step)
		{
			co_await Fly();
		}
		for (int32 Growth = 2; !Keys.IsWaiting(MenuKey::Escape) && Size + Growth <= LargestSize; Growth += 2)
		{
			// As at the end of the way to any planet, it begins anew with every step.
			Menus.Host.StartLevelSound(TravelSound::Landing);
			Size += Growth;
			co_await Fly();
		}
		FColourSet AllWhite;
		AllWhite.fill({White, White, White});
		Menus.Screen.SetColours(AllWhite);
		Menus.Screen.Shown.Clear();
		Keys.Forget();
	}
}
