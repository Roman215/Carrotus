#include "MenuStage.h"

#include "Jazz2/Picture/ViewContext.h"
#include "Jazz2/Play/StepContext.h"
#include "Presentation/FrameView.h"
#include "ZoomedLetters.h"

#include <algorithm>
#include <span>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** Rows of the sheet for a step's own pictures, a whole screen among them. */
		constexpr int32 RowsOfStep = 1536;

		enum ELayer : int32
		{
			OfScreen,
			OfPage,
		};
	}

	TResult<FMenuArt> FMenuArt::Read(const FAnimationLibrary& Animations, const FDataLibrary& Data, const FProgramTables& Tables)
	{
		FMenuArt Art;
		for (const int32 Set : {AnimationSet::MenuPictures, AnimationSet::MenuSounds, AnimationSet::MenuFont, AnimationSet::Continue})
		{
			const TResult<bool> Loaded = Art.Bank.Load(Animations, Set);
			if (!Loaded)
			{
				return Loaded.Error();
			}
		}
		TResult<FMenuBackdrop> Backdrop = FMenuBackdrop::Read(Data);
		if (!Backdrop)
		{
			return Backdrop.Error();
		}
		Art.Backdrop = Backdrop.Value();
		const TResult<FColourSet> Colours = ReadColours(Data, ColoursName);
		if (!Colours)
		{
			return Colours.Error();
		}
		Art.Colours = Colours.Value();
		Art.bIsForChristmas = Tables.bIsForChristmas;
		return Art;
	}

	void FMenuArt::Add(std::shared_ptr<const FFirstJazz> Jazz)
	{
		if (Jazz != nullptr)
		{
			Bank.Add(Character::FirstJazz, PicturesOf(Jazz));
			FirstJazz = std::move(Jazz);
		}
	}

	FMenuStage::FMenuStage(FMenuArt InArt, FRandomNumbers InLuck)
		: Luck(InLuck), Drawn(std::move(InArt)), Images(Drawn.Bank, RowsOfStep), Colours(Drawn.Colours, {}, Drawn.FirstJazz)
	{
		for (FFrame& Frame : Frames)
		{
			Frame.PartsOfPixel = Pixel;
		}
		SetSize(640, 480);
	}

	void FMenuStage::SetSize(int32 InWidth, int32 InHeight)
	{
		constexpr int32 LeastWidth = 640;
		Whole = {0, 0, InWidth, InHeight};
		Field = {0, 0, std::min(InWidth, std::max(LeastWidth, InHeight * 4 / 3)), InHeight};
		Field.X = (InWidth - Field.Width) / 2;
	}

	int32 FMenuStage::NamesX() const
	{
		constexpr int32 OriginalHeight = 480;
		constexpr int32 PastTheLogo = 184;
		return Field.Height < OriginalHeight ? std::max(Field.Width / 8, PastTheLogo) : Field.Width / 8;
	}

	void FMenuStage::BeginPage()
	{
		constexpr int32 FirstWay = static_cast<int32>(FFlyingLetters::EWay::Grow);
		Flying = FFlyingLetters(static_cast<FFlyingLetters::EWay>((FirstWay + PagesBegun++) % FFlyingLetters::WayCount));
	}

	void FMenuStage::Clear()
	{
		Light.Reset();
		PicturesShown = 0;
	}

	void FMenuStage::BeginPicture()
	{
		Colours.ForgetOthers();
		Open(Colours);
		Drawn.Backdrop.Step(Images, Frames[Newest].Views.back());
	}

	void FMenuStage::Open(FPictureColours& Used)
	{
		Newest = 1 - Newest;
		++PicturesShown;
		FFrame& Frame = Frames[Newest];
		Images.BeginStep();
		Frame.Clear();
		Frame.Width = Whole.Width;
		Frame.Height = Whole.Height;
		Frame.Views.push_back({Whole, {}, {}, {}, {}});
		Frame.Layers.push_back({0, 0, Whole, FFrameLayer::Dry});
		Frame.Layers.push_back({-Field.X * Pixel, 0, Whole, FFrameLayer::Dry});
		Screen.emplace(FDrawContext{Drawn.Bank, Images, Used, Frame, Whole, OfScreen - ViewLayer::Screen});
		Page.emplace(FDrawContext{Drawn.Bank, Images, Used, Frame, Field, OfPage - ViewLayer::Screen});
		Letters.clear();
		KeysGiven = 0;
	}

	void FMenuStage::EndLetters()
	{
		Page->Written = Screen->Written = nullptr;
		Flying.Step(*Screen, Field, Letters, Luck, Clock.Milliseconds());
		Letters.clear();
	}

	void FMenuStage::EndPicture(std::initializer_list<FMenuLamp> Lamps, bool bHasFoot)
	{
		FFrame& Frame = Frames[Newest];
		if (Drawn.bIsForChristmas && bHasFoot)
		{
			constexpr int32 Flakes = 4;
			Snow.Step(*Screen, Drawn.Bank.Animation(Drawn.Bank.First(AnimationSet::MenuFont) + Flakes).FirstFrame, Field.Width, Clock.Milliseconds(), Luck);
		}
		if (Lamps.size() > 0)
		{
			Light.Step(Frame.Views.back(), Lamps);
		}
		Frame.FrontFrom = Frame.Items.size();
		if (bHasFoot)
		{
			AddFoot();
		}
		Frame.Colours = Colours.All();
	}

	void FMenuStage::BeginPlain(FPictureColours& Own, int32 LightOfAll)
	{
		Open(Own);
		if (LightOfAll != FFrameLight::Full)
		{
			constexpr int32 Cell = FFrameLight::CellSize;
			FFrameLight& Lit = Frames[Newest].Views.back().Light;
			Lit.Across = Whole.Width / Cell + 2;
			Lit.Corners.assign(static_cast<std::size_t>(Lit.Across) * static_cast<std::size_t>(Whole.Height / Cell + 2), static_cast<uint8>(LightOfAll));
		}
	}

	void FMenuStage::ShowNothing()
	{
		BeginPlain(Black);
		EndPlain();
	}

	void FMenuStage::WriteInto(FScreenPicture& Picture, FTextPlace Place, std::string_view Text)
	{
		FFrame Unseen;
		std::vector<FWrittenLetter> Written;
		const FDrawContext C{Drawn.Bank, Images, Colours, Unseen, {0, 0, Picture.Width, Picture.Height}, 0, &Written};
		FLetters(C, EFont::MenuLarge).Write(Place, Text);
		for (const FWrittenLetter& Letter : Written)
		{
			// They are half as far apart again, and a little larger than that.
			constexpr int32 Zoom = 0x1c0;
			const int32 Middle = Picture.Width / 2;
			PutInk(C, Letter.Number, Picture, Middle + (Letter.X - Middle) * 3 / 2, Letter.Y, Zoom);
		}
	}

	void FMenuStage::PutInto(FScreenPicture& Picture, int32 Frame, int32 X, int32 Y) const
	{
		const FLoadedFrame& Loaded = Drawn.Bank.Drawn(Frame);
		const FSheetPicture& Put = Images.Sprite(Frame);
		for (int32 Row = std::max(0, -Y); Row < std::min<int32>(Loaded.Height, Picture.Height - Y); ++Row)
		{
			for (int32 Column = std::max(0, -X); Column < std::min<int32>(Loaded.Width, Picture.Width - X); ++Column)
			{
				const uint8 Number = Images.At(Put, Column, Row);
				if (!Put.Ink.IsClear(Number))
				{
					Picture.Pixels[static_cast<std::size_t>((Y + Row) * Picture.Width + X + Column)] = Number;
				}
			}
		}
	}

	void FMenuStage::EndPlain()
	{
		FFrame& Frame = Frames[Newest];
		Frame.FrontFrom = Frame.Items.size();
		Frame.Colours = Page->Colours.All();
	}

	/** Brighter from row to row upwards. */
	void FMenuStage::AddFoot()
	{
		constexpr int32 Rows = 20;
		constexpr int32 Steps = 31;
		const uint8 Greys = Colours.Find(EColours::Grey);
		for (int32 Row = 0; Row < Rows; ++Row)
		{
			FInk Ink = FInk::Solid(static_cast<uint8>((Rows - Row) * 0xff / Steps));
			Ink.Colours = Greys;
			Ink.Own = Ink.Below = FInk::AllQuarters / 2;
			Screen->AddFill(ViewLayer::Screen, Ink, Whole.Width, 1).Y = (Whole.Height - Rows + Row) * Pixel;
		}
	}

	uint32 FMenuStage::NextKey()
	{
		constexpr int32 LettersOfText = 8;
		constexpr int32 TextsOfPage = 12;
		return (static_cast<uint32>(PagesBegun) << TextsOfPage | ++KeysGiven) << LettersOfText;
	}

	void FMenuStage::WriteChosen(FTextPlace Place, std::string_view Text, int32 Calm, EFont Font)
	{
		constexpr int32 AnglePerTick = 16;
		FLetters(*Page, Font, NextKey()).WriteCircling(Place, Clock.Ticks() * AnglePerTick, Calm, Text);
	}

	void FMenuStage::PutLetter(char Letter, int32 X, int32 Y, int32 Colour, int32 Grey, uint32 Key)
	{
		constexpr int32 LineAbove = 10;
		const int32 Number = FirstLetter() + Letter - ' ';
		Letters.push_back({Number, Field.X + X, Y + Drawn.Bank.Drawn(Number).Hot.Y - LineAbove, Colour, Grey, Key});
	}

	void FMenuStage::WriteLine(FTextPlace Place, std::string_view Text, bool bIsChosen, int32 Calm)
	{
		if (bIsChosen)
		{
			WriteChosen(Place, Text, Calm);
		}
		else
		{
			Write(Place, Text);
		}
	}

	void FMenuStage::WriteHeadline(std::string_view Text)
	{
		constexpr int32 PartOfHeight = 16;
		if (!Text.empty())
		{
			FLetters(*Screen, EFont::MenuLarge, NextKey()).Write(FTextPlace::Right(0, Whole.Height / PartOfHeight), Text);
		}
	}

	void FMenuStage::WriteHeader(std::string_view Text)
	{
		constexpr char Coloured = '#';
		constexpr int32 AnglePerTick = 16;
		constexpr int32 AboveFoot = 11;
		struct FPart
		{
			int32 Animation;
			int32 X;
			int32 Y;
			/** How far its shadow falls, to the right and down. */
			int32 Shadow;
		};
		constexpr FPart Name[] = {{2, 0, 0, 8}, {3, 20, 80, 4}};
		constexpr FPart ChristmasName[] = {{6, 0, 0, 8}};
		const std::span<const FPart> Parts = Drawn.bIsForChristmas ? std::span<const FPart>(ChristmasName) : Name;
		const std::string Shown = (Text.starts_with(Coloured) ? "" : std::string(1, Coloured)) + std::string(Text);
		FLetters(*Screen, EFont::MenuLarge, NextKey()).WriteCircling(FTextPlace::Right(0, Whole.Height - AboveFoot), Clock.Ticks() * AnglePerTick, Gentle, Shown);
		const auto Put = [&](const FPart& Part, bool bShadow)
		{
			const int32 Number = Drawn.Bank.Animation(Drawn.Bank.First(AnimationSet::MenuFont) + Part.Animation).FirstFrame;
			FFrameItem& Item = Screen->Add(ViewLayer::Screen, Images.Sprite(Number));
			Item.X = (Part.X + (bShadow ? Part.Shadow : 0)) * Pixel;
			Item.Y = (Part.Y + (bShadow ? Part.Shadow : 0)) * Pixel;
			if (bShadow)
			{
				CastShadow(*Screen, Item);
			}
		};
		for (const bool bShadow : {true, false})
		{
			for (const FPart& Part : Parts)
			{
				Put(Part, bShadow);
			}
		}
	}

	const FFrame* FMenuStage::Previous() const
	{
		const FFrame& Before = Frames[1 - Newest];
		return PicturesShown > 1 && Before.Width == Frames[Newest].Width && Before.Height == Frames[Newest].Height ? &Before : nullptr;
	}
}
