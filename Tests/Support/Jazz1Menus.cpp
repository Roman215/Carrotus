#include "Support/Jazz1Menus.h"

#include "Jazz1/Menus/BonusSums.h"
#include "Jazz1/Menus/GameChoice.h"
#include "Jazz1/Menus/HighScoreMenu.h"
#include "Jazz1/Menus/LoadMenu.h"
#include "Jazz1/Menus/MessageBoxes.h"
#include "Jazz1/Menus/PauseMenu.h"
#include "Jazz1/Menus/PlanetScreen.h"
#include "Jazz1/Menus/SlotWindow.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdlib>
#include <utility>

using namespace Carrotus::Jazz1;

namespace Carrotus::Tests
{
	namespace
	{
		uint32 KeyOf(std::string_view Name)
		{
			namespace K = MenuKey;
			constexpr std::array<std::pair<std::string_view, uint32>, 24> Keys{{{"up", K::Up}, {"down", K::Down}, {"left", K::Left},
				{"right", K::Right}, {"enter", K::Enter}, {"space", K::Space}, {"escape", K::Escape}, {"home", K::Home}, {"end", K::End},
				{"y", K::Y}, {"n", K::N}, {"1", K::One}, {"2", K::Two}, {"3", K::Three}, {"4", K::Four}, {"5", K::Five}, {"6", K::Six},
				{"a", K::A}, {"b", K::B}, {"c", K::C}, {"x", K::X}, {"z", K::Z}, {"other", K::Other}, {"ending", K::Ending}}};
			for (const auto& [KeyName, Key] : Keys)
			{
				if (KeyName == Name)
				{
					return Key;
				}
			}
			std::abort();
		}

		/** A table with a score of every length, one of them a cheater's. */
		FHighScores SomeScores()
		{
			constexpr std::array<int32, FHighScores::Count> Values{123456789, 12345678, 1234567, 123456, 12345, 1234, 999, 10, 0, -5};
			FHighScores Scores;
			for (std::size_t Index = 0; Index < Values.size(); ++Index)
			{
				Scores.Best[Index] = {std::string("NAME") + static_cast<char>('A' + Index), Values[Index]};
			}
			return Scores;
		}

		/** What the pause menu changes, with nothing behind it. */
		class FSomeOptions final : public IPauseOptions
		{
		public:
			explicit FSomeOptions(bool bInOfPort) : bOfPort(bInOfPort) {}

			bool HasPortOptions() const override { return bOfPort; }
			FValues Values() const override { return Now; }

			void Turn(EPauseLine Line, bool bUp) override
			{
				constexpr int32 VolumeStep = 8;
				constexpr int32 DetailCount = 3;
				if (Line == EPauseLine::SlowMotion)
				{
					Now.bSlowMotion = !Now.bSlowMotion;
				}
				else if (Line == EPauseLine::Detail)
				{
					Now.Detail = static_cast<EGroundDetail>((static_cast<int32>(Now.Detail) + (bUp ? 1 : DetailCount - 1)) % DetailCount);
				}
				else
				{
					int32& Volume = Line == EPauseLine::Music ? Now.MusicVolume : Now.EffectVolume;
					Volume = std::clamp(Volume + (bUp ? VolumeStep : -VolumeStep), 0, FSoundOptions::MostVolume);
				}
			}

		private:
			FValues Now{140, 180, false, EGroundDetail::High};
			bool bOfPort;
		};

		/** So many stages, won with a second less left each time. */
		FBonusSums SomeSums(int32 Stages, int32 Gems)
		{
			FBonusSums Sums{Stages, Gems, 0};
			for (int32 Stage = 0; Stage < Stages; ++Stage)
			{
				Sums.Seconds += 100 - Stage;
			}
			return Sums;
		}
	}

	FMenuArt ArtOf(const FMenuArt& Art, const FMenuCase& Case)
	{
		FMenuArt Lesser = Art;
		for (std::size_t Index = 0; Index < Lesser.Episodes.size(); ++Index)
		{
			Lesser.Episodes[Index].bIsThere = (Case.Missing >> Index & 1) == 0;
		}
		return Lesser;
	}

