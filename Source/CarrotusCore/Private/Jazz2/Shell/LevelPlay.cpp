#include "GameScripts.h"

#include "Jazz2/Menus/LevelCover.h"
#include "Jazz2/Play/CheatTyping.h"
#include "PlayerControls.h"
#include "SavedPicture.h"
#include "Shell/PartyInput.h"

namespace Carrotus::Jazz2
{
	namespace
	{
		/** What a player wants to see in place of the level. */
		enum class EPage : uint8
		{
			None,
			Load,
			Save,
			Options,
			Help,
		};

		/** A level from its first step to its last. */
		class FLevelRun
		{
		public:
			FLevelRun(FGameParts& InGame, FGameCourse& InCourse, const FRecording* InRecording)
				: Game(InGame), Course(InCourse), Level(*InGame.Level), State(Level.State), Recording(InRecording), Cover(InGame.Menus), Controls(InCourse.Controls)
			{
				if (Recording != nullptr)
				{
					Level.Picture.SetRecorded();
				}
			}

			TScript<ELevelLeft> Run()
			{
				Game.ShowLevel();
				while (true)
				{
					Step();
					co_await FNextStep{};
					if (const EPage Wanted = std::exchange(Page, EPage::None); Wanted != EPage::None)
					{
						co_await ShowPage(Wanted);
					}
					if (Leaves)
					{
						co_return *Leaves;
					}
					if (Course.Now.Mode == EGameMode::Single && State.Players[0].Lives < 0)
					{
						const bool bGoesOn = co_await AskToContinue(Game, State.Players[0].Character);
						Course.Players.clear();
						co_return bGoesOn ? ELevelLeft::BeginsAgain : ELevelLeft::GameOver;
					}
					if (State.Exit != ELevelExit::None && !State.bWaitsForKey)
					{
						co_return State.Exit == ELevelExit::Done ? ELevelLeft::Done : ELevelLeft::GameOver;
					}
				}
			}

		private:
			using FInputs = FPlayerControls::FInputs;

			void Step()
			{
				// A key that opens the menu or brings a pause is read as the step begins, and that step is still played.
				const bool bSteps = !Cover.IsThere();
				if (!bSteps)
				{
					WaitBehind(Level.World, State);
				}
				if (Cover.TakesKeys())
				{
					ClearHeard();
				}
				else
				{
					FPlayRequest Request;
					const FInputs Inputs = Recording != nullptr ? TakeRecorded() : TakeKeys(Request);
					if (bSteps)
					{
						StepGame(Level.World, State, Level.Output, Inputs, Request);
						Level.Left = Level.Output.Left ? Level.Output.Left : Level.Left;
						LetFeel();
					}
					else
					{
						ClearHeard();
						TakeRequest(Level.World, State, Level.Output, Request);
					}
				}
				if (Cover.TakesKeys())
				{
					Answer(Cover.Step());
				}
				else
				{
					Game.Menus.Keys.Forget();
				}
				Game.bPlays = !Cover.TakesKeys();
				LetSound();
				Draw(Cover.IsThere() ? &Cover : nullptr);
			}

			/** Nobody plays a recording. */
			void LetFeel()
			{
				for (std::size_t Player = 0; Recording == nullptr && Player < static_cast<std::size_t>(Level.World.PlayerCount); ++Player)
				{
					const bool bHurt = Level.Output.Hurt[Player];
					Game.Shakes.Feel(ControllerOf(Game.Menus.Input, Course.Controls, Player), {bHurt, bHurt && State.Players[Player].Health == 0, Level.Output.Blast[Player]});
				}
			}

			void Draw(const IPlayCover* Before)
			{
				Level.Picture.SetAmbientLight(Game.Settings().SecondGame.bAmbientLight);
				Level.Picture.Step(State, Level.Output, Before);
			}

			void ClearHeard()
			{
				Level.Output.Sounds.clear();
				Level.Output.News.clear();
				Level.Output.Music = EMusicOrder::GoesOn;
			}

