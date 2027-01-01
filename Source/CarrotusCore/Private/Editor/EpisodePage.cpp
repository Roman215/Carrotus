#include "Editor/EpisodePage.h"

#include "Editor/PlayerNames.h"

#include <algorithm>
#include <cstdlib>
#include <limits>

namespace Carrotus::Editor
{
	using Episodes::FLevelHead;

	namespace
	{
		constexpr int32 BarHeight = 26;
		constexpr int32 Edge = 8;
		constexpr int32 Between = 6;
		constexpr int32 HeadWidth = 146;
		constexpr int32 HeadHeight = 104;
		constexpr int32 CardWidth = FLevelSketcher::Width + 10;
		constexpr int32 FieldHeight = 17;
		constexpr int32 WayHeight = 15;
		constexpr int32 CardHeight = 5 + FLevelSketcher::Height + 3 + FieldHeight + 2 + 2 * WayHeight + 4;
		constexpr std::size_t LongestName = 48;
	}

	FEpisodePage::FEpisodePage(FFrame& Frame, FUiInput& Input, FDesk& InDesk, IShellHost& InHost, FLevelSketcher& InSketcher)
		: FEditorPage(Frame, Input), Desk(InDesk), Host(InHost), Sketcher(InSketcher), Planets(Pictures)
	{
	}

	std::string FEpisodePage::NameOf(const std::string& Level) const
	{
		const std::optional<FLevelHead> Head = Desk.HeadOf(Level);
		return Head && !Head->Name.empty() ? Head->Name : Level;
	}

	void FEpisodePage::SeeTo(const std::string& Level)
	{
		constexpr std::size_t MostSets = 90;
		const uint32 Version = Desk.VersionOf(Level) + 1;
		const auto [Found, bIsNew] = Seen.try_emplace(Level);
		FSeen& Is = Found->second;
		Is.Colours = bIsNew ? Seen.size() - 1 : Is.Colours;
		if (Is.Version == Version || bHasPainted || Is.Colours >= MostSets * LevelsPerSet)
		{
			return;
		}
		bHasPainted = true;
		Is.Version = Version;
		if (const std::optional<FLevelSketch> Sketch = Sketcher.Paint(Desk, Host, Level))
		{
			ColoursOfSketches.resize(std::max(ColoursOfSketches.size(), Is.Colours / LevelsPerSet + 1));
			FColourSet& Set = ColoursOfSketches[Is.Colours / LevelsPerSet];
			std::ranges::copy(Sketch->Colours, Set.begin() + static_cast<std::ptrdiff_t>(Is.Colours % LevelsPerSet * FLevelSketch::MostColours));
			Painter.UseColours(std::numeric_limits<uint8>::max() - Is.Colours / LevelsPerSet, Set);
			Is.Image = Pictures.Add(Sketch->Width, Sketch->Height, Sketch->Pixels);
			Is.Width = Sketch->Width;
			Is.Height = Sketch->Height;
		}
	}

	void FEpisodePage::PaintSketch(const std::string& Level, const FBox& Box, uint8 Own)
	{
		SeeTo(Level);
		const FSeen& Is = Seen.at(Level);
		FInk Ink;
		Ink.Colours = static_cast<uint8>(std::numeric_limits<uint8>::max() - Is.Colours / LevelsPerSet);
		Ink.Set = static_cast<uint8>(Is.Colours % LevelsPerSet * FLevelSketch::MostColours);
		Ink.Own = Own;
		Ink.Below = static_cast<uint8>(FInk::AllQuarters - Own);
		Painter.Image(Is.Image, Box.X + (Box.Width - Is.Width) / 2, Box.Y + (Box.Height - Is.Height) / 2, Ink);
	}

