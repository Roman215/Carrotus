#include "Jazz1/Bonus/BonusPicture.h"

#include "BonusView.h"
#include "FineStage.h"
#include "Jazz1/Play/Play.h"
#include "StagePlaces.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace Carrotus::Jazz1
{
	namespace
	{
		using StagePlaces::HorizonRow;
		/** The sky is drawn anew from here at least. */
		constexpr int32 LowestTop = 0x50;
		/** Below the line of words. */
		constexpr int32 TopAfterWords = 0x21;
		constexpr int32 FirstTop = 0x2b;

		constexpr int32 PlayerX = 124;
		constexpr int32 PlayerY = 0x5e;
		constexpr int32 PlayerDepth = 0x5a;

		/** Of what stands on one another, only that is seen whose foot is lower than this. */
		constexpr int32 HighestFoot = 0x3c;

		/** Tiles that a wide view may show on each side of the player. */
		constexpr int32 TilesInSight = 12;

		FBonusMoment MomentOf(const FBonusState& S)
		{
			return {S.X, S.Y, S.Angle, S.Height, S.Rise};
		}

		int32 Between(int32 Before, int32 After, double Alpha)
		{
			return Before + static_cast<int32>(std::floor((After - Before) * Alpha));
		}

		/** For what goes round: the shorter way. */
		int32 BetweenAround(int32 Before, int32 After, int32 Size, double Alpha)
		{
			const int32 Way = (After - Before + Size / 2 & (Size - 1)) - Size / 2;
			return Between(Before, Before + Way, Alpha) & (Size - 1);
		}

		FBonusMoment Between(const FBonusMoment& Before, const FBonusMoment& After, double Alpha)
		{
			constexpr int32 MapWay = BonusMapSize << 16;
			FBonusMoment Now;
			Now.X = static_cast<uint32>(BetweenAround(static_cast<int32>(Before.X), static_cast<int32>(After.X), MapWay, Alpha));
			Now.Y = static_cast<uint32>(BetweenAround(static_cast<int32>(Before.Y), static_cast<int32>(After.Y), MapWay, Alpha));
			Now.Angle = static_cast<int16>(BetweenAround(Before.Angle, After.Angle, FBonusState::AngleCount, Alpha));
			Now.Height = static_cast<int16>(Between(Before.Height, After.Height, Alpha));
			Now.Rise = static_cast<int16>(Between(Before.Rise, After.Rise, Alpha));
			return Now;
		}

		/** The same between the original's own numbers. */
		FBonusSight SightBetween(const FBonusMoment& From, const FBonusMoment& To, double Alpha)
		{
			constexpr int32 MapWay = BonusMapSize << 16;
			const auto On = [Alpha](int32 One, int32 Other) { return One + (Other - One) * Alpha; };
			const auto Around = [&](int32 One, int32 Other, int32 Size) { return On(One, One + (Other - One + Size / 2 & (Size - 1)) - Size / 2); };
			return {Around(static_cast<int32>(From.X), static_cast<int32>(To.X), MapWay), Around(static_cast<int32>(From.Y), static_cast<int32>(To.Y), MapWay),
				Around(From.Angle, To.Angle, FBonusState::AngleCount), On(From.Height, To.Height), On(From.Rise, To.Rise)};
		}
	}

	FBonusPicture::FBonusPicture(const FBonusWorld& InWorld, const FBonusWords& InWords) : World(InWorld), Words(InWords)
	{
		MakeSizes();
	}

	FBonusPicture::~FBonusPicture() = default;

	bool FBonusPicture::SetWidth(int32 Width)
	{
		const int32 Old = std::exchange(Margin, std::max(0, (Width - PictureWidth) / 2));
		return Margin != Old;
	}

	void FBonusPicture::MakeSizes()
	{
		Sizes.resize(World.Sprites.Sprites.size());
		for (std::size_t Index = 0; Index < Sizes.size(); ++Index)
		{
			const FBonusSprite& Sprite = World.Sprites.Sprites[Index];
			for (int32 Tenths = 1; Sprite.bScaled && Tenths <= SizeCount; ++Tenths)
			{
				FBonusSprite& Size = Sizes[Index].emplace_back();
				Size.Width = Tenths * Sprite.Width / 10 + 1;
				Size.Height = Tenths * Sprite.Height / 10 + 1;
				const int32 WayX = (Sprite.Width << 16) / Size.Width;
				const int32 WayY = (Sprite.Height << 16) / Size.Height;
				Size.Pixels.reserve(static_cast<std::size_t>(Size.Width) * static_cast<std::size_t>(Size.Height));
				for (int32 Row = 0; Row < Size.Height; ++Row)
				{
					for (int32 Column = 0; Column < Size.Width; ++Column)
					{
						const int32 From = (Row * WayY >> 16) * Sprite.Width + (Column * WayX >> 16);
						Size.Pixels.push_back(Sprite.Pixels[static_cast<std::size_t>(From)]);
					}
				}
			}
		}
	}

	void FBonusPicture::StepFrames(const FBonusState& State)
	{
		for (std::size_t Number = 0; Number < Frames.size(); ++Number)
		{
			const uint8 Count = World.Map.Animations[World.Map.Kinds[Number].Animation].FrameCount;
			if (State.Frames[Number] != OriginalFrames[Number])
			{
				OriginalFrames[Number] = State.Frames[Number];
				Frames[Number] = State.Frames[Number];
			}
			else if (State.bOddStep && Count != 0)
			{
				Frames[Number] = static_cast<uint8>((Frames[Number] + 1) % Count);
			}
		}
	}

	void FBonusPicture::FindThings(const FBonusState& State, const FBonusOutput& Output)
	{
		Things.assign(Output.Objects.begin(), Output.Objects.begin() + Output.ObjectCount);
		SeenByOriginal = Things.size();
		PlayerSprite = State.PlayerSprite;
		const auto Column = static_cast<int32>(State.X >> 16);
		const auto Row = static_cast<int32>(State.Y >> 16);
		for (int32 Down = -TilesInSight; Down <= TilesInSight; ++Down)
		{
			for (int32 Across = -TilesInSight; Across <= TilesInSight; ++Across)
			{
				FBonusObject Thing;
				Thing.Column = static_cast<uint8>(Column + Across);
				Thing.Row = static_cast<uint8>(Row + Down);
				const uint8 Number = State.Objects[static_cast<std::size_t>(Thing.Row * BonusMapSize + Thing.Column)];
				const std::size_t KindNumber = Number % FBonusMap::KindCount;
				const FBonusKind& Kind = World.Map.Kinds[KindNumber];
				if (Number == 0 || Kind.Difficulty > static_cast<uint8>(State.Difficulty))
				{
					continue;
				}
				const auto End = Things.begin() + static_cast<std::ptrdiff_t>(SeenByOriginal);
				const bool bKnown = std::any_of(Things.begin(), End,
					[&](const FBonusObject& Other) { return Other.Column == Thing.Column && Other.Row == Thing.Row; });
				if (!bKnown)
				{
					Thing.Sprite = World.Map.Animations[Kind.Animation].Sprites[Frames[KindNumber]];
					Thing.Stack = Kind.Stack;
					Things.push_back(Thing);
				}
			}
		}
	}

	void FBonusPicture::PlaceThings(const FBonusMoment& Now, bool bAsPlayed)
	{
		Placed.clear();
		const bool bOriginal = bAsPlayed && Margin == 0;
		const std::size_t Count = bOriginal ? SeenByOriginal : Things.size();
		for (std::size_t Index = 0; Index < Count; ++Index)
		{
			const FBonusObject& Thing = Things[Index];
			if (bOriginal)
			{
				Placed.push_back({Thing.X, Thing.Y, Thing.Depth, Thing.Sprite, Thing.Stack, false});
				continue;
			}
			// A tile across the map's edge is near as well.
			const auto Near = [](uint8 Tile, uint32 From) { return static_cast<int32>(From >> 16) + static_cast<int8>(Tile - (From >> 16)); };
			const FBonusView View{Now.X, Now.Y, Now.Angle, Now.Height};
			if (const std::optional<FBonusPlace> Place = PlaceInWide(View, Near(Thing.Column, Now.X), Near(Thing.Row, Now.Y), Margin))
			{
				Placed.push_back({Place->X, Place->Y, Place->Depth, Thing.Sprite, Thing.Stack, false});
			}
		}
		Placed.push_back({PlayerX, Now.Rise + PlayerY, PlayerDepth, PlayerSprite, 0, true});
		std::stable_sort(Placed.begin(), Placed.end(), [](const FPlaced& One, const FPlaced& Other) { return One.Depth > Other.Depth; });
	}

	void FBonusPicture::DrawSky(FBonusPage& Page, const FBonusMoment& Now, int32 Top) const
	{
		for (int32 Row = std::min(Top, LowestTop); Row < HorizonRow; ++Row)
		{
			std::fill_n(Page.At(Page.FirstColumn(), Row), Page.Stride(), StagePlaces::SkyAt(Row));
		}
		for (int32 Row = 0; Row < FBonusGround::HorizonHeight; ++Row)
		{
			const uint8* From = World.Ground.Horizon.data() + Row * FBonusGround::HorizonWidth;
			uint8* To = Page.At(0, HorizonRow + Row);
			for (int32 Column = Page.FirstColumn(); Column < Page.SeenEnd(); ++Column)
			{
				To[Column] = From[(Now.Angle & 0xff) * 2 + Column & (FBonusGround::HorizonWidth - 1)];
			}
		}
	}

	void FBonusPicture::DrawShadow(FBonusPage& Page)
	{
		constexpr int32 FirstRow = 164;
		constexpr std::array<std::array<int32, 2>, 7> Rows{{{146, 173}, {140, 179}, {136, 183}, {135, 184}, {136, 183}, {140, 179}, {145, 174}}};
		for (std::size_t Row = 0; Row < Rows.size(); ++Row)
		{
			uint8* To = Page.At(0, FirstRow + static_cast<int32>(Row));
			for (int32 Column = Rows[Row][0]; Column <= Rows[Row][1]; ++Column)
			{
				// The ground's first colours are its dark ones.
				To[Column] = static_cast<uint8>(To[Column] & 3);
			}
		}
	}

	void FBonusPicture::DrawSprite(FBonusPage& Page, const FBonusSprite& Sprite, int32 X, int32 Y)
	{
		const int32 FirstRow = std::max(0, -FBonusPage::SpareRows + 1 - Y);
		const int32 EndRow = std::min(Sprite.Height, FBonusPage::Height + FBonusPage::SpareRows - Y);
		const int32 FirstColumn = std::max(0, Page.FirstDrawnColumn() - X);
		const int32 EndColumn = std::min(Sprite.Width, Page.RowEnd() - X);
		for (int32 Row = FirstRow; Row < EndRow; ++Row)
		{
			const int16* From = Sprite.Pixels.data() + Row * Sprite.Width;
			uint8* To = Page.At(X, Y + Row);
			for (int32 Column = FirstColumn; Column < EndColumn; ++Column)
			{
				if (From[Column] >= 0)
				{
					To[Column] = static_cast<uint8>(From[Column]);
				}
			}
		}
	}

	void FBonusPicture::ClearBelow(FBonusPage& Page, int32 Top) const
	{
		const int32 First = std::min(Top, LowestTop);
		std::fill_n(Page.At(Page.FirstColumn(), First), (FBonusPage::Height - First) * Page.Stride(), Fine->Hole());
	}

	std::size_t FBonusPicture::SizeAt(double Depth, double Height)
	{
		constexpr double NearestDepth = 100;
		const int32 Smaller = Depth < NearestDepth ? 0 : std::clamp(static_cast<int32>(((FBonusState::GroundHeight - Height) / 2 + Depth) / 16), 0, SizeCount - 1);
		return static_cast<std::size_t>(SizeCount - 1 - Smaller);
	}

	std::vector<FFineThing> FBonusPicture::ThingsSeenFrom(const FBonusSight& Now) const
	{
		struct FSeen
		{
			FFinePlace Place;
			const FBonusObject* Thing = nullptr;
		};
		std::vector<FSeen> Seen;
		for (const FBonusObject& Thing : Things)
		{
			// A tile across the map's edge is near as well.
			const auto Near = [](uint8 Tile, double From)
			{
				const auto Own = static_cast<int32>(std::floor(From / 0x10000));
				return Own + static_cast<int8>(Tile - Own);
			};
			if (const std::optional<FFinePlace> Place = PlaceFinely(Now, Near(Thing.Column, Now.X), Near(Thing.Row, Now.Y), Margin))
			{
				Seen.push_back({*Place, &Thing});
			}
		}
		Seen.push_back({{PlayerX, Now.Rise + PlayerY, PlayerDepth}, nullptr});
		std::ranges::stable_sort(Seen, std::ranges::greater{}, [](const FSeen& Each) { return Each.Place.Depth; });
		std::vector<FFineThing> Found;
		for (const FSeen& Each : Seen)
		{
			if (Each.Thing == nullptr)
			{
				Found.push_back({PlayerSprite, std::nullopt, Each.Place.X, Each.Place.Y});
				continue;
			}
			const std::size_t Sprite = Each.Thing->Sprite;
			if (Sprite >= Sizes.size() || Sizes[Sprite].empty())
			{
				continue;
			}
			const std::size_t Number = SizeAt(Each.Place.Depth, Now.Height);
			const FBonusSprite& Size = Sizes[Sprite][Number];
			double Y = Each.Place.Y;
			for (int32 Index = 0; Index <= Each.Thing->Stack && Y > HighestFoot; ++Index)
			{
				Y -= Size.Height;
				Found.push_back({Sprite, Number, Each.Place.X - ((Size.Width - 1) >> 4) * 4, Y});
			}
		}
		return Found;
	}

	int32 FBonusPicture::DrawThings(FBonusPage& Page, const FBonusMoment& Now) const
	{
		int32 Top = Now.Rise + PlayerY;
		for (const FPlaced& Thing : Placed)
		{
			if (Thing.bPlayer)
			{
				if (!IsFine())
				{
					DrawSprite(Page, World.Sprites.Sprites[Thing.Sprite], Thing.X, Thing.Y);
				}
				continue;
			}
			if (Thing.Sprite >= Sizes.size() || Sizes[Thing.Sprite].empty())
			{
				continue;
			}
			const FBonusSprite& Size = Sizes[Thing.Sprite][SizeAt(Thing.Depth, Now.Height)];
			if (Thing.X + Size.Width > Page.RowEnd())
			{
				continue;
			}
			int32 Y = Thing.Y;
			for (int32 Index = 0; Index <= Thing.Stack && Y > HighestFoot; ++Index)
			{
				Y -= Size.Height;
				if (!IsFine())
				{
					DrawSprite(Page, Size, Thing.X - ((Size.Width - 1) >> 4) * 4, Y);
				}
			}
			Top = std::min(Top, Y);
		}
		return Top;
	}

	void FBonusPicture::DrawStage(FBonusPage& Page, const FBonusMoment& Now, int32& Top, int32 WipedColumns) const
	{
		if (IsFine())
		{
			ClearBelow(Page, Top);
			WipeWords(Page, WipedColumns);
		}
		else
		{
			Floor.Draw(Page, Now, FloorDetail, bWholeGround ? &World : nullptr);
			DrawSky(Page, Now, Top);
			WipeWords(Page, WipedColumns);
			DrawShadow(Page);
		}
		Top = DrawThings(Page, Now);
		if (bDemo)
		{
			Write(Page, Words.Demo, 0x82, 0xb4);
		}
	}

	void FBonusPicture::Begin(const FBonusState& State, const FBonusOutput& Output)
	{
		bDemo = State.DemoPlace >= 0;
		Latest = MomentOf(State);
		Before = Latest;
		bMoves = false;
		Tops.fill(FirstTop);
		LastPage = 0;
		ShownPage = 0;
		Frames = State.Frames;
		OriginalFrames = State.Frames;
		StageColours.Begin(World);
		Floor.Begin(World, Latest);
		Fine = bWantsFine ? std::make_unique<FFineStage>(World, Sizes) : nullptr;
		for (FBonusPage& Page : Pages)
		{
			Page = {};
			Page.SetMargin(Margin);
			IsFine() ? ClearBelow(Page, 0) : DrawSky(Page, Latest, FirstTop);
		}
		WriteTime(World.Map.Seconds);
		FindThings(State, Output);
		PlaceThings(Latest, true);
		DrawStage(Pages[0], Latest, Tops[0], 0);
		WriteTask();
		if (IsFine())
		{
			DrawFinely(1.0);
		}
	}

	void FBonusPicture::Step(const FBonusState& State, const FBonusOutput& Output)
	{
		for (FBonusPage& Page : Pages)
		{
			Page.SetMargin(Margin);
		}
		if (Output.bHaltOver)
		{
			Tops.fill(TopAfterWords);
		}
		if (Output.bTimeUpWritten)
		{
			Write(Pages[LastPage], Words.TimeUp, 0x78, 0x28);
		}
		WriteCounts(State, Output);
		if (Output.bQuestionWritten)
		{
			WriteOnBoth(Words.Leave, 0x68, 0x14);
		}
		Before = Latest;
		bMoves = Output.bDrawn && State.Halt == EBonusHalt::None;
		if (Output.bDrawn)
		{
			Latest = MomentOf(State);
			LastPage = Output.bOddPage ? 1 : 0;
			bDemo = State.DemoPlace >= 0;
			Floor.Follow(World, Latest);
			StepFrames(State);
			FindThings(State, Output);
			PlaceThings(Latest, true);
			DrawStage(Pages[LastPage], Latest, Tops[LastPage], Output.Wipe);
			if (Output.bPauseWritten)
			{
				Write(Pages[LastPage], Words.Pause, 0x7c, Output.PauseY);
				Tops[LastPage] = TopAfterWords;
			}
			else
			{
				// While the word of a pause comes up, the original draws both pages and goes on showing the same.
				ShownPage = LastPage;
			}
		}
		if (State.Halt == EBonusHalt::None)
		{
			StageColours.Step(State, Output.bDrawn);
		}
	}

	void FBonusPicture::Draw(double Alpha, FCanvas& Canvas)
	{
		const FBonusPage* Page = &Pages[ShownPage];
		if (bMoves && Alpha < 1.0)
		{
			const FBonusMoment Now = Between(Before, Latest, std::max(Alpha, 0.0));
			Scratch = Pages[ShownPage];
			PlaceThings(Now, false);
			int32 Top = Tops[ShownPage];
			DrawStage(Scratch, Now, Top, 0);
			Page = &Scratch;
		}
		const int32 Width = PictureWidth + 2 * Margin;
		Canvas.SetSize(Width, FBonusPage::Height);
		for (int32 Row = 0; Row < FBonusPage::Height; ++Row)
		{
			std::copy_n(Page->At(Page->FirstColumn(), Row), Width, Canvas.Numbers.begin() + static_cast<std::ptrdiff_t>(Row) * Width);
		}
	}

	void FBonusPicture::DrawFinely(double Alpha)
	{
		const FBonusSight Now = SightBetween(Before, Latest, bMoves ? std::clamp(Alpha, 0.0, 1.0) : 1.0);
		Fine->Show(Pages[ShownPage], Now, ThingsSeenFrom(Now), bWholeGround, FloorDetail == EFloorDetail::Ones ? 1 : FloorDetail == EFloorDetail::Twos ? 2 : 4);
		Fine->SetColours(Colours());
	}

	FColourSet FBonusPicture::Colours() const
	{
		return StageColours.Shown();
	}
}