			/** The first step has the second set of keys. The recording ends with its last, or with a key that is good for something. */
			FInputs TakeRecorded()
			{
				FInputs Inputs{};
				const std::size_t Players = Recording->Characters.size();
				const std::size_t First = (static_cast<std::size_t>(State.Steps) + 1) * Players;
				for (std::size_t Player = 0; Player < Players; ++Player)
				{
					const bool bIsThere = First + Player < Recording->Keys.size();
					Inputs[Player] = bIsThere ? Recording->Keys[First + Player] : FPlayerInput{};
					Leaves = bIsThere ? Leaves : ELevelLeft::MainMenu;
				}
				FMenuKeys& Keys = Game.Menus.Keys;
				for (EMenuKey Key = Keys.Take(); Key != EMenuKey::None; Key = Keys.Take())
				{
					Leaves = Key == EMenuKey::Escape || Key == EMenuKey::Enter ? ELevelLeft::MainMenu : Leaves;
				}
				Leaves = Keys.TakeLetter() != 0 ? ELevelLeft::MainMenu : Leaves;
				return Inputs;
			}

			FInputs TakeKeys(FPlayRequest& Request)
			{
				FControlInput Input = Game.Menus.Input;
				const FControlBindings& SecondKeyboard = Game.Settings().SecondGame.SecondKeyboard;
				if (ShareKeyboard(Course.Controls))
				{
					Input.KeepFor(SecondKeyboard);
				}
				const FInputs Inputs = Controls.Read(Input, SecondKeyboard, Game.Host.IsCapsLockOn(), Cover.bIsPaused);
				if (Input.IsPressed(EAction::Menu, true))
				{
					// As in the original, a level that was about to be left is not left then.
					State.Exit = ELevelExit::None;
					State.bWaitsForKey = false;
					Cover.OpenMenu();
				}
				if (Input.IsPressed(EAction::Pause, true))
				{
					Cover.bIsPaused = !Cover.bIsPaused;
				}
				// Who loses the controller they play with gets a pause.
				Cover.bIsPaused = Cover.bIsPaused || HasLostControls(Input, Course.Controls);
				constexpr std::array<std::pair<std::string_view, EPage>, 3> Pages{{{"F1", EPage::Help}, {"F5", EPage::Load}, {"F6", EPage::Save}}};
				for (const auto& [Key, Shown] : Pages)
				{
					Page = Input.IsFreePressed(Key) ? Shown : Page;
				}
				if (Level.World.PlayerCount == 1)
				{
					constexpr int32 First = static_cast<int32>(EAction::Weapon1);
					for (int32 Weapon = First; Weapon <= static_cast<int32>(EAction::Weapon9); ++Weapon)
					{
						Request.Weapon = Input.IsPressed(static_cast<EAction>(Weapon), true) ? static_cast<int8>(Weapon - First + 1) : Request.Weapon;
					}
				}
				if (Level.World.Mode == EGameMode::Single)
				{
					Request.Cheat = TakeCheat(Input);
				}
				return Inputs;
			}

			ECheat TakeCheat(const FControlInput& Input)
			{
				ECheat Cheat = ECheat::None;
				for (const char Letter : Input.Typed())
				{
					const ECheat Whole = Typing.Type(Letter, Game.Files.Tables.Cheats);
					Cheat = Whole != ECheat::None ? Whole : Cheat;
				}
				if (Input.IsFreePressed("Enter"))
				{
					Typing.Forget();
				}
				if (Cheat == ECheat::Counted)
				{
					constexpr int32 GoesRoundAfter = 4;
					Course.Now.Cheats = (Course.Now.Cheats + 1) % GoesRoundAfter;
				}
				Leaves = Cheat == ECheat::LeaveProgram ? ELevelLeft::LeaveProgram : Leaves;
				return Cheat;
			}

			void Answer(ELevelAnswer Given)
			{
				constexpr int32 HurryFor = 4;
				if (!Cover.TakesKeys())
				{
					State.CamerasHurry = HurryFor;
				}
				switch (Given)
				{
				case ELevelAnswer::NewGame:
					Leaves = ELevelLeft::NewGame;
					break;
				case ELevelAnswer::MainMenu:
					Leaves = ELevelLeft::MainMenu;
					break;
				case ELevelAnswer::LoadGame:
					Page = EPage::Load;
					break;
				case ELevelAnswer::SaveGame:
					Page = EPage::Save;
					break;
				case ELevelAnswer::Options:
					Page = EPage::Options;
					break;
				default:
					break;
				}
			}

