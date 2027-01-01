#include "MenuPages.h"
#include "PlayersPicture.h"
#include "Shell/PartyControls.h"

#include <algorithm>
#include <iterator>

namespace Carrotus::Jazz2
{
	namespace
	{
		using ERow = FPlayersCursor::ERow;
		using EColumn = FPlayersCursor::EColumn;

		constexpr int32 LetterSound = 0x13b;
		constexpr int32 NameSound = 0x13c;

		/** How many play; nothing where the player goes back. */
		TScript<std::optional<int32>> ChooseCount(FMenus& Menus, FPlayersPicture& Picture, int32 Count)
		{
			Menus.Stage.BeginPage();
			while (true)
			{
				Picture.DrawCount(Count);
				co_await FNextStep{};
				const EMenuKey Key = Menus.TakeKey();
				Count = LineAfter(Key, Count - 1, FSecondGameOptions::MostPlayers) + 1;
				if (Key == EMenuKey::Escape || (Key == EMenuKey::Enter && Count > 1))
				{
					co_return Key == EMenuKey::Enter ? std::optional(Count) : std::nullopt;
				}
			}
		}

		uint32 NextColour(uint32 Colours, int32 Range)
		{
			constexpr int32 KindCount = 10;
			constexpr int32 Unused = 5;
			constexpr uint32 FirstNumber = 0x10;
			const int32 Shift = Range * 8;
			// The original counts from the kind that follows the one it has.
			int32 Next = (static_cast<int32>(Colours >> Shift >> 3 & 0x1f) - 1) % KindCount;
			Next = Next == Unused ? Unused + 1 : Next;
			return (Colours & ~(0xffu << Shift)) | (static_cast<uint32>(Next) * 8 + FirstNumber) << Shift;
		}

		/** A rabbit wears in its second range what the one before it wore in its first, and so on by pairs. */
		uint32 SwappedColours(uint32 Colours)
		{
			return (Colours & 0x00ff00ff) << 8 | (Colours >> 8 & 0x00ff00ff);
		}

		int32 RabbitsOf(const FMenuStage& Stage)
		{
			return Stage.HasFirstJazz() ? FLocalPlayer::RabbitCount : FLocalPlayer::FirstJazz;
		}

		constexpr std::array<int32, FLocalPlayer::RabbitCount> Rabbits{Character::Jazz, Character::Spaz, Character::Lori, Character::FirstJazz};

		/** The next of the rabbits; behind them come the player's own characters. */
		void ChangeCharacter(FLocalPlayer& Player, const FMenus& Menus)
		{
			const int32 RabbitCount = RabbitsOf(Menus.Stage);
			const int32 Own = Menus.Own.NumberOf(Player.Own);
			const int32 Next = ((Own != 0 ? RabbitCount + Own - 1 : Player.Rabbit) + 1) % (RabbitCount + Menus.Own.Count());
			Player.Own.clear();
			if (Next >= RabbitCount)
			{
				const FWho Who = Menus.WhoIs(Next - RabbitCount + 1);
				Player.Own = Who.Own;
				Player.Rabbit = static_cast<int32>(std::ranges::find(Rabbits, Who.Character) - Rabbits.begin());
				return;
			}
			Player.Rabbit = Next;
			// The first game's Jazz, too, comes in between and takes over what he finds.
			Player.Colours = Player.Rabbit == FLocalPlayer::FirstJazz ? Player.Colours : SwappedColours(Player.Colours);
		}

		/** Does to a player what is under the cursor on their page, but for their controls, which concern the others too. */
		void Change(FLocalPlayer& Player, int32 Number, int32 Row, int32 Column, const FMenus& Menus)
		{
			if (Row == ERow::Second)
			{
				if (Column == EColumn::Character)
				{
					ChangeCharacter(Player, Menus);
				}
			}
			else if (Column == EColumn::OwnColours)
			{
				Player.Colours = UsualColours(Number);
			}
			else
			{
				Player.Colours = NextColour(Player.Colours, Column - EColumn::FirstColour);
			}
		}

		void WriteLetters(FMenus& Menus, std::string& Name)
		{
			constexpr std::size_t MostLetters = 12;
			constexpr std::size_t LettersBeforeSpace = 2;
			while (const char Letter = Menus.Keys.TakeLetter())
			{
				const bool bIsLetter = (Letter >= 'A' && Letter <= 'Z') || (Letter >= 'a' && Letter <= 'z') || (Letter >= '0' && Letter <= '9');
				if (Letter == FStepInput::Backspace && !Name.empty())
				{
					Name.pop_back();
					Menus.StartSound(LetterSound);
				}
				else if ((bIsLetter || (Letter == ' ' && Name.size() >= LettersBeforeSpace)) && Name.size() < MostLetters)
				{
					Name.push_back(Letter);
					Menus.StartSound(LetterSound);
				}
			}
		}