	void FEpisodePage::StepBar(const FBox& Box)
	{
		constexpr int32 Y = 4;
		constexpr int32 PlayWidth = 74;
		Ui.Panel(Box);
		int32 X = 4;
		if (Ui.ButtonAt(X, 3, {.Icon = EIcon::Back, .Hint = "To all episodes (Esc)"}))
		{
			Wish = EWish::Leave;
		}
		X += 4;
		const int32 NameWidth = std::clamp(Box.Width / 5, 100, 240);
		std::string Text = Episode().Name;
		if (EditText("episode", {X, Y, NameWidth, 18}, Text, LongestName) && !Text.empty())
		{
			Desk.Episode->Change().Name = Text;
		}
		Ui.Hint({X, Y, NameWidth, 18}, "The episode's name");
		X += NameWidth + 6;
		Ui.Text("by", X, 10);
		X += 14;
		const int32 AuthorWidth = std::clamp(Box.Width / 8, 60, 160);
		Text = Episode().Author;
		if (EditText("author", {X, Y, AuthorWidth, 18}, Text, LongestName))
		{
			Desk.Episode->Change().Author = Text;
		}
		Ui.Hint({X, Y, AuthorWidth, 18}, "Who made it");
		X += AuthorWidth + 8;
		for (const auto& [Game, Name] : {std::pair(EGame::Jazz1, "Jazz 1"), std::pair(EGame::Jazz2, "Jazz 2")})
		{
			if (Ui.ButtonAt(X, 3, {.Text = Name, .Hint = "In whose menus it is, and by whose rules everybody moves", .bOn = Episode().Game == Game}))
			{
				Desk.SetGame(Game);
			}
		}
		int32 Right = Box.Width - PlayWidth - 4;
		if (Ui.Button({Right, 3, PlayWidth, FUi::ButtonHeight}, {.Icon = EIcon::Play, .Text = "Play It", .Hint = "From its first level on", .bEnabled = !Desk.FirstLevel().empty(), .Tone = ETone::Go}))
		{
			Wish = EWish::Play;
		}
		constexpr int32 WhoWidth = 78;
		Right -= WhoWidth + 6;
		if (Right > X && Ui.Button({Right, 3, WhoWidth, FUi::ButtonHeight}, {.Text = NameOfPlayer(Host, Desk.Who), .Hint = "Who you are when you play or try a level"}))
		{
			AskWho();
		}
		constexpr int32 DifficultyWidth = 58;
		Right -= DifficultyWidth + 2;
		if (Right > X && Ui.Button({Right, 3, DifficultyWidth, FUi::ButtonHeight}, {.Text = DifficultyNames[static_cast<std::size_t>(Desk.Difficulty)], .Hint = "How hard it is then"}))
		{
			std::vector<FListDialog::FLine> Lines;
			std::ranges::transform(DifficultyNames, std::back_inserter(Lines), [](std::string_view Name) { return FListDialog::FLine{.Text = std::string(Name)}; });
			List.Open(EList::Difficulty, "Difficulty", std::move(Lines), Desk.Difficulty);
		}
	}

	bool FEpisodePage::StepHead(int32 World, const FBox& Box)
	{
		const Episodes::FOwnWorld& Is = Episode().Worlds[static_cast<std::size_t>(World)];
		const auto Count = static_cast<int32>(Episode().Worlds.size());
		std::string Name = Is.Name;
		if (EditText("world " + std::to_string(World), {Box.X, Box.Y, Box.Width - Between, FieldHeight}, Name, LongestName))
		{
			Desk.Episode->Change().Worlds[static_cast<std::size_t>(World)].Name = Name;
		}
		const FBox Planet{Box.X, Box.Y + FieldHeight + 4, FPlanetImages::Width + 6, FPlanetImages::Height + 6};
		std::optional<Episodes::FGameLevel> There = Is.Planet;
		if (!There && !Is.Levels.empty())
		{
			const std::optional<FLevelHead> First = Desk.HeadOf(Is.Levels.front());
			There = First ? std::optional(First->Model) : std::nullopt;
		}
		if (Ui.IsOver(Planet))
		{
			Painter.Outline(Planet, Shade::OrangeLight);
		}
		Planets.Paint(Ui, Desk, Host, There, Planet.X + 3, Planet.Y + 3);
		Ui.Hint(Planet, "The planet one flies to: press for another");
		if (Ui.IsClicked(Planet))
		{
			AskPlanet(World);
		}
		int32 X = Planet.X + Planet.Width + 6;
		const int32 Y = Planet.Y + 4;
		const std::string Told = std::to_string(Is.Levels.size()) + (Is.Levels.size() == 1 ? " level" : " levels");
		Ui.Text(Told, X, Y, Shade::Middle);
		const auto Swap = [this, World](int32 Other)
		{
			std::vector<Episodes::FOwnWorld>& Worlds = Desk.Episode->Change().Worlds;
			std::swap(Worlds[static_cast<std::size_t>(World)], Worlds[static_cast<std::size_t>(Other)]);
		};
		if (Ui.ButtonAt(X, Y + 14, {.Icon = EIcon::Up, .Hint = "This world comes earlier", .bEnabled = World > 0}))
		{
			Swap(World - 1);
			return false;
		}
		if (Ui.ButtonAt(X, Y + 14, {.Icon = EIcon::Down, .Hint = "This world comes later", .bEnabled = World + 1 < Count}))
		{
			Swap(World + 1);
			return false;
		}
		X = Planet.X + Planet.Width + 6;
		if (Ui.ButtonAt(X, Y + 36, {.Icon = EIcon::Trash, .Hint = "Take this world out", .bEnabled = Count > 1}))
		{
			AboutWorld = World;
			if (Is.Levels.empty())
			{
				std::vector<Episodes::FOwnWorld>& Worlds = Desk.Episode->Change().Worlds;
				Worlds.erase(Worlds.begin() + World);
				return false;
			}
			Question.Open(DropWorld, "Take This World Out?", "Its " + Told + " go with it. Their files stay in the episode's folder, in \"levels/removed\".", "Take It Out");
		}
		return true;
	}