			void LetSound()
			{
				FGameSound& Sound = Game.Sound;
				Sound.Take(Level.Output.Sounds);
				Sound.LowerSong(State.MusicLoss);
				switch (Level.Output.Music)
				{
				case EMusicOrder::Resumes:
					Sound.StartSong();
					break;
				case EMusicOrder::Stops:
					Sound.PauseSong();
					break;
				case EMusicOrder::LevelSong:
					Sound.PauseSong();
					if (std::exchange(Level.bHasBossSong, false))
					{
						Sound.SetSong(Game.ReadSong(Level.World.Level.Music));
					}
					else
					{
						Sound.SendSongBack();
					}
					Sound.StartSong();
					Sound.FadeIn();
					break;
				case EMusicOrder::FirstBoss:
				case EMusicOrder::SecondBoss:
					Sound.PauseSong();
					Sound.SetSong(Game.ReadSong(Level.Output.Music == EMusicOrder::FirstBoss ? "Boss1" : "Boss2"));
					Sound.StartSong();
					Level.bHasBossSong = true;
					break;
				default:
					break;
				}
				if (!Cover.TakesKeys() && bIsStill != Cover.bIsPaused)
				{
					bIsStill = Cover.bIsPaused;
					bIsStill ? Sound.FadeOut() : Sound.FadeIn();
				}
			}

			TScript<> ShowPage(EPage Shown)
			{
				FMenus& Menus = Game.Menus;
				FSavedLevel Kept;
				if (Shown == EPage::Save)
				{
					Kept = KeepGame();
				}
				Game.ShowMenus();
				const int32 Before = Menus.Stage.Clock.Ticks();
				switch (Shown)
				{
				case EPage::Load:
					if (FLoadChoice Load = co_await RunLoadPage(Menus); Load.Game)
					{
						Course = FGameCourse::Of(std::move(*Load.Game));
						Leaves = ELevelLeft::Loaded;
					}
					break;
				case EPage::Save:
					co_await RunSavePage(Menus, std::move(Kept));
					break;
				case EPage::Options:
					co_await RunOptions(Menus, true);
					Level.Picture.SetWords(Game.Files.Words, Game.Files.IsEnglish());
					break;
				default:
					co_await RunHelpPage(Menus);
					break;
				}
				ComeBack(State, Menus.Stage.Clock.Ticks() - Before);
				Level.Picture.BeginLight(Level.LightNow());
				// The key that closed the page says nothing to the level.
				Menus.Input.ForgetPressed();
				Game.ShowLevel();
			}

			FSavedLevel KeepGame()
			{
				Draw(nullptr);
				FSavedLevel Kept = Course.Now;
				Kept.Picture = TakeSavedPicture(Level.Picture);
				for (std::size_t Index = 0; Index < Kept.Players.size(); ++Index)
				{
					Kept.Players[Index] = KeepPlayer(State.Players[Index]);
				}
				Kept.Play = std::make_shared<const FPlayState>(State);
				Kept.LevelSum = Level.World.Level.Checksum;
				if (Kept.LeftLevel.empty())
				{
					Kept.Left = Level.Left;
					Kept.LeftSum = Kept.LevelSum;
				}
				return Kept;
			}

			FGameParts& Game;
			FGameCourse& Course;
			FLevelInPlay& Level;
			FPlayState& State;
			const FRecording* Recording;
			FLevelCover Cover;
			FPlayerControls Controls;
			FCheatTyping Typing;
			EPage Page = EPage::None;
			std::optional<ELevelLeft> Leaves;
			/** Everything has fallen silent for a pause. */
			bool bIsStill = false;
		};
	}

	TScript<ELevelLeft> PlayLevel(FGameParts& Game, FGameCourse& Course, const FRecording* Recording)
	{
		FLevelRun Run(Game, Course, Recording);
		co_return co_await Run.Run();
	}
}
