#include "Episodes/EpisodeWays.h"
#include "Guests/OtherEpisodes.h"
#include "Jazz1/Formats/Program.h"
#include "Jazz1/Shell/Shell.h"
#include "Jazz2/Formats/ProgramTables.h"
#include "Library/GameFolder.h"
#include "Presentation/FrameLayout.h"
#include "Support/Jazz2Shell.h"
#include "Support/OwnCharacter.h"
#include "Support/PlayerGames.h"
#include "Support/StrewnEpisodes.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <array>
#include <cstdio>
#include <format>
#include <optional>
#include <random>

using namespace Carrotus;

namespace
{
	constexpr std::array<FDisplaySize, 10> Windows{{{640, 480}, {1280, 720}, {1280, 800}, {1920, 1080}, {2480, 1395}, {3440, 1440}, {5120, 1440}, {800, 600}, {320, 200}, {1000, 1400}}};

	/** The words a game listens for, which only its own program knows. */
	std::vector<std::string> CheatsOf(const FInstalledEdition& Installed)
	{
		const FGameFolder Folder(Installed.Folder());
		const auto Listed = [](const auto& Tables)
		{
			REQUIRE(Tables);
			std::vector<std::string> Words(Tables.Value().Cheats.begin(), Tables.Value().Cheats.end());
			std::erase(Words, "");
			REQUIRE(!Words.empty());
			return Words;
		};
		const TResult<std::vector<uint8>> Program = Folder.Read(Installed.Program.filename().string());
		REQUIRE(Program);
		return EditionOf(Installed.Edition).Game == EGame::Jazz1 ? Listed(Jazz1::ReadProgramTables(Program.Value())) : Listed(Jazz2::ReadProgramTables(Program.Value()));
	}

	/** An episode of the player's own, and the game it is played in. */
	struct FOwn
	{
		std::string_view Key;
		EEdition Game;
	};
	constexpr std::array OwnEpisodes{FOwn{"StrewnA", EEdition::Jazz1}, FOwn{"StrewnB", EEdition::Jazz1}, FOwn{"StrewnC", EEdition::Jazz2}, FOwn{"StrewnD", EEdition::Jazz2}};

	/**
	 * What is the player's own, in a folder that no other run of the tests writes to: a character for each rabbit there is, the last with
	 * nothing but a name, and episodes strewn with things of both games.
	 */
	const Tests::FScratchFolder& OwnFiles()
	{
		static const Tests::FScratchFolder Files(std::format("Anybody{}", std::random_device{}()));
		static const bool bWritten = []
		{
			const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
			Tests::WriteCharacter(Files, "One", Mods::EPlaysLike::Jazz);
			Tests::WritePink(Files, Game, "One", Jazz2::AnimationSet::Jazz);
			Tests::WritePink(Files, Game, "One", Jazz2::AnimationSet::Explosions, std::array{3});
			Tests::WriteCharacter(Files, "Two", Mods::EPlaysLike::Spaz);
			Tests::WritePink(Files, Game, "Two", Jazz2::AnimationSet::SpazTwo);
			Tests::WriteCharacter(Files, "Three", Mods::EPlaysLike::Lori);
			Tests::WritePink(Files, Game, "Three", Jazz2::AnimationSet::Lori);
			Tests::WritePink(Files, Game, "Three", Jazz2::AnimationSet::MenuPictures, std::array{0xc, 9, 3});
			Tests::WriteCharacter(Files, "Four", Mods::EPlaysLike::FirstJazz);
			Tests::FXorShift32 Dice(4711);
			for (std::size_t Index = 0; Index < OwnEpisodes.size(); ++Index)
			{
				const std::string_view Model = OwnEpisodes[Index].Game == EEdition::Jazz1 ? Tests::FirstModels[Index] : Tests::SecondModels[Index - 2];
				Tests::WriteStrewn(Files, std::string(OwnEpisodes[Index].Key), Model, Dice);
			}
			return true;
		}();
		static_cast<void>(bWritten);
		return Files;
	}

