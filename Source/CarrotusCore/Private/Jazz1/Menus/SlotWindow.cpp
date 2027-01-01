#include "Jazz1/Menus/SlotWindow.h"

#include "Jazz1/Formats/SavedGame.h"
#include "Jazz1/Menus/MenuDrawing.h"
#include "Jazz1/Menus/NameEntry.h"

#include <algorithm>
#include <utility>
#include <vector>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint8 Inside = 0x1f;

		/** Where things are from left to right: the original's, and where there are pictures to show too. */
		struct FColumns
		{
			int32 Left;
			int32 Right;
			int32 Title;
			int32 Slot;
			int32 FirstOfBand;
			int32 LastOfBand;
			int32 Picture;
		};
		constexpr FColumns WithoutPictures{0x28, 0x118, 0x32, 0x3c, 0x34, 0x113, 0};
		constexpr FColumns WithPictures{0x08, 0x138, 0x12, 0x1c, 0x14, 0xda, 0xe0};

		/** The slots in a window over the game, as many of them as there is room for, and a line that leads back below. */
		class FSlotWindow
		{
		public:
			/** Pictures of what was seen have a place in it where the slots have some, or where there is one of Now. */
			FSlotWindow(FMenus& InMenus, FPlayWindow& InWindow, bool bSaves, bool bHasNow)
				: Menus(InMenus), Window(InWindow), Slots(InMenus.Host.Slots()), Columns(bHasNow || Slots.bHavePictures ? WithPictures : WithoutPictures)
			{
				constexpr int32 MostRows = 8;
				List = {bSaves ? Slots.Count : Slots.InUse, MostRows};
				Games.resize(static_cast<std::size_t>(List.Count));
				Line = std::min(Slots.Latest, List.Count - 1);
				List.PutInMiddle(Line);
				const int32 Higher = (List.Seen() - FSlots::Originals) * RowHeight;
				Box = {Columns.Left, 0x28 - Higher / 2, Columns.Right, 0x8c + Higher - Higher / 2};
			}

			TScript<> Open(const std::string& Title)
			{
				co_await OpenPlayWindow(Menus, Window, Box);
				WriteInPlayWindow(Window, Menus.Art.Font, Title, Columns.Title, Box.Top + 1, EPlayInk::Plain);
			}

			/** Runs the list until one of its slots is chosen. */
			TScript<std::optional<int32>> Choose()
			{
				const int32 WayBack = List.Count;
				while (true)
				{
					if (List.Follow(Line))
					{
						const int32 Right = Columns.Picture != 0 ? Columns.Picture - 1 : Columns.LastOfBand;
						Window.Page.Fill({Columns.FirstOfBand, RowOf(List.First), Right, RowOf(List.First + List.Seen()) - 1}, Inside);
					}
					for (int32 Slot = List.First; Slot < List.First + List.Seen(); ++Slot)
					{
						Write(Slot, InkOf(Slot));
					}
					MarkMore();
					WriteInPlayWindow(Window, Menus.Art.Font, Menus.Art.Words.BackToGame, Columns.Title, Box.Bottom - 0x16, InkOf(WayBack));
					ShowPicture(Line < WayBack && Slots.bHavePictures ? PictureOf(Line) : nullptr);
					const EPlayAnswer Answer = co_await MoveInPlayWindow(Menus, Line, WayBack + 1);
					if (Answer == EPlayAnswer::Cancelled || (Answer == EPlayAnswer::Chosen && Line == WayBack))
					{
						co_return std::nullopt;
					}
					if (Answer == EPlayAnswer::Chosen)
					{
						co_return Line;
					}
					if (Answer == EPlayAnswer::Left || Answer == EPlayAnswer::Right)
					{
						const bool bLeft = Answer == EPlayAnswer::Left;
						Line = !List.IsWhole() ? List.PageFrom(Line, bLeft ? -1 : 1) : bLeft ? WayBack : 0;
					}
				}
			}

			/** The name of a slot's game, or nothing. */
			const std::optional<FSavedName>& NameOf(int32 Slot)
			{
				FGame& Game = Games[static_cast<std::size_t>(Slot)];
				if (!Game.bIsRead)
				{
					Game = {true, Menus.Host.SavedGame(Slot)};
					// As in the original an empty slot is told by its text, and a game of that very name is lost.
					if (Game.Name && Game.Name->Text == Menus.Art.Words.EmptySlot)
					{
						Game.Name.reset();
					}
				}
				return Game.Name;
			}

			void ShowPicture(std::shared_ptr<const FColouredPicture> Shown)
			{
				constexpr int32 PictureY = 0x4a;
				Window.Page.Over = {std::move(Shown), Columns.Picture, PictureY};
			}

			/** What the player types in place of a slot's name, or nothing where they give it up. MadeUp stands there as long as they have typed nothing. */
			TScript<std::optional<std::string>> TypeName(std::string Name, std::string MadeUp, int32 Slot, int32 BandShift)
			{
				constexpr uint8 Band = 0x0e;
				constexpr uint8 Cursor = 0;
				constexpr int32 CursorSizes = 5;
				constexpr int32 BehindCursor = 10;
				constexpr uint8 TypeSound = 27;
				constexpr uint8 DoneSound = 10;

				FMenuKeys& Keys = Menus.Keys;
				FMenuPage& Page = Window.Page;
				const int32 Y = RowOf(Slot);
				const FMenuBox Whole{Columns.FirstOfBand - BandShift, Y, Columns.LastOfBand - BandShift, Y + RowHeight - 2};
				Keys.Forget();
				int32 Size = 0;
				std::optional<std::string> Answer;
				for (bool bIsDone = false; !bIsDone;)
				{
					Page.Fill(Whole, Band);
					WriteNumber(Slot, EPlayInk::Typed);
					const int32 CursorX = WriteInPlayWindow(Window, Menus.Art.Font, Name, NameX(), Y, EPlayInk::Typed) + 4;
					if (Name.empty())
					{
						WriteInPlayWindow(Window, Menus.Art.Font, MadeUp, CursorX + BehindCursor, Y, EPlayInk::Faint);
					}
					const auto DrawCursor = [&](uint8 Number)
					{ DrawPlayFrame(Page, {CursorX - Size, Y + 5 - Size, CursorX + Size, Y + 6 + Size}, Number, Number); };
					char Letter = 0;
					bool bGivesUp = false;
					do
					{
						co_await Menus.Screen.Retrace();
						co_await Menus.Screen.Retrace();
						DrawCursor(Band);
						Size = (Size + 1) % CursorSizes;
						DrawCursor(Cursor);
						Letter = Keys.TakeLetter();
						bIsDone = Letter == 0 && Keys.Take(MenuKey::Enter);
						bGivesUp = Letter == 0 && !bIsDone && Keys.Take(MenuKey::Escape);
					} while (Letter == 0 && !bIsDone && !bGivesUp);
					Menus.Host.StartLevelSound(TypeSound);
					if (bIsDone)
					{
						Answer = Name;
					}
					else if (bGivesUp)
					{
						bIsDone = true;
					}
					else
					{
						EditName(Name, Letter, FSavedGame::MostLetters);
						// Beside a number and a picture there is less room than the original has for sixteen letters.
						if (Slots.AreNumbered() && NameX() + TextWidth(Menus.Art.Font, Name) > Columns.LastOfBand - CursorSizes)
						{
							Name.pop_back();
						}
					}
				}
				Menus.Host.StartLevelSound(DoneSound);
				Page.Fill(Whole, Inside);
				co_return Answer;
			}

			void Write(int32 Slot, EPlayInk Ink)
			{
				WriteNumber(Slot, Ink);
				const std::optional<FSavedName>& Name = NameOf(Slot);
				WriteInPlayWindow(Window, Menus.Art.Font, Name ? Name->Text : Menus.Art.Words.EmptySlot, NameX(), RowOf(Slot), Ink);
			}

		private:
			static constexpr int32 RowHeight = 12;
			static constexpr int32 NumberWidth = 0x16;

			struct FGame
			{
				bool bIsRead = false;
				std::optional<FSavedName> Name;
			};

			EPlayInk InkOf(int32 Of) const { return Of == Line ? EPlayInk::Chosen : EPlayInk::Plain; }
			int32 RowOf(int32 Slot) const { return Box.Top + 0x19 + (Slot - List.First) * RowHeight; }
			int32 NameX() const { return Columns.Slot + (Slots.AreNumbered() ? NumberWidth + 6 : 0); }

			void WriteNumber(int32 Slot, EPlayInk Ink)
			{
				if (Slots.AreNumbered())
				{
					const std::string Number = std::to_string(Slot + 1);
					WriteInPlayWindow(Window, Menus.Art.Font, Number, Columns.Slot + NumberWidth - TextWidth(Menus.Art.Font, Number), RowOf(Slot), Ink);
				}
			}

			/** Says where there are other slots than those that are seen. */
			void MarkMore()
			{
				constexpr uint8 Lit = 0;
				constexpr int32 FromEdge = 14;
				constexpr int32 FromFoot = 0x0f;
				if (!List.IsWhole())
				{
					DrawMoreMark(Window.Page, Box.Right - FromEdge, Box.Top + 0x1c, true, List.HasAbove() ? Lit : Inside);
					DrawMoreMark(Window.Page, Box.Right - FromEdge, Box.Bottom - FromFoot, false, List.HasBelow() ? Lit : Inside);
				}
			}

			std::shared_ptr<const FColouredPicture> PictureOf(int32 Slot)
			{
				if (std::exchange(SlotOfPicture, Slot) != Slot)
				{
					Picture = Menus.Host.PictureOfSaved(Slot);
				}
				return Picture;
			}

			FMenus& Menus;
			FPlayWindow& Window;
			const FSlots Slots;
			const FColumns& Columns;
			FLongList List;
			FMenuBox Box;
			int32 Line = 0;
			/** Each is read when it comes to be seen. */
			std::vector<FGame> Games;
			std::shared_ptr<const FColouredPicture> Picture;
			int32 SlotOfPicture = -1;
		};

		bool IsBlank(const std::string& Name) { return Name.find_first_not_of(' ') == std::string::npos; }
	}

	TScript<std::optional<FChosenSlot>> ChooseSlotToSave(FMenus& Menus, FPlayWindow& Window, int32 CameraX, std::shared_ptr<const FColouredPicture> Now)
	{
		constexpr int32 PixelsAtOnce = 4;

		FSlotWindow Slots(Menus, Window, true, Now != nullptr);
		co_await Slots.Open(Menus.Art.Words.PlaySaveTitle);
		const std::string MadeUp = Menus.Host.NameForNow();
		std::optional<FChosenSlot> Chosen;
		while (!Chosen)
		{
			const std::optional<int32> Slot = co_await Slots.Choose();
			if (!Slot)
			{
				break;
			}
			// A name that nobody has given makes way for the one that fits now.
			const std::optional<FSavedName> Before = Slots.NameOf(*Slot);
			Slots.ShowPicture(Now);
			Menus.Keys.LetterUse = ELetterUse::Text;
			const std::optional<std::string> Typed = co_await Slots.TypeName(Before && !Before->bIsMadeUp ? Before->Text : std::string(), MadeUp, *Slot, CameraX % PixelsAtOnce);
			Menus.Keys.LetterUse = ELetterUse::Moves;
			if (Typed)
			{
				const bool bIsMadeUp = IsBlank(*Typed) && !MadeUp.empty();
				Chosen = FChosenSlot{*Slot, bIsMadeUp ? MadeUp : *Typed, bIsMadeUp};
			}
			else
			{
				Slots.Write(*Slot, EPlayInk::Chosen);
			}
		}
		ClosePlayWindow(Window);
		co_return Chosen;
	}

	TScript<std::optional<FChosenSlot>> ChooseSlotToLoad(FMenus& Menus, FPlayWindow& Window)
	{
		FSlotWindow Slots(Menus, Window, false, false);
		co_await Slots.Open(Menus.Art.Words.PlayLoadTitle);
		std::optional<FChosenSlot> Chosen;
		while (!Chosen)
		{
			const std::optional<int32> Slot = co_await Slots.Choose();
			if (!Slot)
			{
				break;
			}
			if (const std::optional<FSavedName>& Name = Slots.NameOf(*Slot))
			{
				Chosen = FChosenSlot{*Slot, Name->Text, Name->bIsMadeUp};
			}
		}
		ClosePlayWindow(Window);
		co_return Chosen;
	}
}
