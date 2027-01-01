#include "MenuPages.h"
#include "ScaledPictures.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** Lines at the left, and beside them a picture of the chosen one. */
		FLinesPage PageWithPictures(FMenus& Menus, int32 Header, int32 FirstY, int32 Apart, int32 FirstPicture)
		{
			constexpr int32 Pictures = 7;
			constexpr int32 Zoom = 0x100;
			FMenuStage& Stage = Menus.Stage;
			FLinesPage Page;
			Page.Header = Menus.Text(Header);
			Page.First = FTextPlace::Left(Stage.Width() / 32, FirstY);
			Page.Apart = Apart;
			Page.Lamp = FMenuLamp{Stage.Width() / 8, 0, FMenuLamp::EKind::Bar, 2};
			Page.DrawChosen = [&Stage, FirstPicture](int32 Chosen)
			{ ShowSmooth(Stage.OnPage(), Stage.FrameOf(Pictures, FirstPicture + Chosen), Stage.Width() * 11 / 16, Stage.Height() * 10 / 16, Zoom); };
			return Page;
		}

		TScript<std::optional<int32>> ChooseKind(FMenus& Menus)
		{
			return ChooseLine(Menus,
				[&Menus]
				{
					const int32 Height = Menus.Stage.Height();
					FLinesPage Page = PageWithPictures(Menus, MenuText::ChooseKind, Height / 2, Height / 6, 0);
					Page.Lines = {Menus.Text(MenuText::SinglePlayer), Menus.Text(MenuText::PartyMode)};
					return Page;
				});
		}

		/** Where a mode stands among those a party can choose. */
		constexpr int32 LineOf(EGameMode Mode) { return static_cast<int32>(Mode) - static_cast<int32>(EGameMode::Cooperative); }

		TScript<std::optional<int32>> ChooseMode(FMenus& Menus, int32 First)
		{
			return ChooseLine(Menus,
				[&Menus]
				{
					const int32 Height = Menus.Stage.Height();
					FLinesPage Page = PageWithPictures(Menus, MenuText::ChooseMode, Height * 4 / 10, Height / 8, 1);
					for (const int32 Text : {MenuText::Cooperative, MenuText::Battle, MenuText::Race, MenuText::TreasureHunt, MenuText::CaptureTheFlag})
					{
						Page.Lines.push_back(Menus.Text(Text));
					}
					if (Menus.Files.Tables.bIsForChristmas && !Menus.Host.Settings().Rules.bAllParties)
					{
						Page.OnlyOne = LineOf(EGameMode::TreasureHunt);
					}
					return Page;
				},
				First);
		}

		TScript<std::optional<int32>> ChooseStandardOrOwn(FMenus& Menus)
		{
			return ChooseLine(Menus,
				[&Menus]
				{
					const FProgramTables& Tables = Menus.Files.Tables;
					const FMenuStage& Stage = Menus.Stage;
					FLinesPage Page;
					Page.Header = Tables.SelectLevel;
					Page.Lines = {Tables.StandardLevel, Tables.CustomLevel};
					Page.First = FTextPlace::Left(Stage.Width() / 8, Stage.Height() / 2);
					Page.Apart = Stage.Height() / 5;
					Page.Calm = FMenuStage::Gentle;
					return Page;
				});
		}

		/** As many rabbits run below as there are to be roasted, in rows of eight, each row farther behind and smaller. */
		void DrawRabbits(FMenuStage& Stage, int32 Count)
		{
			constexpr int32 InRow = 8;
			constexpr int32 PicturesOfRun = 10;
			constexpr int32 Jazz = 0xb;
			constexpr int32 Spaz = 0xd;
			for (int32 Rabbit = 0; Rabbit < Count; ++Rabbit)
			{
				const int32 Row = Rabbit / InRow;
				const int32 ToEnd = Count - Rabbit;
				const int32 Place = (ToEnd < InRow ? Rabbit : ToEnd) % InRow;
				const int32 Apart = (Row + 16) * Stage.Width() / 320;
				const int32 Ground = Stage.Height() * 3 / 4;
				const int32 Y = Count < InRow ? Ground : Ground + Stage.Height() / 3 / (Count / InRow + 1) * (Row - Count / (2 * InRow) - 1);
				const int32 Picture = ((0x40 * Rabbit + Stage.Clock.Ticks()) >> 2) % PicturesOfRun;
				const int32 Frame = Stage.FrameOf(((Row ^ Rabbit) & 1) == 0 ? Jazz : Spaz, Picture);
				ShowScaled(Stage.OnPage(), Frame, Stage.Width() / 2 + Place * Apart - InRow * (Apart / 2), Y, 0x40 - ToEnd / 2);
			}
		}

		/** How many roasts a battle goes to; false where the player goes back. */
		TScript<bool> ChooseGoal(FMenus& Menus, int32& Goal, bool bOnDone)
		{
			constexpr int32 MostRoasts = 100;
			enum ELine : int32
			{
				Number,
				Done,
			};
			FMenuStage& Stage = Menus.Stage;
			int32 Line = bOnDone ? Done : Number;
			Stage.BeginPage();
			while (true)
			{
				const auto PlaceOf = [&Stage](int32 Which) { return FTextPlace::Middle(0, Stage.Height() * (Which == Number ? 3 : 7) / 8); };
				Stage.BeginPicture();
				Stage.BeginLetters();
				Stage.WriteHeader(Menus.Text(MenuText::BattleGame));
				DrawRabbits(Stage, Goal);
				Stage.WriteLine(PlaceOf(Number), Menus.Text(MenuText::RoastsToWin), Line == Number);
				Stage.Write(FTextPlace::Middle(0, Stage.Height() * 5 / 8), std::to_string(Goal));
				Stage.WriteLine(PlaceOf(Done), Menus.Text(MenuText::Done), Line == Done);
				Stage.EndLetters();
				Stage.EndPicture({LogoLamp, Stage.LampAt(Stage.Width() / 2, PlaceOf(Line).Y, FMenuLamp::EKind::Bar, 2)});
				co_await FNextStep{};
				const EMenuKey Key = Menus.TakeKey(true);
				Goal = SideAfter(Key, Goal - 1, MostRoasts) + 1;
				if (Key == EMenuKey::Escape || (Key == EMenuKey::Enter && Line == Done))
				{
					co_return Key == EMenuKey::Enter;
				}
				Line = Key == EMenuKey::Enter ? static_cast<int32>(Done) : LineAfter(Key, Line, 2);
			}
		}

		void BeginWith(FNewGame& Game, const FChosenEpisode& Episode, int32 Difficulty)
		{
			Game.Level = Episode.bIsStage ? Episode.Level : BeginningOf(Episode.Level, Difficulty);
			Game.Episode = Episode.File;
			Game.OtherGame = Episode.OtherGame;
			Game.LeftLevel = Episode.LeftLevel;
			Game.Difficulty = Difficulty;
		}

		TScript<std::optional<FNewGame>> RunSingleGame(FMenus& Menus)
		{
			FNewGame Game;
			while (const std::optional<FChosenEpisode> Episode = co_await ChooseEpisode(Menus))
			{
				while (const std::optional<FWho> Who = co_await ChooseCharacter(Menus))
				{
					if (const std::optional<int32> Difficulty = co_await ChooseDifficulty(Menus, *Who))
					{
						BeginWith(Game, *Episode, *Difficulty);
						Game.Players = {{.Who = *Who}};
						co_return Game;
					}
				}
			}
			co_return std::nullopt;
		}

		std::string OwnLevelFor(const FGameFolder& Folder, EGameMode Mode)
		{
			constexpr std::string_view Race = "arace1.j2l";
			switch (Mode)
			{
			case EGameMode::Battle:
				return "battle1.j2l";
			case EGameMode::Race:
				// The edition for Christmas looks for the same, but comes with another.
				return std::string(Folder.Has(Race) ? Race : "race1.j2l");
			case EGameMode::TreasureHunt:
				return "treasur1.j2l";
			default:
				return "capture1.j2l";
			}
		}

		/** The level of the game's own for a mode, or any other. */
		TScript<std::optional<std::string>> ChooseLevelFor(FMenus& Menus, EGameMode Mode)
		{
			while (const std::optional<int32> Kind = co_await ChooseStandardOrOwn(Menus))
			{
				if (*Kind == 0)
				{
					co_return OwnLevelFor(Menus.Files.Folder, Mode);
				}
				if (const std::optional<std::string> Level = co_await ChooseOwnLevel(Menus))
				{
					co_return Level;
				}
			}
			co_return std::nullopt;
		}

		/** The pages behind that with the players. Shown stands beside the choice of how hard it is to be. */
		TScript<bool> ChooseWhere(FMenus& Menus, FNewGame& Game, FWho Shown)
		{
			if (Game.Mode != EGameMode::Cooperative)
			{
				const std::optional<std::string> Level = co_await ChooseLevelFor(Menus, Game.Mode);
				Game.Level = Level.value_or(std::string());
				co_return Level.has_value();
			}
			while (const std::optional<FChosenEpisode> Episode = co_await ChooseEpisode(Menus))
			{
				if (const std::optional<int32> Difficulty = co_await ChooseDifficulty(Menus, Shown))
				{
					BeginWith(Game, *Episode, *Difficulty);
					co_return true;
				}
			}
			co_return false;
		}

		TScript<std::optional<FNewGame>> RunPartyGame(FMenus& Menus)
		{
			constexpr int32 GemsToWin = 100;
			constexpr int32 PointsToWin = 10;
			FNewGame Game;
			Game.Mode = Menus.Files.Tables.bIsForChristmas ? EGameMode::TreasureHunt : EGameMode::Cooperative;
			int32 Roasts = 5;
			while (const std::optional<int32> Mode = co_await ChooseMode(Menus, LineOf(Game.Mode)))
			{
				Game.Mode = static_cast<EGameMode>(static_cast<int32>(EGameMode::Cooperative) + *Mode);
				Game.Goal = Game.Mode == EGameMode::CaptureTheFlag ? PointsToWin : GemsToWin;
				bool bComesBack = false;
				while (true)
				{
					if (Game.Mode == EGameMode::Battle)
					{
						if (!co_await ChooseGoal(Menus, Roasts, bComesBack))
						{
							break;
						}
						Game.Goal = Roasts;
					}
					// The original shows on a later page whom the first player played before this choice.
					const FWho Before = WhoOf(Menus, Menus.Host.Settings().SecondGame.Players.front());
					const std::optional<std::vector<FNewGame::FEntrant>> Players = co_await ChoosePlayers(Menus);
					if (Players)
					{
						Game.Players = *Players;
						if (co_await ChooseWhere(Menus, Game, Before))
						{
							co_return Game;
						}
						break;
					}
					if (Game.Mode != EGameMode::Battle)
					{
						break;
					}
					bComesBack = true;
				}
			}
			co_return std::nullopt;
		}
	}

	std::string BeginningOf(std::string FirstLevel, int32 Difficulty)
	{
		return Difficulty == 0 && LevelKey(FirstLevel) == "castle1" ? "trainer.j2l" : std::move(FirstLevel);
	}

	TScript<std::optional<FNewGame>> RunNewGame(FMenus& Menus)
	{
		while (const std::optional<int32> Kind = co_await ChooseKind(Menus))
		{
			std::optional<FNewGame> Game;
			if (*Kind == 0)
			{
				Game = co_await RunSingleGame(Menus);
			}
			else
			{
				Game = co_await RunPartyGame(Menus);
			}
			if (Game)
			{
				co_return Game;
			}
		}
		co_return std::nullopt;
	}
}