	/** Somebody who has the games set up in any way, begins anywhere, and presses whatever comes to hand. */
	class FAnybody
	{
	public:
		explicit FAnybody(uint32 Seed) : Dice(Seed * 0x9e3779b9u | 1u)
		{
			ChooseSettings();
			const std::vector<FInstalledEdition>& All = Tests::PlayerGames().Editions;
			Running = All[Any(static_cast<uint32>(All.size()))].Edition;
			if (Any(6) == 0)
			{
				Host.Lent = {*Tests::PlayerGames().Find(Running)};
			}
			else
			{
				Host.Lent = All;
			}
			Host.Controllers = static_cast<int32>(Any(5));
			Host.Dice = Dice.Next();
			if (Any(3) != 0 && Tests::PlayerGames().Find(EEdition::Jazz2) != nullptr)
			{
				Host.Player = OwnFiles().Path;
			}
			ListOthers();
			Begin();
		}

		void Play(int32 Steps)
		{
			std::vector<int16> Sound(IGameShell::SoundRate / 70 * 2);
			for (int32 Step = 0; Step < Steps; ++Step)
			{
				if (Any(400) == 0)
				{
					Window = Windows[Any(static_cast<uint32>(Windows.size()))];
					Run->Game->SetArea(Window);
				}
				if (Any(500) == 0)
				{
					ChooseDisplay();
					ChooseRules();
				}
				if (Any(700) == 0)
				{
					// Plugged in or pulled out.
					Host.Controllers = static_cast<int32>(Any(5));
				}
				PressSomething();
				Run->Step();
				INFO(std::format("step {} of {}", Step, EditionOf(Running).Key));
				if (Run->Game->Failure())
				{
					FAIL(Run->Game->Failure()->Message);
				}
				Run->Game->RenderSound(Sound);
				Look();
				if (Host.WentTo || Run->Game->IsOver())
				{
					GoOver(Host.WentTo.value_or(FGameEntry{Running, true, {}}));
				}
			}
		}

		int32 StepsInPlay = 0;
		int32 StepsInOwnEpisodes = 0;
		int32 TimesGoneOver = 0;
		int32 TimesAtSaves = 0;
		/** The first game's, with the moment. */
		bool HasSaved() const
		{
			return std::ranges::any_of(Host.Files, [](const auto& File) { return File.first.starts_with("SAVE.") && File.second.size() > 10000; });
		}

	private:
		uint32 Any(uint32 Count) { return Dice.Below(Count); }
		bool Sometimes() { return Any(2) == 0; }
		ELike AnyGame() { return Sometimes() ? ELike::FirstGame : ELike::SecondGame; }
		/** Or nobody, or somebody who is not there. */
		std::string AnyOwn() { return std::array{"", "", "One", "Two", "Three", "Four", "Five"}[Any(7)]; }
		EPlayStyle AnyStyle() { return Sometimes() ? EPlayStyle::FirstGame : EPlayStyle::SecondGame; }

		void ChooseDisplay()
		{
			FDisplayOptions& Display = Host.Chosen.Display;
			Display.ViewWidth = static_cast<EViewWidth>(Any(5) < 3 ? 0 : Any(3));
			Display.Pixels = Sometimes() ? EPixelShape::Tall : EPixelShape::Square;
			Display.Art = Sometimes() ? EPictureArt::Smooth : EPictureArt::Pixels;
			Display.bGlow = Sometimes();
			Display.bLights = Sometimes();
			Display.Screen = Sometimes() ? EScreenKind::Tube : EScreenKind::Flat;
			Display.FirstCamera = AnyGame();
			Display.SecondCamera = AnyGame();
			Display.FirstHud = static_cast<EHud>(Any(3));
			Display.SecondHud = static_cast<EHud>(Any(3));
		}

		void ChooseRules()
		{
			FRules& Rules = Host.Chosen.Rules;
			for (bool* const Rule : {&Rules.bAllInSightAwake, &Rules.bMusicGoesOn, &Rules.bLoadsInLastLevel, &Rules.bWholeGround, &Rules.bWholeEffects, &Rules.bSongKeepsTempo,
				&Rules.bRetryBonusStages, &Rules.bWholeSaves, &Rules.bInstantLoads, &Rules.bSlowMotionStays, &Rules.bRightPlanetNumbers, &Rules.bSeeThroughPassages, &Rules.bShowsEnemies, &Rules.bShowsItems, &Rules.bShowsWaysOut, &Rules.bEndlessLevelTime,
				&Rules.bDropsThrough, &Rules.bKeepsProgress, &Rules.bLifeForGems, &Rules.bPepperAlone, &Rules.bSnowGoesOn, &Rules.bFlagDrops, &Rules.bAllParties})
			{
				*Rule = Sometimes();
			}
			Rules.AutoFire = static_cast<EAutoFire>(Any(4));
		}