	void FEpisodePage::StepPicture(const std::string& Level, const FLevelHead& Head, const FBox& Box)
	{
		Painter.Fill({Box.X - 1, Box.Y - 1, Box.Width + 2, Box.Height + 2}, Shade::Black);
		PaintSketch(Level, Box, FInk::AllQuarters);
		if (Head.bIsSecret)
		{
			Painter.Icon(EIcon::Secret, Box.X + Box.Width - IconSize - 1, Box.Y + 1);
		}
		const bool bIsOver = Ui.IsOver(Box);
		if (!bIsOver)
		{
			return;
		}
		Painter.Outline({Box.X - 1, Box.Y - 1, Box.Width + 2, Box.Height + 2}, Shade::OrangeLight);
		int32 X = Box.X + 2;
		const int32 Y = Box.Y + Box.Height - FUi::ButtonHeight - 2;
		const FBox Tools{X, Y, 4 * 22, FUi::ButtonHeight};
		if (Ui.ButtonAt(X, Y, {.Icon = EIcon::Play, .Hint = "Try it", .Tone = ETone::Go}))
		{
			Desk.Level = Level;
			Wish = EWish::Try;
		}
		if (Ui.ButtonAt(X, Y, {.Icon = EIcon::Copy, .Hint = "The same once more"}))
		{
			About = Level;
			Desk.DoubleLevel(About);
		}
		if (Ui.ButtonAt(X, Y, {.Icon = EIcon::Secret, .Hint = Head.bIsSecret ? "Put it on the way again" : "A secret level: only other levels' ways lead to it", .bOn = Head.bIsSecret}))
		{
			FLevelHead Now = Head;
			Now.bIsSecret = !Now.bIsSecret;
			Desk.SetHead(Level, Now);
		}
		if (Ui.ButtonAt(X, Y, {.Icon = EIcon::Trash, .Hint = "Take it out", .Tone = ETone::Danger}))
		{
			About = Level;
			Question.Open(DropLevel, "Take This Level Out?", NameOf(Level) + " goes out of the episode. Its file stays in the episode's folder, in \"levels/removed\".", "Take It Out");
		}
		if (!Ui.IsOver(Tools) && Ui.Hand().IsPressed(EPress::Main))
		{
			Dragged = Level;
			PressedX = Ui.Hand().X();
			PressedY = Ui.Hand().Y();
			bIsDragging = false;
			Ui.Hold("card");
		}
	}

