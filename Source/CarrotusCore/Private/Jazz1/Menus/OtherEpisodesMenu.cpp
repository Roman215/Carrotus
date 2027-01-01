#include "Episodes/EpisodeWays.h"
#include "Jazz1/Menus/EpisodeWindow.h"
#include "Jazz1/Menus/GameChoice.h"
#include "Jazz1/Menus/MessageBoxes.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int32 RowCount = 10;

		/** The lines there is room for, from one of the episodes on. */
		std::vector<FEpisodeLine> LinesFrom(const FFont& Font, std::span<const FOtherEpisode> Episodes, int32 First)
		{
			constexpr int32 RoomForName = 142;
			std::vector<FEpisodeLine> Lines;
			for (const FOtherEpisode& Episode : Episodes.subspan(static_cast<std::size_t>(First)))
			{
				const int32 Row = static_cast<int32>(Lines.size());
				if (Row < RowCount)
				{
					Lines.push_back({EpisodeLineX, EpisodeLineY + Row * EpisodeRowHeight, {}, Shortened(Font, Episode.Name, ELetters::Capitals, RoomForName), !Episode.bIsLocked});
				}
			}
			return Lines;
		}

		/** The game's name, or who has made it. */
		std::string OriginOf(const FOtherEpisode& Episode)
		{
			return !Episodes::IsOwn(Episode.Key) ? std::string(EditionOf(Episode.Game).Title) : Episode.Author.empty() ? std::string() : "by " + Episode.Author;
		}

		/** Under the picture, in two lines where it is too long for one, and none of them a number alone. */
		void DrawOrigin(const FMenus& Menus, FMenuPage& Page, std::string First)
		{
			constexpr int32 TextX = 7;
			constexpr int32 TextY = 4;
			constexpr int32 Room = 144;
			constexpr std::size_t LeastLetters = 2;
			const FFont& Font = Menus.Art.Font;
			std::string Second;
			while ((TextWidth(Font, First) > Room || (!Second.empty() && Second.size() < LeastLetters)) && First.find(' ') != std::string::npos)
			{
				const std::size_t Space = First.rfind(' ');
				Second = First.substr(Space + 1) + (Second.empty() ? "" : " ") + Second;
				First.resize(Space);
			}
			int32 Y = EpisodeLineYBeside;
			for (const std::string& Line : {First, Second})
			{
				ClearEpisodeLine(Page, EpisodeLineXBeside, Y);
				DrawText(Page, Font, Shortened(Font, Line, ELetters::Capitals, Room), EpisodeLineXBeside + TextX, Y + TextY, MenuInk::Lit);
				Y += EpisodeRowHeight;
			}
		}

		void DrawAll(const FMenus& Menus, FMenuPage& Page, std::span<const FOtherEpisode> Episodes, int32 First, int32 Choice)
		{
			for (int32 Row = 0; Row < RowCount; ++Row)
			{
				ClearEpisodeLine(Page, EpisodeLineX, EpisodeLineY + Row * EpisodeRowHeight);
			}
			DrawEpisodeLines(Menus, Page, LinesFrom(Menus.Art.Font, Episodes, First), Choice - First, -1);
			DrawOrigin(Menus, Page, OriginOf(Episodes[static_cast<std::size_t>(Choice)]));
		}
	}

	TScript<std::optional<std::size_t>> ChooseOtherEpisode(FMenus& Menus, std::span<const FOtherEpisode> Episodes, std::string Title)
	{
		FMenuScreen& Screen = Menus.Screen;
		const int32 Count = static_cast<int32>(Episodes.size());
		FEpisodePictures Pictures(Menus);
		for (const FOtherEpisode& Episode : Episodes)
		{
			Pictures.Add(Episode.Picture);
		}
		int32 First = 0;
		int32 Choice = 0;
		co_await OpenEpisodeWindow(Menus, std::move(Title), Pictures, Choice, [&](FMenuPage& Page) { DrawAll(Menus, Page, Episodes, First, Choice); });
		bool bIsChosen = false;
		while (true)
		{
			co_await Screen.MoveBackground(Screen.Shown);
			const int32 By = Menus.Keys.Take(MenuKey::Down | MenuKey::Right) ? 1 : Menus.Keys.Take(MenuKey::Up | MenuKey::Left) ? -1 : 0;
			const bool bGoesBack = Menus.Keys.Take(MenuKey::Escape);
			const bool bChooses = Menus.Keys.Take(MenuKey::Space | MenuKey::Enter);
			Menus.Keys.ForgetTouch();
			if (By != 0)
			{
				Menus.Host.StartSound(EMenuSound::Move);
				const int32 Last = std::exchange(Choice, (Choice + By + Count) % Count);
				First = std::clamp(First, std::max(Choice - RowCount + 1, 0), Choice);
				Screen.TakeOffSnow();
				DrawAll(Menus, Screen.Shown, Episodes, First, Choice);
				co_await Screen.MoveBackground(Screen.Shown);
				co_await Pictures.Turn(Menus, Last, Choice, By > 0);
				Screen.TakeOffSnow();
			}
			else if (bChooses && Episodes[static_cast<std::size_t>(Choice)].bIsLocked)
			{
				Menus.Host.StartSound(EMenuSound::Choose);
				co_await ShowOverEpisodes(Menus, "not yet", {{{}, "Play the previous episode first", {}}});
			}
			else if (bChooses || bGoesBack)
			{
				Menus.Host.StartSound(EMenuSound::Choose);
				bIsChosen = bChooses;
				break;
			}
		}
		co_await LeaveEpisodeWindow(Menus);
		co_return bIsChosen ? std::optional(static_cast<std::size_t>(Choice)) : std::nullopt;
	}
}