		void ChooseSettings()
		{
			ChooseDisplay();
			ChooseRules();
			FPlayerSettings& Chosen = Host.Chosen;
			Chosen.GroundDetail = static_cast<EGroundDetail>(Any(3));
			Chosen.Sound.bAsOnSoundCard = Sometimes();
			Chosen.SecondGame.bOriginalSound = Sometimes();
			Chosen.SecondGame.bAmbientLight = Sometimes();
			Chosen.Finished = {Any(4) != 0, Any(4) != 0};
			Chosen.Styles.InFirstGame = AnyStyle();
			Chosen.Styles.InSecondGame = AnyStyle();
			Chosen.Styles.ArmsInFirstGame = AnyStyle();
			Chosen.Styles.ArmsInSecondGame = AnyStyle();
			for (FArmSet* const Endless : {&Chosen.Styles.EndlessInFirstGame, &Chosen.Styles.EndlessInSecondGame})
			{
				for (int32 Arm = 0; Arm < ArmCount; ++Arm)
				{
					if (Sometimes())
					{
						Endless->Turn(static_cast<EArm>(Arm));
					}
				}
			}
			FSecondGameOptions& Second = Chosen.SecondGame;
			Second.PlayerCount = 1 + static_cast<int32>(Any(FSecondGameOptions::MostPlayers));
			Second.bControlsChosen = Sometimes();
			for (FLocalPlayer& Player : Second.Players)
			{
				Player.Name = Sometimes() ? "Somebody" : "";
				Player.Rabbit = static_cast<int32>(Any(FLocalPlayer::RabbitCount));
				Player.Own = AnyOwn();
				Player.Colours = Sometimes() ? Dice.Next() : 0;
			}
			Window = Windows[Any(static_cast<uint32>(Windows.size()))];
		}

		void ListOthers()
		{
			Host.Others.clear();
			for (const FInstalledEdition& Installed : Host.Lent)
			{
				if (Installed.Edition != Running)
				{
					Host.Others.push_back(Installed.Edition);
				}
			}
		}

		void Take(TResult<std::unique_ptr<IGameShell>> Game)
		{
			REQUIRE(Game);
			Game.Value()->SetArea(Window);
			Cheats = CheatsOf(*Tests::PlayerGames().Find(Running));
			ToTap.clear();
			Run.emplace(std::move(Game.Value()), Host);
		}

		void Enter(const FGameEntry& Entry)
		{
			const FInstalledEdition& Installed = *Tests::PlayerGames().Find(Entry.Game);
			Take(EditionOf(Entry.Game).Game == EGame::Jazz1 ? Jazz1::FShell::Open(Installed, Host, Entry) : Jazz2::FShell::Open(Installed, Host, Entry));
		}

		/** In the menus, in any level, or on a visit to another game. */
		void Begin()
		{
			const FInstalledEdition& Installed = *Tests::PlayerGames().Find(Running);
			const FGameFolder Folder(Installed.Folder());
			const uint32 How = Any(8);
			if (How == 0)
			{
				Enter({Running, Sometimes(), {}});
				return;
			}
			if ((How == 1 && Visit()) || ((How == 2 || How == 3) && PlayOwn()))
			{
				return;
			}
			if (EditionOf(Running).Game == EGame::Jazz1)
			{
				std::vector<Jazz1::FStartAt> Levels;
				for (int32 World = 0; World < 100; ++World)
				{
					for (int32 Level = 0; Level < 4; ++Level)
					{
						if (Folder.Has(std::format("LEVEL{}.{:03}", Level, World)))
						{
							Levels.push_back({World, Level});
						}
					}
				}
				Jazz1::FStartAt Start = Levels[Any(static_cast<uint32>(Levels.size()))];
				Start.Difficulty = static_cast<Jazz1::EDifficulty>(Any(4));
				Start.Party.Count = Sometimes() ? 1 : 1 + static_cast<int32>(Any(Jazz1::FParty::Most));
				for (Jazz1::EHero& Hero : Start.Party.Heroes)
				{
					Hero = static_cast<Jazz1::EHero>(Any(4));
				}
				std::ranges::generate(Start.Party.Own, [this] { return AnyOwn(); });
				Take(Jazz1::FShell::Open(Installed, Host, Start));
				return;
			}
			const std::vector<std::string> Levels = Folder.Names(".j2l");
			Jazz2::FStartAt Start{.Level = Levels[Any(static_cast<uint32>(Levels.size()))], .Difficulty = static_cast<int32>(Any(4))};
			Start.Character = std::array{Jazz2::Character::Jazz, Jazz2::Character::Spaz, Jazz2::Character::Lori, Jazz2::Character::FirstJazz}[Any(Host.Lent.size() > 1 ? 4 : 3)];
			Take(Jazz2::FShell::Open(Installed, Host, Start));
		}

