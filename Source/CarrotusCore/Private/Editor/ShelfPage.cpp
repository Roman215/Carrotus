#include "Editor/ShelfPage.h"

#include "Episodes/LevelBuild.h"

#include <algorithm>
#include <format>

namespace Carrotus::Editor
{
	namespace
	{
		constexpr int32 BarHeight = 26;
		constexpr int32 Edge = 10;
		constexpr int32 TitleHeight = 22;
		constexpr int32 CardHeight = 64;
		constexpr int32 LeastCardWidth = 190;
		constexpr int32 Between = 6;

		std::string Counted(std::size_t Count, std::string_view One) { return std::format("{} {}{}", Count, One, Count == 1 ? "" : "s"); }
	}

	FShelfPage::FShelfPage(FFrame& Frame, FUiInput& Input, FDesk& InDesk, IShellHost& InHost) : FEditorPage(Frame, Input), Desk(InDesk), Host(InHost), Planets(Pictures)
	{
		Gather();
	}

	void FShelfPage::Gather()
	{
		Parts = {{"Your Episodes", {}}, {"From Your Mods", {}}};
		const std::filesystem::path Own = Episodes::FolderOfEpisodes(Host.PlayersFolder());
		for (const Episodes::FOwnEpisode& Episode : Episodes::FindEpisodes(Host.PlayersFolder(), Host.Settings().ModOptions))
		{
			std::size_t Levels = 0;
			std::ranges::for_each(Episode.Worlds, [&Levels](const Episodes::FOwnWorld& World) { Levels += World.Levels.size(); });
			FCard Card{.Name = Episode.Name, .Below = Counted(Episode.Worlds.size(), "world") + ", " + Counted(Levels, "level"), .Game = Episode.Game, .Where = Episode.PlanetOf(0), .Own = Episode};
			Card.bIsPlayers = Episode.Folder.parent_path() == Own;
			Card.Below += !Card.bIsPlayers && !Episode.Author.empty() ? "\nby " + Episode.Author : "";
			Parts[Card.bIsPlayers ? 0 : 1].Cards.push_back(std::move(Card));
		}
		for (const FEdition& Edition : KnownEditions())
		{
			const std::optional<FInstalledEdition> Installed = Host.Installed(Edition.Id);
			if (!Installed)
			{
				continue;
			}
			FPart& Part = Parts.emplace_back(FPart{std::string(Edition.Title), {}});
			for (const FGameEpisode& Episode : ListEpisodes(*Installed))
			{
				Part.Cards.push_back({.Name = Episode.Name, .Below = "Opens as a copy", .Game = Edition.Game, .Where = Episodes::FGameLevel{Edition.Id, Episode.FirstLevel}, .OfGame = Episode});
			}
		}
		std::erase_if(Parts, [this](const FPart& Part) { return Part.Cards.empty() && &Part != Parts.data(); });
	}

	void FShelfPage::OpenCard(const FCard& Card)
	{
		if (Card.OfGame)
		{
			const std::optional<FInstalledEdition> Installed = Host.Installed(Card.OfGame->Edition);
			if (Installed)
			{
				Desk.Open(FOpenEpisode::CopyOf(*Installed, *Card.OfGame, FDesk::PlanetsOf(Host)));
			}
			return;
		}
		Desk.Open(Card.bIsPlayers ? FOpenEpisode(*Card.Own) : FOpenEpisode::CopyOf(*Card.Own));
	}

	void FShelfPage::StepCard(FCard& Card, const FBox& Box)
	{
		const bool bIsOver = Ui.IsOver(Box);
		Ui.Panel(Box);
		if (bIsOver)
		{
			Painter.Outline({Box.X + 1, Box.Y + 1, Box.Width - 2, Box.Height - 2}, Shade::OrangeLight);
		}
		Planets.Paint(Ui, Desk, Host, Card.Where, Box.X + 5, Box.Y + 6);
		const int32 X = Box.X + FPlanetImages::Width + 12;
		const int32 Width = Box.X + Box.Width - X - 6;
		const int32 Y = Ui.Lines(Card.Name, {X, Box.Y + 8, Width, 0}, Shade::White);
		Ui.Lines(Card.Below, {X, Y + 2, Width, 0}, Shade::Middle);
		const std::string_view Flag = Card.Game == EGame::Jazz1 ? "Jazz 1" : "Jazz 2";
		Ui.Text(Flag, Box.X + Box.Width - Painter.WidthOf(Flag) - 6, Box.Y + Box.Height - 14, Card.Game == EGame::Jazz1 ? Shade::GreenLight : Shade::BlueLight);
		if (Ui.IsClicked(Box))
		{
			OpenCard(Card);
		}
	}