	void FEpisodePage::StepWays(const std::string& Level, const FLevelHead& Head, const FBox& Box)
	{
		const std::string After = Desk.LevelAfter(Level);
		const auto Way = [&](int32 Row, EIcon Icon, const std::string& Name, std::string_view Hint, bool bIsSaid)
		{
			const FBox Line{Box.X, Box.Y + Row * WayHeight, Box.Width, WayHeight};
			const bool bIsOver = Ui.IsOver(Line);
			if (bIsOver)
			{
				Painter.Fill(Line, Shade::PanelLight);
			}
			Painter.Icon(Icon, Line.X, Line.Y - 1, !bIsSaid && !bIsOver);
			Ui.Text(Painter.Fitting(Name, Line.Width - IconSize - 4), Line.X + IconSize + 2, Line.Y + 4, bIsSaid ? Shade::White : Shade::Middle);
			Ui.Hint(Line, Hint);
			return Ui.IsClicked(Line);
		};
		if (Way(0, After.empty() ? EIcon::End : EIcon::Next, After.empty() ? "The end" : NameOf(After), "Where its end leads: press to change it", !Head.Next.empty()))
		{
			AskWay(EList::Next, Level);
		}
		if (Way(1, EIcon::Secret, Head.Secret.empty() ? "No secret way" : NameOf(Head.Secret), "Where its secret way leads: press to change it", !Head.Secret.empty()))
		{
			AskWay(EList::Secret, Level);
		}
	}

	void FEpisodePage::StepCard(const std::string& Level, FPlace Place, const FBox& Box)
	{
		Ui.Panel(Box);
		if (bIsDragging && Dragged == Level)
		{
			Painter.Tint(Box, Shade::Black, 2);
			return;
		}
		const std::optional<FLevelHead> Head = Desk.HeadOf(Level);
		if (!Head)
		{
			Ui.Lines(Level + ": this level's file makes no sense", {Box.X + 6, Box.Y + 8, Box.Width - 12, 0}, Shade::RedLight);
			return;
		}
		const FBox Picture{Box.X + 5, Box.Y + 5, FLevelSketcher::Width, FLevelSketcher::Height};
		const FBox Name{Box.X + 4, Picture.Y + Picture.Height + 3, Box.Width - 8, FieldHeight};
		FLevelHead Now = *Head;
		if (EditText("level " + Level, Name, Now.Name, LongestName))
		{
			Desk.SetHead(Level, Now);
		}
		StepWays(Level, Now, {Name.X, Name.Y + Name.Height + 2, Name.Width, 2 * WayHeight});
		// Last, as it can take the level out or put another before it.
		StepPicture(Level, Now, Picture);
		static_cast<void>(Place);
	}

	int32 FEpisodePage::StepWorld(int32 World, const FBox& Box, int32 Y)
	{
		const std::vector<std::string> Levels = Episode().Worlds[static_cast<std::size_t>(World)].Levels;
		const FBox Cards{Box.X + HeadWidth, 0, Box.Width - HeadWidth, 0};
		const int32 Across = std::max((Cards.Width + Between) / (CardWidth + Between), 1);
		const auto Count = static_cast<int32>(Levels.size());
		const int32 High = std::max((Count + Across) / Across * (CardHeight + Between), HeadHeight);
		if (Y + High < Painter.Window().Y || Y > Painter.Window().Y + Painter.Window().Height)
		{
			return Y + High + 10;
		}
		if (!StepHead(World, {Box.X, Y, HeadWidth, HeadHeight}))
		{
			return Y + High + 10;
		}
		for (int32 Index = 0; Index <= Count; ++Index)
		{
			const FBox Card{Cards.X + Index % Across * (CardWidth + Between), Y + Index / Across * (CardHeight + Between), CardWidth, CardHeight};
			const int32 Middle = Card.X + Card.Width / 2;
			const bool bIsUnder = Ui.Hand().X() >= Card.X - Between && Ui.Hand().X() < Card.X + Card.Width && Ui.Hand().Y() >= Card.Y && Ui.Hand().Y() < Card.Y + Card.Height + Between;
			if (bIsDragging && bIsUnder)
			{
				DropAt = FPlace{World, Index + (Index < Count && Ui.Hand().X() > Middle ? 1 : 0)};
			}
			if (Index < Count)
			{
				StepCard(Levels[static_cast<std::size_t>(Index)], {World, Index}, Card);
			}
			else if (Ui.Button({Card.X, Card.Y, Card.Width, std::min(Card.Height, HeadHeight)}, {.Icon = EIcon::Plus, .Text = "Level", .Hint = "Add a level to this world", .Tone = Desk.FirstLevel().empty() ? ETone::Go : ETone::Flat}))
			{
				AskSource(World);
			}
			if (DropAt == FPlace{World, Index})
			{
				Painter.Fill({Card.X - Between / 2 - 1, Card.Y, 3, Card.Height}, Shade::OrangeLight);
			}
		}
		Painter.Fill({Box.X, Y + High + 2, Box.Width, 1}, Shade::GroundLight);
		return Y + High + 10;
	}