		bool Visit()
		{
			const std::vector<FOtherEpisode> Episodes = ReadOtherEpisodes(Host);
			if (Episodes.empty())
			{
				return false;
			}
			const FOtherEpisode& Episode = Episodes[Any(static_cast<uint32>(Episodes.size()))];
			GoTo(Episode.Game, Episode.Key);
			return true;
		}

		bool PlayOwn()
		{
			const FOwn& Own = OwnEpisodes[Any(static_cast<uint32>(OwnEpisodes.size()))];
			if (Host.Player.empty() || !Host.Installed(Own.Game))
			{
				return false;
			}
			GoTo(Own.Game, Episodes::OwnSign + std::string(Own.Key));
			return true;
		}

		void GoTo(EEdition Game, const std::string& Episode)
		{
			FVisit Visit{Running, Episode, static_cast<int32>(Any(4)), {}};
			for (uint32 Count = Sometimes() ? 1 : 1 + Any(4); Count > 0; --Count)
			{
				const auto Rabbit = static_cast<EVisitor>(Any(4));
				Visit.Who.emplace_back(Rabbit, AnyOwn());
			}
			GoOver({Game, false, Visit});
		}

		/** As the port goes from one game to another: each has saves of its own. */
		void GoOver(const FGameEntry& Entry)
		{
			++TimesGoneOver;
			bIsInOwn = Entry.Visit && Episodes::IsOwn(Entry.Visit->Episode);
			Run.reset();
			Host.WentTo.reset();
			std::swap(Host.FilesOfOthers[Running], Host.Files);
			Running = Entry.Game;
			Host.Files = std::move(Host.FilesOfOthers[Running]);
			ListOthers();
			Enter(Entry);
		}

		/** The second game listens at any time, the first one in a pause and to one key after the other. */
		void TypeCheat()
		{
			const std::string& Word = Cheats[Any(static_cast<uint32>(Cheats.size()))];
			if (EditionOf(Running).Game == EGame::Jazz2)
			{
				Run->Type(Word);
				return;
			}
			ToTap = {"P", "BackSpace"};
			std::ranges::transform(Word, std::back_inserter(ToTap), [](char Letter) { return std::string(1, Letter); });
			std::ranges::reverse(ToTap);
		}

		void PressSomething()
		{
			StepsInPlay += Run->Game->IsPlaying() ? 1 : 0;
			StepsInOwnEpisodes += Run->Game->IsPlaying() && bIsInOwn ? 1 : 0;
			if (HeldFor > 0 && --HeldFor > 0)
			{
				return;
			}
			if (!Held.empty())
			{
				Run->Release(Held, HeldOn);
				Held.clear();
			}
			if (!ToTap.empty())
			{
				Held = std::move(ToTap.back());
				ToTap.pop_back();
				HeldOn = 0;
				HeldFor = 6;
				Run->Press(Held);
				return;
			}
			const bool bPlays = Run->Game->IsPlaying();
			static constexpr std::array<std::string_view, 24> InPlay{"Right", "Right", "Right", "Right", "D", "D", "Left", "A", "Up", "Down", "LeftAlt", "LeftAlt", "LeftAlt", "SpaceBar", "SpaceBar", "SpaceBar",
				"G", "H", "LeftControl", "LeftShift", "T", "One", "Six", "Nine"};
			static constexpr std::array<std::string_view, 12> InMenus{"Enter", "Enter", "Enter", "Down", "Down", "Down", "Up", "Right", "Left", "Escape", "Y", "BackSpace"};
			static constexpr std::array<std::string_view, 9> OnController{"Gamepad_DPad_Right", "Gamepad_DPad_Right", "Gamepad_DPad_Left", "Gamepad_FaceButton_Bottom", "Gamepad_FaceButton_Bottom",
				"Gamepad_FaceButton_Left", "Gamepad_FaceButton_Top", "Gamepad_DPad_Down", "Gamepad_Special_Right"};
			if (bPlays && Any(60) == 0)
			{
				TypeCheat();
				return;
			}
			if (bPlays && Any(50) == 0)
			{
				// The windows for saving and loading, where Enter is what is pressed most.
				ToTap = {std::string(Sometimes() ? "F5" : "F6")};
				++TimesAtSaves;
				return;
			}
			HeldOn = 0;
			if (Host.Controllers > 0 && Any(3) == 0)
			{
				HeldOn = static_cast<int32>(Any(static_cast<uint32>(Host.Controllers)));
				Held = OnController[Any(static_cast<uint32>(OnController.size()))];
			}
			else if (bPlays && Any(80) != 0)
			{
				Held = InPlay[Any(static_cast<uint32>(InPlay.size()))];
			}
			else
			{
				Held = InMenus[Any(static_cast<uint32>(InMenus.size()))];
			}
			Run->Press(Held, HeldOn);
			HeldFor = bPlays ? 1 + static_cast<int32>(Any(40)) : 6 + static_cast<int32>(Any(20));
		}