	int32 FShelfPage::StepPart(FPart& Part, bool bIsFirst, const FBox& Box, int32 Y)
	{
		Painter.WriteShaded(Part.Title, Box.X, Y + 6, Shade::OrangeLight);
		Painter.Fill({Box.X + Painter.WidthOf(Part.Title) + 8, Y + 10, std::max(Box.Width - Painter.WidthOf(Part.Title) - 8, 0), 1}, Shade::PanelLight);
		Y += TitleHeight;
		const int32 Across = std::max((Box.Width + Between) / (LeastCardWidth + Between), 1);
		const int32 Width = (Box.Width + Between) / Across - Between;
		// The player's own begin with the way to a new one.
		const int32 Before = bIsFirst ? 1 : 0;
		const int32 Count = static_cast<int32>(Part.Cards.size()) + Before;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const FBox Card{Box.X + Index % Across * (Width + Between), Y + Index / Across * (CardHeight + Between), Width, CardHeight};
			if (Common(Card, Painter.Window()).IsEmpty())
			{
				continue;
			}
			if (Index < Before)
			{
				if (Ui.Button(Card, {.Icon = EIcon::Plus, .Text = "New Episode", .Tone = ETone::Go}))
				{
					List.Open(0, "New Episode", {{.Text = "For Jazz Jackrabbit 1", .Beside = "its menus, its moves"}, {.Text = "For Jazz Jackrabbit 2", .Beside = "its menus, its moves"}});
				}
				continue;
			}
			StepCard(Part.Cards[static_cast<std::size_t>(Index - Before)], Card);
			if (Desk.Episode)
			{
				break;
			}
		}
		return Y + (Count + Across - 1) / Across * (CardHeight + Between) + 6;
	}

	bool FShelfPage::Step(FDisplaySize Area, const FStepInput& Input)
	{
		BeginStep(Area, Input);
		Planets.ShowColours(Painter);
		Ui.SetBlocked(List.IsOpen());
		const FBox& Whole = Painter.Whole();
		Painter.Fill(Whole, Shade::Ground);
		const FBox Body{Edge, BarHeight, Whole.Width - Edge - 2, Whole.Height - BarHeight};
		const FBox Shown = Ui.ScrollArea("shelf", Body, Desk.ShelfScroll, Height, 40);
		Painter.Push(Shown);
		int32 Y = Shown.Y + 4 - Desk.ShelfScroll.At;
		for (std::size_t Index = 0; Index < Parts.size() && !Desk.Episode; ++Index)
		{
			Y = StepPart(Parts[Index], Index == 0, {Shown.X, 0, Shown.Width - Edge, 0}, Y);
		}
		Height = Y + Desk.ShelfScroll.At - Shown.Y;
		Painter.Pop();

		Ui.Panel({0, 0, Whole.Width, BarHeight});
		int32 X = 4;
		bool bStays = !Ui.ButtonAt(X, 3, {.Icon = EIcon::Back, .Hint = "Leave the editor (Esc)"});
		Painter.WriteShaded("Episode Editor", X + 6, 10, Shade::White);
		if (Host.CanShowFiles())
		{
			constexpr int32 FolderWidth = 104;
			if (Ui.Button({Whole.Width - FolderWidth - 4, 3, FolderWidth, FUi::ButtonHeight}, {.Icon = EIcon::Folder, .Text = "Open Folder", .Hint = "Where your episodes lie"}))
			{
				const std::filesystem::path Folder = Episodes::FolderOfEpisodes(Host.PlayersFolder());
				std::error_code Error;
				std::filesystem::create_directories(Folder, Error);
				Host.ShowFile(Folder);
			}
		}
		if (List.IsOpen())
		{
			Ui.SetBlocked(false);
			if (const std::optional<int32> Answer = List.Step(Ui))
			{
				Desk.Open(FOpenEpisode::New(*Answer == 0 ? EGame::Jazz1 : EGame::Jazz2));
			}
		}
		else if (Ui.Hand().IsKeyPressed("Escape") || Ui.Hand().IsKeyPressed("Gamepad_FaceButton_Right"))
		{
			bStays = false;
		}
		EndStep();
		return bStays;
	}
}