		/** The pages of the players themselves; false where the player goes back to how many they are. */
		class FPlayersPages
		{
		public:
			FPlayersPages(FMenus& InMenus, FPlayersPicture& InPicture, FSecondGameOptions& InOptions, int32 InCount)
				: Menus(InMenus), Picture(InPicture), Options(InOptions), Players(InOptions.Players), Count(InCount), Before(InOptions.Players)
			{
				SettleControls(Options, Menus.Host, Count);
				Cursor.Row = NextToSetUp() ? ERow::First : ERow::Done;
			}

			TScript<bool> Run()
			{
				Menus.Stage.BeginPage();
				Menus.Keys.ForgetLetters();
				while (true)
				{
					// A controller may have come or gone.
					PutControlsBack();
					if (!bChoseControls)
					{
						SettleControls(Options, Menus.Host, Count);
					}
					Picture.DrawPlayers(Cursor, Count);
					co_await FNextStep{};
					if (IsWriting())
					{
						Write();
						continue;
					}
					Menus.Keys.ForgetLetters();
					const EMenuKey Key = Menus.TakeKey(true);
					if (Cursor.Open)
					{
						StepOne(Key);
					}
					else if (Key == EMenuKey::Escape || (Key == EMenuKey::Enter && Cursor.Row == ERow::Done && !GoToNext()))
					{
						co_return Key == EMenuKey::Enter;
					}
					else
					{
						StepAll(Key);
					}
				}
			}

			/** What was chosen another time still is, though it may not be there today. */
			void PutControlsBack()
			{
				if (bChoseControls)
				{
					return;
				}
				for (std::size_t Player = 0; Player < Players.size(); ++Player)
				{
					Players[Player].Controls = Before[Player].Controls;
				}
			}

		private:
			bool IsWriting()
			{
				const bool bWrites = Cursor.Open && Cursor.Row == ERow::First && Cursor.Column == EColumn::Name;
				Menus.Keys.LetterUse = bWrites ? ELetterUse::Write : ELetterUse::Act;
				return bWrites;
			}

			/** The first who has no name, or no controls to themselves. */
			std::optional<int32> NextToSetUp() const
			{
				for (int32 Player = 0; Player < Count; ++Player)
				{
					if (!Picture.IsReady(Player, Count))
					{
						return Player;
					}
				}
				return std::nullopt;
			}

			bool GoToNext()
			{
				const std::optional<int32> Next = NextToSetUp();
				if (Next)
				{
					const bool bHasName = !Players[static_cast<std::size_t>(*Next)].Name.empty();
					Cursor = {.Open = Next, .Row = bHasName ? ERow::Second : ERow::First, .Column = bHasName ? EColumn::Control : EColumn::Name};
					Menus.Keys.Forget();
				}
				return Next.has_value();
			}

			void GoBack()
			{
				Cursor = {.Open = std::nullopt, .Row = Cursor.Row == ERow::Done ? ERow::Done : ERow::First, .Column = std::min(Cursor.Column, Count - 1)};
			}

			void StepAll(EMenuKey Key)
			{
				if (Key == EMenuKey::Up || Key == EMenuKey::Down)
				{
					Cursor.Row = Cursor.Row == ERow::First ? ERow::Done : ERow::First;
				}
				else if (Key == EMenuKey::Left || Key == EMenuKey::Right)
				{
					Cursor.Row = ERow::First;
					Cursor.Column = SideAfter(Key, Cursor.Column, Count);
				}
				else if (Key == EMenuKey::Enter && !Cursor.Open && Cursor.Row == ERow::First)
				{
					Cursor = {.Open = Cursor.Column};
					Menus.Keys.Forget();
				}
			}

			/** Whoever presses a button of a controller has it in their hands; other keys go through all there are, as in the original. */
			void ChangeControls(int32 Player)
			{
				std::vector<EControlSet> Now;
				std::ranges::transform(Players, std::back_inserter(Now), &FLocalPlayer::Controls);
				if (const std::optional<EControlSet> Pressed = PressedFor(Now, Player, Menus.Input.LatestController()))
				{
					ChooseControls(Options, Menus.Host, Count, Player, *Pressed);
				}
				else
				{
					EControlSet& Controls = Players[static_cast<std::size_t>(Player)].Controls;
					Controls = static_cast<EControlSet>((static_cast<int32>(Controls) + 1) % ControlSetCount);
					Options.bControlsChosen = true;
				}
				bChoseControls = true;
			}