		/** What is shown between two steps lies on the display. */
		void Look()
		{
			const double Alpha = Any(5) / 4.0;
			IGameShell& Game = *Run->Game;
			Game.Prepare(Alpha);
			const FFrame& Frame = Game.Latest();
			const FPixelScale Scale = Game.Scale();
			Layout.LayOut(Frame, Game.Previous(), Alpha, Game.Sheet(), Scale);
			const FBox Whole{0, 0, Frame.Width * Scale.X, Frame.Height * Scale.Y};
			const bool bAllInside = std::ranges::all_of(Layout.AllQuads(), [&](const FFrameQuad& Quad) { return Common(Quad.Box, Whole) == Quad.Box; });
			REQUIRE(bAllInside);
			REQUIRE((Whole.Width > 0 && Whole.Height > 0));
			if (Window.Width <= 1280 && Any(300) == 0)
			{
				Run->OnDisplay();
			}
		}

		Tests::FXorShift32 Dice;
		Tests::FMadeUpHost Host;
		EEdition Running = EEdition::Jazz1;
		bool bIsInOwn = false;
		FDisplaySize Window;
		std::optional<Tests::FShellRun> Run;
		FFrameLayout Layout;
		std::vector<std::string> Cheats;
		/** The keys to come, the next one last. */
		std::vector<std::string> ToTap;
		std::string Held;
		int32 HeldOn = 0;
		int32 HeldFor = 0;
	};
}

TEST_CASE("Whatever anybody chooses and presses, the games go on", "[Jazz1][Jazz2][Shell][Anybody]")
{
	if (!Tests::PlayerGames().HasEverything())
	{
		SKIP("not all games were found");
	}
	constexpr uint32 People = 24;
	constexpr int32 Steps = 1200;
	int32 StepsInPlay = 0;
	int32 StepsInOwnEpisodes = 0;
	int32 Saved = 0;
	for (uint32 Seed = 1; Seed <= People; ++Seed)
	{
		CAPTURE(Seed);
		FAnybody Somebody(Seed);
		Somebody.Play(Steps);
		StepsInPlay += Somebody.StepsInPlay;
		StepsInOwnEpisodes += Somebody.StepsInOwnEpisodes;
		Saved += Somebody.HasSaved() ? 1 : 0;
	}
	CHECK(StepsInPlay > static_cast<int32>(People) * Steps / 2);
	CHECK(StepsInOwnEpisodes > Steps);
	CHECK(Saved > 0);
}

TEST_CASE("Many more people, the first of them by --rng-seed", "[.][ManyPeople]")
{
	REQUIRE(Tests::PlayerGames().HasEverything());
	constexpr uint32 People = 200;
	constexpr int32 Steps = 6000;
	const uint32 First = Catch::rngSeed();
	for (uint32 Seed = First; Seed < First + People; ++Seed)
	{
		CAPTURE(Seed);
		// Told before they play, so that it is known who brought the program down.
		std::fputs(std::format("{}: ", Seed).c_str(), stderr);
		FAnybody Somebody(Seed);
		Somebody.Play(Steps);
		std::fputs(std::format("{} steps in play, {} of them in own episodes, {} times to another game or back to the menus, {} times to saved games{}\n", Somebody.StepsInPlay, Somebody.StepsInOwnEpisodes, Somebody.TimesGoneOver, Somebody.TimesAtSaves,
			Somebody.HasSaved() ? " and saved" : "").c_str(), stderr);
	}
}