	void FEpisodePage::StepDragging()
	{
		constexpr int32 FarEnough = 4;
		if (Dragged.empty())
		{
			return;
		}
		const FUiInput& Hand = Ui.Hand();
		bIsDragging = bIsDragging || std::abs(Hand.X() - PressedX) + std::abs(Hand.Y() - PressedY) > FarEnough;
		if (Hand.IsHeld(EPress::Main))
		{
			if (bIsDragging)
			{
				constexpr uint8 SeenThrough = 3;
				PaintSketch(Dragged, {Hand.X() - FLevelSketcher::Width / 2, Hand.Y() - FLevelSketcher::Height / 2, FLevelSketcher::Width, FLevelSketcher::Height}, SeenThrough);
				// Near an edge the page moves along.
				constexpr int32 Near = 24;
				constexpr int32 Way = 3;
				const int32 Bottom = Painter.Whole().Height;
				Desk.EpisodeScroll.At += Hand.Y() < BarHeight + Near ? -Way : Hand.Y() > Bottom - Near ? Way : 0;
			}
			return;
		}
		const std::string Level = std::exchange(Dragged, {});
		if (!std::exchange(bIsDragging, false))
		{
			Desk.Level = Level;
			Wish = EWish::Open;
		}
		else if (DropAt)
		{
			Desk.Episode->Move(Level, *DropAt);
		}
	}

	FEpisodePage::EWish FEpisodePage::Step(FDisplaySize Area, const FStepInput& Input)
	{
		Wish = EWish::None;
		bHasPainted = false;
		BeginStep(Area, Input);
		for (std::size_t Set = 0; Set < ColoursOfSketches.size(); ++Set)
		{
			Painter.UseColours(std::numeric_limits<uint8>::max() - Set, ColoursOfSketches[Set]);
		}
		Planets.ShowColours(Painter);
		const bool bIsAsking = List.IsOpen() || Question.IsOpen();
		Ui.SetBlocked(bIsAsking);
		const FBox& Whole = Painter.Whole();
		Painter.Fill(Whole, Shade::Ground);
		const FBox Body{Edge, BarHeight, Whole.Width - Edge - 2, Whole.Height - BarHeight};
		const FBox Shown = Ui.ScrollArea("worlds", Body, Desk.EpisodeScroll, Height, 40);
		Painter.Push(Shown);
		int32 Y = Shown.Y + 8 - Desk.EpisodeScroll.At;
		const std::optional<FPlace> DropBefore = std::exchange(DropAt, std::nullopt);
		for (int32 World = 0; World < static_cast<int32>(Episode().Worlds.size()); ++World)
		{
			Y = StepWorld(World, {Shown.X, 0, Shown.Width - Edge, 0}, Y);
		}
		DropAt = DropAt ? DropAt : bIsDragging ? std::nullopt : DropBefore;
		if (Ui.Button({Shown.X, Y, 100, FUi::ButtonHeight}, {.Icon = EIcon::Plus, .Text = "World"}))
		{
			std::vector<Episodes::FOwnWorld>& Worlds = Desk.Episode->Change().Worlds;
			Worlds.push_back({"World " + std::to_string(Worlds.size() + 1), {}, {}});
			Desk.EpisodeScroll.At += HeadHeight;
		}
		Height = Y + FUi::ButtonHeight + 10 + Desk.EpisodeScroll.At - Shown.Y;
		Painter.Pop();
		StepDragging();
		StepBar({0, 0, Whole.Width, BarHeight});
		if (bIsAsking)
		{
			Ui.SetBlocked(false);
			List.IsOpen() ? StepLists() : StepQuestion();
		}
		else if (!Ui.IsWriting() && (Ui.Hand().IsKeyPressed("Escape") || Ui.Hand().IsKeyPressed("Gamepad_FaceButton_Right")))
		{
			Wish = EWish::Leave;
		}
		EndStep();
		return Wish;
	}
}
