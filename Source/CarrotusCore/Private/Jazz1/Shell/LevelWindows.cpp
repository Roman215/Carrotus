#include "ComingLevel.h"
#include "Jazz1/Menus/PauseMenu.h"
#include "Jazz1/Menus/SlotWindow.h"
#include "Jazz1/Play/Cheats.h"
#include "MomentPicture.h"
#include "Scripts.h"

#include <algorithm>
#include <array>

namespace Carrotus::Jazz1
{
	namespace
	{
		/** What a player types in a pause: nothing counts before Backspace, and then every key as a letter. */
		class FTypedWord
		{
		public:
			/** False where a key ends the pause. */
			bool Take(std::string_view Key)
			{
				constexpr std::string_view Begins = "BackSpace";
				constexpr std::array<std::string_view, 3> Ends{"Escape", "Enter", "SpaceBar"};
				constexpr std::size_t MostLetters = 10;
				constexpr char NoLetter = '?';

				if (!bBegun)
				{
					bBegun = Key == Begins;
					return bBegun;
				}
				if (std::ranges::find(Ends, Key) != Ends.end() || FamilyOfKey(Key) == EInputFamily::Gamepad)
				{
					return false;
				}
				Letters += Key.size() == 1 ? Key[0] : NoLetter;
				return Letters.size() <= MostLetters;
			}

			const std::string& Word() const { return Letters; }

		private:
			bool bBegun = false;
			std::string Letters;
		};

		TScript<std::optional<ECheat>> WaitForWord(FShellParts& Shell)
		{
			FTypedWord Typed;
			while (true)
			{
				co_await FNextStep{};
				for (const std::string& Key : Shell.Input.KeysPressed())
				{
					const bool bGoesOn = Typed.Take(Key);
					if (const std::optional<ECheat> Cheat = FindCheat(Shell.Tables, Typed.Word()); Cheat || !bGoesOn)
					{
						co_return Cheat;
					}
				}
			}
		}

		TScript<> ObeyCheat(FShellParts& Shell, ECheat Cheat)
		{
			FLevelInPlay& Level = *Shell.Level;
			Shell.Game.bCheated = true;
			Shell.bIsOver = Cheat == ECheat::Leave;
			if (Cheat == ECheat::Greetings)
			{
				co_await ShowGreetings(Shell.Menus, Level.Window);
			}
			Level.Output.SoundCount = 0;
			ApplyCheat(Level.World, Shell.Play, Cheat, Level.Output);
			StartSounds(Shell, Level.Output);
		}

		/** All there is to the moment between two steps, for a level that stands still behind nothing yet. */
		std::shared_ptr<const FSavedMoment> TakeMoment(FShellParts& Shell)
		{
			FLevelInPlay& Level = *Shell.Level;
			Level.Picture.Uncover();
			auto Moment = std::make_shared<FSavedMoment>();
			Moment->Picture = TakeMomentPicture(Level.Picture, Level.World, Shell.Play.Player);
			for (int32 Player = 0; Player < Shell.Play.PlayerCount; ++Player)
			{
				Moment->Belongings.push_back(FBelongings::Of(Shell.Play.Of(Player).Player));
			}
			Moment->AwakeWidth = Level.World.AwakeWidth;
			Moment->AwakeRows = Level.World.AwakeHeight + Level.World.AwakeBelow;
			Moment->Play = std::make_shared<FPlayState>(Shell.Play);
			Moment->Annex = Level.Annex != nullptr ? Level.Annex->Keep() : std::vector<uint8>();
			return Moment;
		}

		TScript<> Tell(FShellParts& Shell, std::string Title, std::string First, std::string Second)
		{
			constexpr FMenuBox Box{0x14, 0x32, 0xc8, 0x72};
			constexpr int32 TextX = 0x1e;
			constexpr int32 FirstRow = 0x4e;
			constexpr int32 RowHeight = 12;

			FPlayWindow& Window = Shell.Level->Window;
			const FFont& Font = Shell.Menus.Art.Font;
			co_await OpenPlayWindow(Shell.Menus, Window, Box);
			WriteInPlayWindow(Window, Font, Title, TextX, Box.Top + 1, EPlayInk::Plain);
			WriteInPlayWindow(Window, Font, First, TextX, FirstRow, EPlayInk::Typed);
			WriteInPlayWindow(Window, Font, Second, TextX, FirstRow + RowHeight, EPlayInk::Typed);
			co_await ClosePlayWindowAtAnyKey(Shell.Menus, Window);
		}
	}

