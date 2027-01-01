#include "PlayersPicture.h"

#include "CardPictures.h"
#include "Foundation/FixedSine.h"
#include "FirstJazzName.h"
#include "Jazz2/Play/Players.h"
#include "LinesPage.h"
#include "ScaledPictures.h"
#include "ZoomedLetters.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		using ERow = FPlayersCursor::ERow;
		using EColumn = FPlayersCursor::EColumn;

		constexpr FMenuLamp::EKind Bar = FMenuLamp::EKind::Bar;

		/** The rabbits side by side, and the blots that show a range of colours, among the menus' pictures. */
		constexpr int32 Rabbits = 0;
		constexpr int32 Blots = 1;

		/** Where a player's column is, from the middle of the page. */
		int32 AsideOf(const FMenuStage& Stage, int32 Player, int32 Count)
		{
			return Player * (Stage.Width() / 4) - (Count - 1) * (Stage.Width() / 8);
		}

		int32 FirstFieldY(const FMenuStage& Stage) { return Stage.Height() * 11 / 16; }
		int32 SecondFieldY(const FMenuStage& Stage) { return FirstFieldY(Stage) + Stage.Height() / 8; }

		std::string Dots(std::size_t Count)
		{
			return "#" + std::string(Count, '.');
		}
	}

	uint32 UsualColours(int32 Player)
	{
		constexpr std::array<uint32, FSecondGameOptions::MostPlayers> Usual{0x28201810, 0x20281018, 0x48482028, 0x10482058};
		return Usual[static_cast<std::size_t>(Player)];
	}

	bool FPlayersPicture::IsTaken(int32 Player, int32 Count) const
	{
		const std::span<const FLocalPlayer> Playing = std::span(Players).first(static_cast<std::size_t>(Count));
		return std::ranges::count(Playing, Playing[static_cast<std::size_t>(Player)].Controls, &FLocalPlayer::Controls) > 1;
	}

	bool FPlayersPicture::IsThere(EControlSet Controls) const
	{
		return Controls < EControlSet::FirstController || Menus.Host.HasController(static_cast<int32>(Controls) - static_cast<int32>(EControlSet::FirstController));
	}

	bool FPlayersPicture::IsReady(int32 Player, int32 Count) const
	{
		const FLocalPlayer& Each = Players[static_cast<std::size_t>(Player)];
		return !Each.Name.empty() && !IsTaken(Player, Count) && IsThere(Each.Controls);
	}

	void FPlayersPicture::DrawCount(int32 Count)
	{
		constexpr int32 PartOfWave = 512;
		constexpr int32 LetterOne = '1' - ' ';
		constexpr int32 QuarterTurn = 0x100;
		constexpr int32 Resting = 0x200;
		constexpr int32 Chosen = 0x400;
		constexpr int32 LampSize = 4;
		constexpr int32 MostCount = FSecondGameOptions::MostPlayers;
		Stage.BeginPicture();
		Stage.BeginLetters();
		Stage.WriteHeader(Menus.Text(MenuText::ChoosePlayerCount));
		Stage.WriteHeadline(Menus.Text(MenuText::Players));
		Stage.Write(FTextPlace::Middle(0, Stage.Height() / 4), Filled(Menus.Text(MenuText::PlayerCount), {Count}));
		Stage.EndLetters();
		const FDrawContext& C = Stage.OnScreen();
		const auto RowOf = [this](int32 Number) { return Stage.Width() / 3 + Number * (Stage.Height() / 12); };
		// The chosen one lies over the others.
		for (int32 Place = 0; Place < MostCount; ++Place)
		{
			const int32 Number = (Count + Place) % MostCount;
			const bool bIsChosen = Number + 1 == Count;
			const FWrittenLetter Letter{.Number = Stage.FirstLetter() + LetterOne + Number, .Colour = bIsChosen ? static_cast<int32>(Stage.Luck.Next() & 7) << 4 : 0, .Grey = bIsChosen ? 0 : FWrittenLetter::GreyText};
			const int32 Wave = Sine(Stage.Clock.Milliseconds() / 4 + Number * QuarterTurn) / PartOfWave;
			const int32 Zoom = Stage.Height() * (Wave + (bIsChosen ? Chosen : Resting)) / PartOfWave;
			const FLoadedFrame& Frame = C.Bank.Drawn(Letter.Number);
			DrawZoomedLetter(C, Letter, Stage.Left() + Stage.Width() / 2 - Frame.Width * Zoom / PartOfWave, RowOf(Number) - Frame.Height * Zoom / PartOfWave, Zoom);
		}
		Stage.EndPicture({LogoLamp, Stage.LampAt(Stage.Width() / 2, RowOf(Count - 1), Bar, LampSize)});
	}

	void FPlayersPicture::DrawPlayers(const FPlayersCursor& Cursor, int32 Count)
	{
		Stage.BeginPicture();
		Stage.BeginLetters();
		Stage.WriteHeader(HeaderOf(Cursor));
		Stage.WriteHeadline(Cursor.Open ? Filled(Menus.Text(MenuText::SetUpPlayer), {*Cursor.Open + 1}) : Menus.Text(MenuText::SetUpPlayers));
		const std::optional<FMenuLamp> OnPlayer = DrawAll(Cursor, Count);
		const FMenuLamp OnLine = Cursor.Open ? DrawOne(Cursor, Count) : DrawLines(Cursor, Count);
		Stage.EndLetters();
		Stage.EndPicture(OnPlayer ? std::initializer_list<FMenuLamp>{LogoLamp, OnLine, *OnPlayer} : std::initializer_list<FMenuLamp>{LogoLamp, OnLine});
	}

	std::string_view FPlayersPicture::HeaderOf(const FPlayersCursor& Cursor) const
	{
		int32 Text = MenuText::PressToChange;
		if (!Cursor.Open)
		{
			Text = Cursor.Row == ERow::First ? MenuText::PressToChange : MenuText::PressToStart;
		}
		else if (Cursor.Column == EColumn::Name && Cursor.Row != ERow::Done)
		{
			Text = Cursor.Row == ERow::First ? MenuText::TypeName : MenuText::ChooseCharacter;
		}
		return Menus.Text(Text);
	}

	std::optional<FMenuLamp> FPlayersPicture::DrawAll(const FPlayersCursor& Cursor, int32 Count)
	{
		constexpr std::size_t DotsForName = 7;
		constexpr int32 GlowOfOpen = 0xc;
		constexpr int32 GlowOfChosen = 0x10;
		const FDrawContext& C = Stage.OnPage();
		const int32 RabbitY = Stage.Height() * 6 / 16;
		const int32 Shining = Cursor.Open.value_or(Cursor.Column);
		std::optional<FMenuLamp> Lamp;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const FLocalPlayer& Player = Players[static_cast<std::size_t>(Index)];
			const int32 Aside = AsideOf(Stage, Index, Count);
			const auto Write = [&](int32 Y, const std::string& Text) { Stage.Write(FTextPlace::Middle(Aside, Y), Text); };
			if (Index == Shining)
			{
				Write(Stage.Height() / 5, "#" + std::to_string(Index + 1));
				Lamp = Stage.LampAt(Stage.Width() / 2 + Aside, RabbitY, FMenuLamp::EKind::Glow, Cursor.Open ? GlowOfOpen : GlowOfChosen);
			}
			else
			{
				Stage.WriteGrey(FTextPlace::Middle(Aside, Stage.Height() / 5), "#" + std::to_string(Index + 1));
			}
			// The first game's Jazz is painted smaller than they are, and so are figures as they are in play.
			const bool bFirstJazz = Player.Rabbit == FLocalPlayer::FirstJazz;
			const int32 Frame = bFirstJazz ? Stage.FrameOfFirstJazz(Pose::Stands, 0) : Stage.FrameOf(Rabbits, Player.Rabbit);
			if (const int32 Own = Menus.Own.NumberOf(Player.Own))
			{
				ShowFigure(C, Menus.Own.CardOf(Own), Player.Colours, Stage.Width() / 2 + Aside, RabbitY, AsPainted * 2);
			}
			else if (FFrameItem* const Item = ShowScaled(C, Frame, Stage.Width() / 2 + Aside, RabbitY, bFirstJazz ? AsPainted * 2 : AsPainted))
			{
				Item->Ink.Colours = C.Colours.Find(bFirstJazz ? EColours::FirstJazzInMenus : EColours::PlayerInMenus, static_cast<int32>(Player.Colours));
			}
			Write(RabbitY + Stage.Height() / 8, Player.Name.empty() ? Dots(DotsForName) : "#" + Player.Name);
		}
		return Lamp;
	}

	FMenuLamp FPlayersPicture::DrawLines(const FPlayersCursor& Cursor, int32 Count)
	{
		const int32 PlayerY = Stage.Height() * 10 / 16 + Stage.Height() / 8;
		const int32 StartY = PlayerY + Stage.Height() / 8;
		bool bAllReady = true;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			bAllReady = bAllReady && IsReady(Index, Count);
		}
		const std::string Change = Filled(Menus.Text(MenuText::ChangePlayer), {Cursor.Column + 1});
		const std::string& Start = Menus.Text(MenuText::StartGame);
		const bool bOnStart = Cursor.Row == ERow::Done;
		if (bOnStart)
		{
			Stage.Write(FTextPlace::Middle(0, PlayerY), Change);
		}
		else
		{
			WriteLively(FTextPlace::Middle(0, PlayerY), Change);
		}
		if (!bAllReady)
		{
			Stage.WriteGrey(FTextPlace::Middle(0, StartY), Start);
		}
		else if (bOnStart)
		{
			WriteLively(FTextPlace::Middle(0, StartY), Start);
		}
		else
		{
			Stage.Write(FTextPlace::Middle(0, StartY), Start);
		}
		return Stage.LampAt(Stage.Width() / 2, bOnStart ? StartY : PlayerY, Bar);
	}

	FMenuLamp FPlayersPicture::DrawOne(const FPlayersCursor& Cursor, int32 Count)
	{
		constexpr std::size_t DotsForName = 9;
		constexpr std::array<std::pair<int32, int32>, FLocalPlayer::FirstJazz> Names{{{8, 0}, {0xa, 4}, {9, 0}}};
		constexpr int32 SmallName = 0x40;
		constexpr int32 AboveFoot = 16;
		const FLocalPlayer& Player = Players[static_cast<std::size_t>(*Cursor.Open)];
		const bool bInFirstColumn = Cursor.Column == 0;
		const int32 LeftX = Stage.Width() / 64;
		const FTextPlace NamePlace = FTextPlace::Left(Stage.Width() / 4 - Stage.Width() / 16, FirstFieldY(Stage));
		WriteCaption(LeftX, NamePlace.Y, MenuText::Name);
		const std::string Name = Player.Name.empty() ? Dots(DotsForName) : "#" + Player.Name;
		FMenuLamp Lamp;
		if (Cursor.Row == ERow::First && bInFirstColumn)
		{
			WriteLively(NamePlace, Name + ((Stage.Clock.Milliseconds() & 0x80) != 0 ? "_" : ""));
			Lamp = Stage.LampAt(NamePlace.X, NamePlace.Y, Bar);
		}
		else
		{
			Stage.Write(NamePlace, Name);
		}
		const int32 CharacterY = SecondFieldY(Stage);
		WriteCaption(LeftX, CharacterY, MenuText::Character);
		if (const int32 Own = Menus.Own.NumberOf(Player.Own))
		{
			ShowCardName(Stage, Menus.Own.CardOf(Own), Stage.Width() / 4, CharacterY, SmallName, 0, Stage.Width() * 3 / 8);
		}
		else if (Player.Rabbit == FLocalPlayer::FirstJazz)
		{
			ShowFirstJazzName(Stage, Stage.Width() / 4, CharacterY, SmallName, 0);
		}
		else
		{
			const auto [Animation, Frame] = Names[static_cast<std::size_t>(Player.Rabbit)];
			ShowScaled(Stage.OnPage(), Stage.FrameOf(Animation, Frame), Stage.Width() / 4, CharacterY, SmallName);
		}
		if (Cursor.Row == ERow::Second && bInFirstColumn)
		{
			Lamp = Stage.LampAt(Stage.Width() / 4, CharacterY, Bar);
		}
		const FMenuLamp OnColours = DrawColours(Cursor, Player);
		const FMenuLamp OnControls = DrawControls(Cursor, Count);
		const FTextPlace DonePlace = FTextPlace::Middle(0, Stage.Height() - Stage.Height() / 32 - AboveFoot);
		Stage.WriteLine(DonePlace, Menus.Text(MenuText::Done), Cursor.Row == ERow::Done, FMenuStage::Gentle);
		if (Cursor.Row == ERow::Done)
		{
			return Stage.LampAt(Stage.Width() / 2, DonePlace.Y, Bar);
		}
		return bInFirstColumn ? Lamp : Cursor.Row == ERow::First ? OnColours : OnControls;
	}

	FMenuLamp FPlayersPicture::DrawColours(const FPlayersCursor& Cursor, const FLocalPlayer& Player)
	{
		constexpr int32 RangeCount = 4;
		const int32 X = Stage.Width() * 9 / 16 + Stage.Width() / 64;
		const int32 Y = FirstFieldY(Stage);
		const int32 Apart = Stage.Width() / 32;
		WriteCaption(Stage.Width() / 2, Y, MenuText::Colour);
		for (int32 Range = 0; Range < RangeCount; ++Range)
		{
			ShowScaled(Stage.OnPage(), Stage.FrameOf(Blots, PlayerColourKind(Player.Colours, Range)), X + Range * Apart, Y, AsPainted);
		}
		const int32 OwnX = X + RangeCount * Apart;
		Stage.Write(FTextPlace::Left(OwnX, Y), Menus.Text(MenuText::OwnColours), EFont::MenuSmall);
		return Cursor.Column == EColumn::OwnColours ? Stage.LampAt(OwnX + 2 * Apart, Y, Bar)
													: Stage.LampAt(X + (Cursor.Column - EColumn::FirstColour) * Apart, Y, FMenuLamp::EKind::Disc);
	}

	FMenuLamp FPlayersPicture::DrawControls(const FPlayersCursor& Cursor, int32 Count)
	{
		const int32 Ticks = Stage.Clock.Ticks();
		const FTextPlace Place = FTextPlace::Left(Stage.Width() * 9 / 16, SecondFieldY(Stage));
		WriteCaption(Stage.Width() / 2, Place.Y, MenuText::Control);
		const EControlSet Controls = Players[static_cast<std::size_t>(*Cursor.Open)].Controls;
		std::string_view Text = Menus.Text(MenuText::Keyboard + static_cast<int32>(Controls));
		if (IsTaken(*Cursor.Open, Count))
		{
			Text = (Ticks & 0x1f) < 0xc ? std::string_view() : Text;
		}
		else if (!IsThere(Controls) && (Ticks & 0x3f) < 0x20)
		{
			Text = Menus.Text(MenuText::NotConnected);
		}
		const bool bIsChosen = Cursor.Row == ERow::Second && Cursor.Column == EColumn::Control;
		Stage.WriteLine(Place, Text, bIsChosen, FMenuStage::Gentle);
		return Stage.LampAt(Place.X + Stage.Height() / 8, Place.Y, Bar);
	}

	void FPlayersPicture::WriteLively(FTextPlace Place, std::string_view Text)
	{
		FLetters(Stage.OnPage(), EFont::MenuLarge, Stage.NextKey()).WriteCircling(Place, Stage.Clock.Milliseconds() / 2, FMenuStage::Lively, Text);
	}

	void FPlayersPicture::WriteCaption(int32 X, int32 FieldY, int32 Text)
	{
		Stage.Write(FTextPlace::Left(X, FieldY - Stage.Height() / 16), Menus.Text(Text));
	}
}