	FMenuCaseRun::FMenuCaseRun(const FGameFolder& InFolder, const FMenuArt& Art, const FMenuCase& InCase, int32 Margin)
		: Folder(InFolder), Case(InCase), Scores(SomeScores()), Menus(Art, *this, InCase.Seed, Margin, InCase.bChristmas)
	{
		ReadScript();
		if (Case.Name != "shell")
		{
			Script.Begin(ShowMainMenu(Menus));
			while (Script.Step())
			{
			}
			Started.clear();
		}
		Script.Begin(Run());
	}

	void FMenuCaseRun::ReadScript()
	{
		std::string_view Left = Case.Script;
		while (!Left.empty())
		{
			const std::size_t End = std::min(Left.find(' '), Left.size());
			const std::string_view Part = Left.substr(0, End);
			Left.remove_prefix(std::min(End + 1, Left.size()));
			const std::size_t Colon = Part.find(':');
			int32 At = 0;
			std::from_chars(Part.data(), Part.data() + Colon, At);
			std::string_view Name = Part.substr(Colon + 1);
			FMove& Move = Moves[At];
			if (Name.starts_with('\''))
			{
				for (const char Letter : Name.substr(1))
				{
					Move.Down |= Letter == '!' ? MenuKey::Enter : Letter == '?' ? MenuKey::Escape : 0;
					Move.Typed += Letter == '_' ? " " : Letter == '<' ? "\b" : Letter == '!' || Letter == '?' ? "" : std::string(1, Letter);
				}
			}
			else if (Name.starts_with('-'))
			{
				Move.Up |= KeyOf(Name.substr(1));
			}
			else
			{
				Move.Down |= KeyOf(Name);
			}
		}
	}

	bool FMenuCaseRun::Step()
	{
		Started.clear();
		FMenuInput Input;
		if (const auto Move = Moves.find(StepsDone); Move != Moves.end())
		{
			Input.Pressed = Move->second.Down;
			Input.Typed = Move->second.Typed;
			Held = (Held | Move->second.Down) & ~Move->second.Up;
		}
		Input.Held = Held;
		Menus.Keys.Step(Input);
		++StepsDone;
		return Script.Step() && StepsDone < Case.Steps;
	}

	std::span<const uint8> FMenuCaseRun::Pixels() const { return IsInPlay() ? Window.Page.Pixels() : Menus.Screen.Pixels(); }
	FColourSet FMenuCaseRun::Colours() const { return IsInPlay() ? FColourSet{} : Menus.Screen.Colours(); }

	void FMenuCaseRun::StartSound(EMenuSound Sound) { Started.push_back(static_cast<int32>(Sound)); }
	void FMenuCaseRun::StartLevelSound(uint8 Sound) { Started.push_back(Sound); }
	FHighScores FMenuCaseRun::HighScores() { return Scores; }

	void FMenuCaseRun::SetHighScores(const FHighScores& InScores) { Scores = InScores; }
	bool FMenuCaseRun::SaveHighScores() { return true; }

	std::optional<FSavedName> FMenuCaseRun::SavedGame(int32 Slot)
	{
		return Slot == 0 ? std::optional(FSavedName{"0123456789ABCDEF"})
			: Slot == 2 ? std::optional(FSavedName{"A GAME"})
						: std::nullopt;
	}

