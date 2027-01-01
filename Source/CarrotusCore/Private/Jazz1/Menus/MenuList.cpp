#include "Jazz1/Menus/MenuChoice.h"
#include "Jazz1/Menus/MenuDrawing.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int32 FirstItemY = 0x18;

		/** Nothing where the item is not seen. */
		std::optional<int32> RowOf(const FMenuList& List, int32 Item)
		{
			if (Item >= List.Long.Count)
			{
				return List.Long.Seen() + Item - List.Long.Count;
			}
			return List.Long.Shows(Item) ? std::optional(Item - List.Long.First) : std::nullopt;
		}

		void DrawItem(FMenus& Menus, FMenuPage& Page, const FMenuList& List, int32 Item)
		{
			constexpr int32 ItemX = 0x14;
			constexpr int32 NumberWidth = 0x16;
			constexpr int32 BehindNumber = 6;
			const std::optional<int32> Row = RowOf(List, Item);
			if (!Row)
			{
				return;
			}
			const FFont& Font = Menus.Art.Font;
			const uint8 Ink = Item == List.Choice ? MenuInk::Lit : MenuInk::Plain;
			const int32 Y = List.Box.Top + FirstItemY + *Row * List.RowHeight;
			int32 X = List.Box.Left + ItemX;
			if (List.bIsNumbered && Item < List.Long.Count)
			{
				const std::string Number = std::to_string(Item + 1);
				DrawText(Page, Font, Number, X + NumberWidth - TextWidth(Font, Number), Y, Ink);
				X += NumberWidth + BehindNumber;
			}
			DrawText(Page, Font, List.Items[static_cast<std::size_t>(Item)], X, Y, Ink);
		}

		void DrawItems(FMenus& Menus, FMenuPage& Page, const FMenuList& List)
		{
			constexpr int32 FromEdge = 12;
			Page.Over = List.Picture;
			for (int32 Item = 0; Item < static_cast<int32>(List.Items.size()); ++Item)
			{
				DrawItem(Menus, Page, List, Item);
			}
			const int32 MarkX = List.Box.Right - FromEdge;
			if (List.Long.HasAbove())
			{
				DrawMoreMark(Page, MarkX, List.Box.Top + FirstItemY, true, MenuInk::Cursor);
			}
			if (List.Long.HasBelow())
			{
				DrawMoreMark(Page, MarkX, List.Box.Bottom - FromEdge, false, MenuInk::Cursor);
			}
		}

		void DrawItemsAnew(FMenus& Menus, FMenuPage& Page, const FMenuList& List)
		{
			const FMenuBox& Box = List.Box;
			Page.Fill({Box.Left + 5, Box.Top + 0x16, Box.Right - 5, Box.Bottom - 5}, MenuInk::Black);
			DrawItems(Menus, Page, List);
		}
	}

	void DrawList(FMenus& Menus, const FMenuList& List)
	{
		constexpr int32 TitleX = 0x12;

		FMenuPage& Page = Menus.Screen.Work;
		DrawWindow(Page, List.Box, Menus.Tint);
		DrawText(Page, Menus.Art.Font, List.Title, List.Box.Left + TitleX, List.Box.Top + 1, MenuInk::Plain, ELetters::Mixed);
		DrawItems(Menus, Page, List);
	}

	void RedrawList(FMenus& Menus, const FMenuList& List)
	{
		DrawItemsAnew(Menus, Menus.Screen.Work, List);
	}

	TScript<EMenuAnswer> RunList(FMenus& Menus, FMenuList& List)
	{
		const auto Highlight = [&List](FMenus& M) -> TScript<>
		{
			if (List.Choice != List.DrawnChoice)
			{
				const bool bMoved = List.Long.Follow(List.Choice);
				if (List.Prepare)
				{
					List.Prepare(List);
				}
				if (bMoved)
				{
					DrawItemsAnew(M, M.Screen.Shown, List);
				}
				else
				{
					DrawItem(M, M.Screen.Shown, List, List.DrawnChoice);
					DrawItem(M, M.Screen.Shown, List, List.Choice);
					M.Screen.Shown.Over = List.Picture;
				}
				List.DrawnChoice = List.Choice;
			}
			co_return;
		};
		return RunChoice(Menus, List.Choice, static_cast<int32>(List.Items.size()) - 1, 0, Highlight);
	}
}
