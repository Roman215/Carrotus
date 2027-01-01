#include "Jazz1/Menus/LoadMenu.h"

#include "Jazz1/Formats/SavedGame.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr std::string_view OtherGames = "Other Games";
		/** So many saved games are seen at once. */
		constexpr int32 MostRows = 7;

		/** Lines more than the original has make the window that much higher: one downwards, those of slots both ways. */
		FMenuList WindowFor(std::string Title, std::vector<std::string> Items, FLongList Long = {})
		{
			constexpr int32 OriginalLines = FSlots::Originals + 1;
			FMenuList List;
			List.Box = {0x3c, 0x28, 0x118, 0x92};
			List.RowHeight = 14;
			List.Title = std::move(Title);
			List.Items = std::move(Items);
			List.Long = Long;
			const int32 Lines = static_cast<int32>(List.Items.size()) - Long.Count + Long.Seen();
			List.Box.Bottom += std::max(Lines - OriginalLines, 0) * List.RowHeight;
			const int32 Higher = std::max(Long.Seen() - FSlots::Originals, 0) * List.RowHeight / 2;
			List.Box.Top -= Higher;
			List.Box.Bottom -= Higher;
			return List;
		}

		/** The window is wider where there are pictures to show. */
		void MakeRoomForPicture(FMenuList& List)
		{
			constexpr int32 WiderLeft = 0x30;
			constexpr int32 WiderRight = 0x1c;
			constexpr int32 FromEdge = 0x0c;
			constexpr int32 TitleHeight = 0x16;
			List.Box.Left -= WiderLeft;
			List.Box.Right += WiderRight;
			List.Picture.X = List.Box.Right - FromEdge - FSavedMoment::PictureWidth;
			List.Picture.Y = (List.Box.Top + TitleHeight + List.Box.Bottom - FSavedMoment::PictureHeight) / 2;
		}

		/** What is seen of the games is read when it comes to be seen. */
		void ReadSeen(FMenus& Menus, FMenuList& List, bool bHavePictures)
		{
			for (int32 Slot = List.Long.First; Slot < List.Long.First + List.Long.Seen(); ++Slot)
			{
				if (std::string& Item = List.Items[static_cast<std::size_t>(Slot)]; Item.empty())
				{
					const std::optional<FSavedName> Name = Menus.Host.SavedGame(Slot);
					Item = Name ? Name->Text : Menus.Art.Words.EmptySlot;
				}
			}
			List.Picture.Picture = bHavePictures && List.Choice < List.Long.Count ? Menus.Host.PictureOfSaved(List.Choice) : nullptr;
		}

		FMenuList SlotsIn(FMenus& Menus, bool bHasOthers)
		{
			const FMenuWords& Words = Menus.Art.Words;
			const FSlots Slots = Menus.Host.Slots();
			std::vector<std::string> Items(static_cast<std::size_t>(Slots.InUse));
			if (bHasOthers)
			{
				Items.emplace_back(OtherGames);
			}
			Items.push_back(Words.BackToMenu);
			FMenuList List = WindowFor(Words.LoadTitle, std::move(Items), {Slots.InUse, MostRows});
			List.bIsNumbered = Slots.AreNumbered();
			List.Choice = List.DrawnChoice = std::min(Slots.Latest, Slots.InUse - 1);
			List.Long.PutInMiddle(List.Choice);
			if (Slots.bHavePictures)
			{
				MakeRoomForPicture(List);
			}
			List.Prepare = [&Menus, bHavePictures = Slots.bHavePictures](FMenuList& Of) { ReadSeen(Menus, Of, bHavePictures); };
			List.Prepare(List);
			return List;
		}

		FMenuList TitlesOf(const std::vector<EEdition>& Games)
		{
			std::vector<std::string> Items;
			for (const EEdition Edition : Games)
			{
				Items.emplace_back(EditionOf(Edition).Title);
			}
			Items.emplace_back("Back");
			FMenuList List = WindowFor("other games", std::move(Items));
			// The longest title just fits the original's window.
			constexpr int32 Wider = 6;
			List.Box.Left -= Wider;
			List.Box.Right += Wider;
			return List;
		}

		/** The line the player takes, which is no empty slot; nothing for the last one, which leads back. */
		TScript<std::optional<int32>> TakeLine(FMenus& Menus, FMenuList& List)
		{
			FMenuScreen& Screen = Menus.Screen;
			DrawList(Menus, List);
			co_await Screen.ShowWork();
			while (true)
			{
				const EMenuAnswer Answer = co_await RunList(Menus, List);
				if (!List.Long.IsWhole() && (Answer == EMenuAnswer::Left || Answer == EMenuAnswer::Right))
				{
					List.Choice = List.DrawnChoice = List.Long.PageFrom(List.Choice, Answer == EMenuAnswer::Left ? -1 : 1);
					List.Long.Follow(List.Choice);
					List.Prepare(List);
				}
				RedrawList(Menus, List);
				co_await Screen.ShowWork();
				const auto Line = static_cast<std::size_t>(List.Choice);
				if (Answer == EMenuAnswer::Cancelled || (Answer == EMenuAnswer::Chosen && Line + 1 == List.Items.size()))
				{
					co_return std::nullopt;
				}
				if (Answer == EMenuAnswer::Chosen && List.Items[Line] != Menus.Art.Words.EmptySlot)
				{
					co_return List.Choice;
				}
				co_await Screen.ShowWork();
			}
		}
	}

	TScript<std::optional<FSavedChoice>> ChooseSavedGame(FMenus& Menus, std::vector<EEdition> Others)
	{
		FMenuScreen& Screen = Menus.Screen;
		const FMenuPage Behind = Screen.Work;
		FMenuList Slots = SlotsIn(Menus, !Others.empty());
		std::optional<FSavedChoice> Chosen;
		for (bool bGoesOn = true; bGoesOn;)
		{
			const std::optional<int32> Slot = co_await TakeLine(Menus, Slots);
			Screen.Work = Behind;
			bGoesOn = false;
			if (Slot && *Slot < Slots.Long.Count)
			{
				Chosen = {*Slot, std::nullopt};
			}
			else if (Slot && Others.size() == 1)
			{
				Chosen = {0, Others.front()};
			}
			else if (Slot)
			{
				FMenuList Titles = TitlesOf(Others);
				const std::optional<int32> Game = co_await TakeLine(Menus, Titles);
				Screen.Work = Behind;
				bGoesOn = !Game;
				if (Game)
				{
					Chosen = {0, Others[static_cast<std::size_t>(*Game)]};
				}
			}
		}
		Menus.bIsMenuDrawn = false;
		co_return Chosen;
	}
}
