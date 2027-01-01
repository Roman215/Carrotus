#include "MenuPages.h"

#include "Episodes/EpisodeWays.h"
#include "Jazz2/Picture/ScreenPictures.h"
#include "Jazz2/Play/StepContext.h"
#include "Jazz2/Shell/EpisodeList.h"
#include "Shell/LongList.h"

#include <algorithm>
#include <utility>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** Letters that stand one pixel closer to each other. */
		constexpr std::string_view Closer = "\xa7" "1";
		/** The pictures' brightness begins at this number of the menus' colours. */
		constexpr int32 FirstShade = 0x80;
		constexpr int32 MiddleShade = 0x88;

		/** What is seen of a saved game. */
		struct FShownGame
		{
			std::string Name;
			std::string Title;
			std::vector<uint8> Picture;
			EGameMode Mode = EGameMode::Single;
			std::size_t PlayerCount = 0;

			static FShownGame Of(const FSavedLevel& Game)
			{
				return {Game.Name, Game.Title, Game.HasPicture() ? Game.Picture : std::vector<uint8>(), Game.Mode, Game.Players.size()};
			}
		};

		/** The slots, as many of them as there is room for, and below them a line that leads to what was saved in other games, where there is any, and one back. */
		class FSlots
		{
		public:
			FSlots(const FKeptFiles& InKept, bool bSaves, bool bInHasOthers)
				: bHasOthers(bInHasOthers), Kept(InKept), List{bSaves ? FSaveSlots::Count : std::max(InKept.Slots.InUse(), FKeptFiles::SlotCount), FKeptFiles::SlotCount},
				  Games(static_cast<std::size_t>(List.Count))
			{
				Chosen = std::min(Kept.Slots.Latest(), List.Count - 1);
				List.PutInMiddle(Chosen);
			}

			int32 OthersLine() const { return List.Count; }
			int32 CancelLine() const { return List.Count + 1; }
			bool IsSlot(int32 Line) const { return Line < List.Count; }
			/** Which of the rows a line stands in; nothing where it is not seen. */
			std::optional<int32> RowOf(int32 Line) const
			{
				const bool bIsSeen = IsSlot(Line) ? List.Shows(Line) : Line == CancelLine() || bHasOthers;
				return bIsSeen ? std::optional(IsSlot(Line) ? Line - List.First : List.Seen() + Line - List.Count) : std::nullopt;
			}

			/** The game of a line; nothing for an empty slot and for the lines that are none. */
			const FShownGame* Of(int32 Line)
			{
				if (!IsSlot(Line))
				{
					return nullptr;
				}
				FSlot& Slot = Games[static_cast<std::size_t>(Line)];
				if (!std::exchange(Slot.bIsRead, true))
				{
					const std::optional<FSavedLevel> Game = Kept.Load(Line);
					Slot.Game = Game ? std::optional(FShownGame::Of(*Game)) : std::nullopt;
				}
				return Slot.Game ? &*Slot.Game : nullptr;
			}

			void Move(EMenuKey Key)
			{
				const bool bUp = Key == EMenuKey::PageUp || Key == EMenuKey::Left;
				if (Key == EMenuKey::Home || Key == EMenuKey::End)
				{
					Chosen = Key == EMenuKey::Home ? 0 : List.Count - 1;
				}
				else if (!List.IsWhole() && (bUp || Key == EMenuKey::PageDown || Key == EMenuKey::Right))
				{
					Chosen = List.PageFrom(Chosen, bUp ? -1 : 1);
				}
				else
				{
					const int32 Next = LineAfter(Key, Chosen, CancelLine() + 1);
					Chosen = Next == OthersLine() && !bHasOthers ? LineAfter(Key, Next, CancelLine() + 1) : Next;
				}
				List.Follow(Chosen);
			}

			int32 Chosen = 0;
			const bool bHasOthers;

		private:
			struct FSlot
			{
				bool bIsRead = false;
				std::optional<FShownGame> Game;
			};

			const FKeptFiles& Kept;
			FLongList List;
			/** Each is read when it comes to be seen. */
			std::vector<FSlot> Games;
		};

		/** Where the slot's picture is, on a screen as large as the original's. */
		FBox PictureBox(const FMenuStage& Stage)
		{
			constexpr int32 LeftOfMiddle = 8;
			return {Stage.Width() / 2 - LeftOfMiddle, Stage.Height() / 4, Stage.Width() / 2, Stage.Height() / 4 * 2};
		}

		void Put(const FMenuStage& Stage, const FBox& Box, std::span<const uint8> Pixels)
		{
			const FDrawContext& C = Stage.OnPage();
			const FSheetPicture Picture = C.Images.AddOfStep(Box.Width, Box.Height, Pixels, 0);
			FFrameItem& Item = C.Add(ViewLayer::Screen, Picture);
			Item.X = Box.X * Pixel;
			Item.Y = Box.Y * Pixel;
		}

		/** An empty slot shows what a television does without a picture. */
		void DrawNoise(FMenuStage& Stage)
		{
			constexpr int32 LeastShade = 0x83;
			const FBox Box = PictureBox(Stage);
			std::vector<uint8> Pixels;
			Pixels.reserve(static_cast<std::size_t>(Box.Width) * static_cast<std::size_t>(Box.Height));
			int32 Shade = MiddleShade;
			for (int32 Row = 0; Row < Box.Height; ++Row)
			{
				Shade = Row % 2 == 0 ? MiddleShade : Shade;
				for (int32 Column = 0; Column < Box.Width; ++Column)
				{
					Shade = (static_cast<int32>(Stage.Luck.Next() & 7) + (Row % 2 == 0 ? LeastShade : MiddleShade) + Shade) / 2;
					Pixels.push_back(static_cast<uint8>(Shade));
				}
			}
			Put(Stage, Box, Pixels);
		}

		void DrawPicture(FMenuStage& Stage, std::span<const uint8> Picture)
		{
			const FBox Box = PictureBox(Stage);
			const int32 StepU = FSavedLevel::PictureWidth * Pixel / Box.Width;
			const int32 StepV = FSavedLevel::PictureHeight * Pixel / Box.Height;
			const std::size_t Size = static_cast<std::size_t>(Box.Width) * static_cast<std::size_t>(Box.Height);
			std::vector<uint8> Pixels(Size);
			std::vector<uint8> Lines(Size);
			for (int32 Row = 0; Row < Box.Height; ++Row)
			{
				uint8* const To = Pixels.data() + Row * Box.Width;
				const uint8* const From = Picture.data() + (Row / 2 * 2 * StepV >> 16) * FSavedLevel::PictureWidth;
				int32 Shade = MiddleShade;
				for (int32 Column = 0; Column < Box.Width; ++Column)
				{
					Shade = (From[Column * StepU >> 16] + FirstShade + Shade) / 2;
					To[Column] = static_cast<uint8>(Shade);
				}
				std::fill_n(Lines.data() + Row * Box.Width, Box.Width, static_cast<uint8>(Row % 2));
			}
			Put(Stage, Box, Pixels);
			Put(Stage, Box, Lines);
			// Every other line is half as bright.
			FInk& Ink = Stage.OnPage().Frame.Items.back().Ink;
			Ink.Colours = Stage.OnPage().Colours.Find(EColours::Lit, 0);
			Ink.Own = Ink.Below = FInk::AllQuarters / 2;
		}

		std::string KindOf(const FMenus& Menus, const FShownGame& Game)
		{
			if (Game.Mode == EGameMode::Single)
			{
				return Menus.Text(MenuText::SingleGame);
			}
			constexpr std::string_view ModeMark = "%s";
			std::string Text = Filled(Menus.Text(MenuText::GameOfPlayers), {static_cast<int32>(Game.PlayerCount)});
			const std::size_t Place = Text.find(ModeMark);
			const int32 Mode = Game.Mode == EGameMode::CaptureTheFlag ? MenuText::CaptureTheFlag : MenuText::Cooperative + static_cast<int32>(Game.Mode) - static_cast<int32>(EGameMode::Cooperative);
			return Place == std::string::npos ? Text : Text.replace(Place, ModeMark.size(), Menus.Text(Mode));
		}

		/** What the player writes in place of a slot's name, and what the game is called for as long as they have written nothing. */
		struct FNewName
		{
			std::string Written;
			std::string MadeUp;

			bool IsBlank() const { return Written.find_first_not_of(' ') == std::string::npos; }
		};

		/** Names of the port's own making may be longer than those that players write, and there is no room for them in large letters. */
		constexpr std::size_t MostLetters = 14;

		EFont FontFor(const std::string& Name)
		{
			return Name.size() > MostLetters ? EFont::MenuSmall : EFont::MenuLarge;
		}

		/** Small letters stand lower, so that their middle is that of the large number beside them. */
		int32 LowerBy(EFont Font)
		{
			return Font == EFont::MenuSmall ? 4 : 0;
		}

		/** Shown is what the picture is of. */
		void Draw(FMenus& Menus, FSlots& Slots, const FShownGame* Shown, const FNewName* New, bool bSaves)
		{
			constexpr int32 NumberMiddle = 16;
			constexpr int32 LeftOfName = 8;
			constexpr int32 AboveTexts = 0x10;
			FMenuStage& Stage = Menus.Stage;
			const std::string& Title = Menus.Text(bSaves ? MenuText::SaveGameItem : MenuText::LoadGameItem);
			const int32 Clock = Stage.Clock.Milliseconds();
			const auto YOf = [&Stage](int32 Row) { return Stage.Height() / 3 + Row * (Stage.Height() / 12); };
			const int32 NameX = Stage.Width() / 16 + LeftOfName;
			Stage.BeginPicture();
			Stage.WriteHeader(Title);
			Stage.Write(FTextPlace::Left(Stage.Width() / 2, Stage.Height() / 16), Title);
			for (int32 Line = 0; Line <= Slots.CancelLine(); ++Line)
			{
				const std::optional<int32> Row = Slots.RowOf(Line);
				if (!Row)
				{
					continue;
				}
				const int32 Y = YOf(*Row);
				const bool bIsChosen = Line == Slots.Chosen;
				std::string Name = Line == Slots.OthersLine() ? "Other Games" : Menus.Text(MenuText::Cancel);
				if (Slots.IsSlot(Line))
				{
					const FShownGame* const Slot = Slots.Of(Line);
					Stage.Write(FTextPlace::Middle(NumberMiddle - Stage.Width() / 2, Y), std::to_string(Line + 1));
					Name = Slot != nullptr ? Slot->Name : Menus.Text(MenuText::EmptySlot);
				}
				if (bIsChosen && New != nullptr)
				{
					const bool bHasCursor = (Clock & 0x80) != 0;
					Name = New->Written + (bHasCursor ? "_" : "");
					if (New->Written.empty())
					{
						const EFont Font = FontFor(New->MadeUp);
						Stage.WriteGrey(FTextPlace::Left(NameX, Y + LowerBy(Font)), std::string(Closer) + New->MadeUp, Font);
					}
				}
				const EFont Font = FontFor(Name);
				const FTextPlace NamePlace = FTextPlace::Left(NameX, Y + LowerBy(Font));
				if (bIsChosen)
				{
					FLetters(Stage.OnPage(), Font, Stage.NextKey()).WriteCircling(NamePlace, Clock / 2, FMenuStage::Gentle, std::string(Closer) + "#" + Name);
				}
				else
				{
					Stage.Write(NamePlace, std::string(Closer) + Name, Font);
				}
			}
			const int32 TextY = Stage.Height() - Stage.Height() / 4 + AboveTexts;
			if (Shown == nullptr)
			{
				DrawNoise(Stage);
				if (Slots.Chosen != Slots.OthersLine())
				{
					Stage.Write(FTextPlace::Left(Stage.Width() / 2, TextY), Menus.Text(MenuText::EmptySlot));
				}
			}
			else
			{
				if (!Shown->Picture.empty())
				{
					DrawPicture(Stage, Shown->Picture);
				}
				else
				{
					DrawNoise(Stage);
				}
				Stage.Write(FTextPlace::Left(Stage.Width() / 2, TextY), std::string(Closer) + Shown->Title, EFont::MenuSmall);
				Stage.Write(FTextPlace::Left(Stage.Width() / 2, TextY + AboveTexts), KindOf(Menus, *Shown), EFont::MenuSmall);
			}
			Stage.EndPicture({LogoLamp, Stage.LampAt(Stage.Width() / 5, YOf(Slots.RowOf(Slots.Chosen).value_or(0)))});
		}

		/** Whether the game has a name now. */
		TScript<bool> WriteName(FMenus& Menus, FSlots& Slots, FSavedLevel& Game, std::string MadeUp)
		{
			const FShownGame Shown = FShownGame::Of(Game);
			FNewName Name{{}, std::move(MadeUp)};
			Menus.Keys.LetterUse = ELetterUse::Write;
			Menus.Keys.Forget();
			EMenuKey Key = EMenuKey::None;
			while (Key != EMenuKey::Enter && Key != EMenuKey::Escape)
			{
				Draw(Menus, Slots, &Shown, &Name, true);
				co_await FNextStep{};
				Key = Menus.Keys.Take();
				while (const char Letter = Menus.Keys.TakeLetter())
				{
					const bool bIsLetter = (Letter >= 'A' && Letter <= 'Z') || (Letter >= 'a' && Letter <= 'z') || (Letter >= '0' && Letter <= '9') || Letter == ' ';
					if (Letter == FStepInput::Backspace && !Name.Written.empty())
					{
						Name.Written.pop_back();
					}
					else if (bIsLetter && Name.Written.size() < MostLetters)
					{
						Name.Written.push_back(Letter);
					}
				}
			}
			Menus.Keys.LetterUse = ELetterUse::Act;
			Game.bNameIsMadeUp = Name.IsBlank();
			Game.Name = Name.IsBlank() ? Name.MadeUp : Name.Written;
			co_return Key == EMenuKey::Enter;
		}

		/** What a game is called to which the player gives no name: who plays it, and where. */
		std::string NameFor(const FMenus& Menus, const FSavedLevel& Game)
		{
			const int32 Own = Game.Own.empty() ? 0 : Menus.Own.NumberOf(Game.Own.front());
			const int32 Character = Game.Players.empty() ? Character::Jazz : Game.Players.front().Character;
			const std::string Who = Game.Players.size() > 1 ? std::to_string(Game.Players.size()) + 'P' : Own != 0 ? PlainName(Menus.Own.Who(Own).Name) : Character == Character::Spaz ? "Spaz" : Character == Character::Lori ? "Lori" : "Jazz";
			return Who + ' ' + PlainName(Game.Title);
		}

		/** The slot the player takes, one without a game only where they save, or the line of other games. */
		TScript<std::optional<int32>> ChooseSlot(FMenus& Menus, FSlots& Slots, bool bSaves)
		{
			while (true)
			{
				const FShownGame* const Game = Slots.Of(Slots.Chosen);
				Draw(Menus, Slots, Game, nullptr, bSaves);
				co_await FNextStep{};
				const EMenuKey Key = Menus.TakeKey();
				if (Key == EMenuKey::Escape || (Key == EMenuKey::Enter && Slots.Chosen == Slots.CancelLine()))
				{
					co_return std::nullopt;
				}
				if (Key == EMenuKey::Enter && (bSaves || Game != nullptr || Slots.Chosen == Slots.OthersLine()))
				{
					co_return Slots.Chosen;
				}
				Slots.Move(Key);
			}
		}
	}

	TScript<FLoadChoice> RunLoadPage(FMenus& Menus, std::vector<EEdition> Others)
	{
		FSlots Slots(Menus.Kept, false, !Others.empty());
		FLoadChoice Choice;
		bool bGoesBack = false;
		while (!bGoesBack && !Choice.Game && !Choice.Elsewhere)
		{
			Menus.Stage.BeginPage();
			const std::optional<int32> Line = co_await ChooseSlot(Menus, Slots, false);
			bGoesBack = !Line;
			if (Line && Slots.IsSlot(*Line))
			{
				Choice.Game = Menus.Kept.Load(*Line);
				Menus.Kept.Slots.Remember(*Line);
				if (Choice.Game && Episodes::IsOwn(Choice.Game->Level) && !Menus.Files.ReadLevel(Choice.Game->Level))
				{
					co_await ShowNotice(Menus, Menus.Text(MenuText::LoadGameItem), {Choice.Game->Title, "This episode is missing"});
					Choice.Game.reset();
				}
			}
			else if (Line && Others.size() == 1)
			{
				Choice.Elsewhere = Others.front();
			}
			else if (Line)
			{
				Choice.Elsewhere = co_await ChooseGameOf(Menus, "#Other Games", Others);
			}
		}
		co_return Choice;
	}

	TScript<bool> RunSavePage(FMenus& Menus, FSavedLevel Game)
	{
		FSlots Slots(Menus.Kept, true, false);
		Menus.Stage.BeginPage();
		while (const std::optional<int32> Slot = co_await ChooseSlot(Menus, Slots, true))
		{
			if (co_await WriteName(Menus, Slots, Game, NameFor(Menus, Game)))
			{
				const bool bIsKept = Menus.Kept.Save(*Slot, Game);
				if (bIsKept)
				{
					Menus.Kept.Slots.Remember(*Slot);
				}
				co_return bIsKept;
			}
		}
		co_return false;
	}
}