	TScript<bool> LoadInPlay(FShellParts& Shell)
	{
		Shell.Menus.Keys.Forget();
		const std::optional<FChosenSlot> Chosen = co_await ChooseSlotToLoad(Shell.Menus, Shell.Level->Window);
		const std::optional<FSavedGame> Saved = Chosen ? Shell.Files.Load(Chosen->Slot) : std::nullopt;
		FGameCourse Coming = Shell.Game;
		const bool bIsThere = Saved && FindPlace(Shell, *Saved, Coming);
		if (bIsThere)
		{
			const std::string EpisodeNow = Shell.Game.Own != nullptr ? Shell.Game.Own->Key : std::string();
			Shell.Files.Slots.Remember(Chosen->Slot);
			Shell.bLoadsAtOnce = Shell.Rules().bInstantLoads && Coming.World == Shell.Game.World && Saved->Place.Episode == EpisodeNow;
			co_await TakeSavedGame(Shell, *Saved, std::move(Coming));
		}
		else if (Saved)
		{
			co_await Tell(Shell, "not there", "THIS EPISODE", "IS MISSING");
		}
		Shell.ForgetPlayKeys();
		co_return bIsThere;
	}

	TScript<> SaveInPlay(FShellParts& Shell)
	{
		Shell.Menus.Keys.Forget();
		const std::shared_ptr<const FSavedMoment> Moment = TakeMoment(Shell);
		const std::optional<FChosenSlot> Chosen = co_await ChooseSlotToSave(Shell.Menus, Shell.Level->Window, Shell.Play.Camera.X, Shell.Rules().bWholeSaves ? Moment->Picture : nullptr);
		if (Chosen)
		{
			const FGameCourse& Game = Shell.Game;
			const FLevel& Level = Shell.Level->World.Level;
			const auto Short = [](int32 Value) { return static_cast<int16>(Value); };
			const bool bIsSaved = Shell.Files.Save(Chosen->Slot,
				{Chosen->Name, Short(Game.World), Short(Game.Level), Shell.Play.Difficulty, Short(Game.Episode), Shell.Play.Worlds,
					Short(Game.BonusStage), Game.bCheated, Level.StartColumn, Level.StartY, Game.Party, Moment, Chosen->bNameIsMadeUp, KeepPlace(Game)});
			if (bIsSaved)
			{
				Shell.Files.Slots.Remember(Chosen->Slot);
			}
			else
			{
				// The original keeps quiet about it, and the player would only find out when the game is gone.
				co_await Tell(Shell, "not saved", "THE FILE CANNOT", "BE WRITTEN");
			}
		}
		Shell.ForgetPlayKeys();
	}

	TScript<> TakeSavedGame(FShellParts& Shell, FSavedGame Saved, FGameCourse Coming)
	{
		FGameCourse& Game = Shell.Game;
		Game = std::move(Coming);
		Game.Episode = Saved.Episode;
		Game.BonusStage = Saved.BonusStage;
		Game.bCheated = Saved.bCheated;
		Shell.Play.Difficulty = Saved.Difficulty;
		Shell.Play.Worlds = Saved.Worlds;
		ResetPlayers(Shell.Play);
		Shell.Moment = Shell.Rules().bWholeSaves ? Saved.Moment : nullptr;
		if (Shell.Moment != nullptr && KeepPlace(Game).Sum != Saved.Place.Sum)
		{
			// The level has been changed since, and begins anew with what the players had.
			auto Belongings = std::make_shared<FSavedMoment>(*Shell.Moment);
			Belongings->Play = nullptr;
			Shell.Moment = std::move(Belongings);
		}
		co_await Shell.TakeParty(Saved.Party);
		Shell.TakeControls();
	}

	void TurnVolumes(FShellParts& Shell, FLevelKeys& Keys)
	{
		struct FVolumeKey
		{
			std::string_view Name;
			bool bMusic;
			bool bLouder;
		};
		constexpr std::array<FVolumeKey, 4> VolumeKeys{
			{{"Hyphen", true, false}, {"Equals", true, true}, {"LeftBracket", false, false}, {"RightBracket", false, true}}};

		bool bTurns = false;
		for (const auto& [Name, bMusic, bLouder] : VolumeKeys)
		{
			if (Shell.Input.IsFreeHeld(Name))
			{
				bMusic ? Shell.Sound.TurnMusic(bLouder) : Shell.Sound.TurnEffects(bLouder);
				bTurns = true;
			}
		}
		if (Keys.Take(ELevelKey::Music))
		{
			Shell.Sound.ToggleSong();
		}
		if (!bTurns)
		{
			Shell.KeepVolumes();
		}
	}

	TScript<> PauseLevel(FShellParts& Shell)
	{
		const bool bMusicGoesOn = Shell.Rules().bMusicGoesOn;
		bMusicGoesOn ? Shell.Sound.Hold(true) : Shell.Sound.Silence();
		const std::optional<ECheat> Cheat = co_await WaitForWord(Shell);
		if (Cheat)
		{
			co_await ObeyCheat(Shell, *Cheat);
		}
		bMusicGoesOn ? Shell.Sound.Hold(false) : Shell.Sound.StartSong();
		Shell.ForgetPlayKeys();
	}
}