	TScript<> FMenuCaseRun::Run()
	{
		if (Case.Name == "shell")
		{
			co_await RunShell();
		}
		else if (Case.Name == "scores")
		{
			co_await ShowHighScores(Menus, Case.First, Case.Second);
			const std::string& Name = Scores.Best[static_cast<std::size_t>(Case.First)].Name;
			Decided = {Scores.Best[static_cast<std::size_t>(Case.First)].Score};
			Decided.insert(Decided.end(), Name.begin(), Name.end());
		}
		else if (Case.Name == "message")
		{
			co_await ShowMessage(Menus, "attention", "THE FIRST LINE", Case.First != 0 ? "AND A SECOND, LONGER ONE" : "");
		}
		else if (Case.Name == "question")
		{
			const std::optional<bool> Answer = co_await AskYesNo(Menus, "do you mean it?");
			Decided = {Answer ? static_cast<int32>(*Answer) : -1};
		}
		else if (Case.Name == "load")
		{
			const std::optional<FSavedChoice> Choice = co_await ChooseSavedGame(Menus);
			Decided = {Choice ? Choice->Slot : -1};
		}
		else if (Case.Name == "pause in play" || Case.Name == "longer pause in play")
		{
			FSomeOptions Options(Case.Name != "pause in play");
			const EPauseLine Line = co_await RunPauseMenu(Menus, Window, Case.First, Options);
			const IPauseOptions::FValues Values = Options.Values();
			Decided = {static_cast<int32>(Line), Values.MusicVolume, Values.EffectVolume, Values.bSlowMotion, static_cast<int32>(Values.Detail)};
		}
		else if (Case.Name == "greetings in play")
		{
			co_await ShowGreetings(Menus, Window);
		}
		else if (Case.Name == "sums")
		{
			co_await ShowBonusSums(Menus, SomeSums(Case.First, Case.Second));
		}
		else if (IsInPlay())
		{
			const std::optional<FChosenSlot> Chosen = Case.Name.starts_with("save") ? co_await ChooseSlotToSave(Menus, Window, Case.First)
																					: co_await ChooseSlotToLoad(Menus, Window);
			Decided = {Chosen ? Chosen->Slot : -1};
		}
		else if (Case.Name == "loading")
		{
			// A world, a level or bonus stage, and what kind of level it is.
			const auto Kind = static_cast<FComingLevel::EKind>(Case.Second);
			const FPlanet Planet = PlanetOf(Kind == FComingLevel::EKind::Next ? Case.First / 100 : 0);
			co_await ShowLoading(Menus, Planet.Name, {Kind, Case.First / 100, Case.First % 100, Case.First % 100});
		}
		else if (Case.Name == "approach")
		{
			const FPlanet Planet = PlanetOf(Case.First);
			co_await ApproachPlanet(Menus, Planet);
		}
		else
		{
			std::abort();
		}
	}

	FPlanet FMenuCaseRun::PlanetOf(int32 World) const
	{
		const TResult<std::vector<uint8>> File = Folder.Read(PlanetFile(World));
		if (!File)
		{
			std::abort();
		}
		TResult<FPlanet> Planet = ReadPlanet(File.Value());
		if (!Planet)
		{
			std::abort();
		}
		return std::move(Planet.Value());
	}

	TScript<> FMenuCaseRun::RunShell()
	{
		Decided = {0, 0, 0, 0, 0};
		co_await ShowMainMenu(Menus);
		while (true)
		{
			const EMenuAnswer Answer = co_await RunMainMenu(Menus);
			const auto Item = static_cast<EMainMenuItem>(Menus.Item);
			Decided[0] = Menus.Item;
			if (Answer == EMenuAnswer::LeftAlone)
			{
				co_await Menus.Screen.FadeOut(15);
				co_return;
			}
			if (Answer == EMenuAnswer::Cancelled || (Answer == EMenuAnswer::Chosen && Item == EMainMenuItem::Exit))
			{
				co_await Menus.Screen.FadeOut(31);
				co_return;
			}
			if (Answer == EMenuAnswer::Chosen && Item == EMainMenuItem::NewGame)
			{
				const std::optional<FGameChoice> Choice = co_await ChooseGame(Menus);
				if (Choice && !Choice->bShowsEnding)
				{
					Decided = {Menus.Item, static_cast<int32>(Choice->Difficulty), Choice->IsBonusOnly() ? 999 : Choice->Episode};
					if (!Choice->IsBonusOnly())
					{
						Decided.insert(Decided.end(), {Choice->World, Choice->BonusStage});
					}
					co_return;
				}
				if (Choice)
				{
					continue;
				}
			}
			if (Answer == EMenuAnswer::Chosen && (Item == EMainMenuItem::Instructions || Item == EMainMenuItem::OrderInfo))
			{
				Menus.bIsMenuDrawn = false;
				Menus.bAreColoursSet = false;
			}
			if (!Menus.bIsMenuDrawn)
			{
				co_await ShowMainMenu(Menus);
			}
		}
	}
}