			void StepOne(EMenuKey Key)
			{
				if (Key == EMenuKey::Escape || (Key == EMenuKey::Enter && Cursor.Row == ERow::Done))
				{
					GoBack();
					return;
				}
				if (Key == EMenuKey::Enter && Cursor.Row == ERow::Second && Cursor.Column == EColumn::Control)
				{
					ChangeControls(*Cursor.Open);
					return;
				}
				if (Key == EMenuKey::Enter)
				{
					Change(Players[static_cast<std::size_t>(*Cursor.Open)], *Cursor.Open, Cursor.Row, Cursor.Column, Menus);
					return;
				}
				const int32 Row = LineAfter(Key, Cursor.Row, ERow::Done + 1);
				if (Row != Cursor.Row && Row == ERow::Second)
				{
					Cursor.Column = std::min<int32>(Cursor.Column, EColumn::Control);
				}
				Cursor.Row = Row;
				Cursor.Column = SideAfter(Key, Cursor.Column, (Row == ERow::First ? EColumn::OwnColours : EColumn::LastOfSecond) + 1);
			}

			/** The name takes all letters; other keys leave it. */
			void Write()
			{
				WriteLetters(Menus, Players[static_cast<std::size_t>(*Cursor.Open)].Name);
				const EMenuKey Key = Menus.Keys.Take();
				switch (Key)
				{
				case EMenuKey::Enter:
					Menus.StartSound(NameSound);
					Cursor.Row = ERow::Second;
					break;
				case EMenuKey::Down:
					Cursor.Row = ERow::Second;
					break;
				case EMenuKey::Right:
					Cursor.Column = EColumn::FirstColour;
					break;
				case EMenuKey::Escape:
					GoBack();
					break;
				default:
					break;
				}
			}

			FMenus& Menus;
			FPlayersPicture& Picture;
			FSecondGameOptions& Options;
			FLocalPlayers& Players;
			int32 Count;
			const FLocalPlayers Before;
			bool bChoseControls = false;
			FPlayersCursor Cursor;
		};

		std::vector<FNewGame::FEntrant> EntrantsOf(const FMenus& Menus, const FLocalPlayers& Players, int32 Count)
		{
			std::vector<FNewGame::FEntrant> Entrants;
			for (const FLocalPlayer& Player : std::span(Players).first(static_cast<std::size_t>(Count)))
			{
				Entrants.push_back({WhoOf(Menus, Player), Player.Colours, Player.Name, Player.Controls});
			}
			return Entrants;
		}
	}

	FWho WhoOf(const FMenus& Menus, const FLocalPlayer& Player)
	{
		const int32 Own = Menus.Own.NumberOf(Player.Own);
		return Own != 0 ? Menus.WhoIs(Own) : FWho{Rabbits[static_cast<std::size_t>(Player.Rabbit)], {}};
	}

	TScript<std::optional<std::vector<FNewGame::FEntrant>>> ChoosePlayers(FMenus& Menus)
	{
		FPlayerSettings Settings = Menus.Host.Settings();
		FSecondGameOptions& Options = Settings.SecondGame;
		for (int32 Player = 0; Player < FSecondGameOptions::MostPlayers; ++Player)
		{
			FLocalPlayer& Each = Options.Players[static_cast<std::size_t>(Player)];
			Each.Rabbit %= RabbitsOf(Menus.Stage);
			// As in the original the second player begins in the first one's.
			Each.Colours = Each.Colours == 0 ? UsualColours(Player == 1 ? 0 : Player) : Each.Colours;
		}
		FPlayersPicture Picture(Menus, Options.Players);
		while (const std::optional<int32> Count = co_await ChooseCount(Menus, Picture, Options.PlayerCount))
		{
			Options.PlayerCount = *Count;
			FPlayersPages Pages(Menus, Picture, Options, *Count);
			const bool bBegins = co_await Pages.Run();
			std::vector<FNewGame::FEntrant> Entrants = EntrantsOf(Menus, Options.Players, *Count);
			Pages.PutControlsBack();
			Menus.Host.ChangeSettings(Settings);
			if (bBegins)
			{
				co_return Entrants;
			}
		}
		co_return std::nullopt;
	}
}
