#include "Guests/BonusGuest.h"
#include "Scripts.h"
#include "Shell/PartyInput.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		/** For one of the players, or the recording that plays instead. */
		TScript<> ReadStage(FShellParts& Shell, int32 Stage, std::vector<uint8> Demo, std::optional<int32> Player = {})
		{
			TResult<FBonusWorld> Loaded = LoadBonusWorld(Shell.Folder, Stage);
			if (!Loaded)
			{
				co_await Shell.Fail(Loaded.Error());
			}
			const FParty& Party = Shell.Game.Party;
			const std::shared_ptr<const FHeroLook> Hero = Player ? Shell.HeroFor(Party, *Player) : nullptr;
			if (Hero != nullptr)
			{
				ShowInBonusStage(*Hero, Loaded.Value());
			}
			else if (const Mods::FCharacter* const Own = Player ? Shell.OwnOf(Party, *Player) : nullptr)
			{
				ShowInBonusStage(*Own, Shell.Folder, Loaded.Value());
			}
			else if (Player)
			{
				ShowInBonusStage(Party.Of(*Player), Loaded.Value());
			}
			Loaded.Value().Demo = std::move(Demo);
			Shell.Bonus = std::make_unique<FBonusInPlay>(std::move(Loaded.Value()), Shell.Tables.BonusWords);
			TResult<FSoundSet> Sounds = LoadSounds(Shell.Folder, Shell.Bonus->World.Map, Shell.Game.Episode, Shell.Rules().bWholeEffects);
			TResult<FSong> Song = LoadSong(Shell.Folder, Shell.Bonus->World.Map.Music);
			Shell.Bonus->Song = Song ? std::make_shared<FSong>(std::move(Song.Value())) : nullptr;
			FSoundSet Heard = Sounds ? std::move(Sounds.Value()) : FSoundSet{};
			if (Hero != nullptr)
			{
				Heard.OfPlayers.front() = SoundsOf(Shell, *Hero, Shell.Bonus->World.Map.SoundNames, Shell.Bonus->World.Map.SoundRates);
			}
			Shell.Bonus->Sounds = std::make_shared<FSoundSet>(std::move(Heard));
		}

		EFloorDetail FloorOf(EGroundDetail Detail)
		{
			return Detail == EGroundDetail::High ? EFloorDetail::Ones : Detail == EGroundDetail::Medium ? EFloorDetail::Twos : EFloorDetail::Fours;
		}

		void BeginStage(FShellParts& Shell)
		{
			FBonusInPlay& Bonus = *Shell.Bonus;
			StartBonus(Bonus.World, Shell.Play.Difficulty, Bonus.State, Bonus.Output);
			Bonus.Detail = FloorOf(Shell.Host.Settings().GroundDetail);
			Bonus.Picture.SetFloorDetail(Bonus.Detail);
			Bonus.Picture.SetWholeGround(Shell.Rules().bWholeGround);
			Bonus.Picture.SetWidth(Shell.Width);
			Bonus.Picture.SetFine(Shell.Host.Settings().Display.Art == EPictureArt::Smooth);
			++Shell.SheetsMade;
			Bonus.Picture.Begin(Bonus.State, Bonus.Output);
			Shell.Shown = EShown::BonusStage;
			Shell.bSlowMotion = Shell.bSlowMotion && Shell.Rules().bSlowMotionStays;
			if (Bonus.Guest != nullptr)
			{
				Bonus.Guest->EnterStage();
			}
			Shell.Sound.SetGuests({Bonus.Guest});
			Shell.TakeSounds(Bonus.Sounds);
			Shell.Sound.SetSong(Bonus.Song);
			Shell.Sound.StartSong();
			Shell.Sound.SetPace(EMusicPace::Normal);
		}

		/** A guest leaps with a sound of their own. */
		void StartSound(FShellParts& Shell, uint8 Sound)
		{
			constexpr std::string_view LeapOfJazz = "JUMPA11";
			const FBonusInPlay& Bonus = *Shell.Bonus;
			const bool bLeaps = Sound != 0 && Sound <= SoundCount && Bonus.World.Map.SoundNames[Sound - std::size_t{1}] == LeapOfJazz;
			if (!bLeaps || Bonus.Guest == nullptr || !Bonus.Guest->LeapInStage())
			{
				Shell.Sound.StartEffect(FSoundStart{Sound});
			}
		}

		void StepStage(FShellParts& Shell, const FBonusInput& Input)
		{
			constexpr FSoundBoard::FFade MusicFade{4, 0};

			FBonusInPlay& Bonus = *Shell.Bonus;
			const EBonusHalt Before = Bonus.State.Halt;
			StepBonus(Bonus.World, Bonus.State, Input, Bonus.Output);
			Shell.SheetsMade += Bonus.Picture.SetWidth(Shell.Width) ? 1 : 0;
			Bonus.Picture.Step(Bonus.State, Bonus.Output);
			for (int32 Index = 0; Index < Bonus.Output.SoundCount; ++Index)
			{
				StartSound(Shell, Bonus.Output.Sounds[static_cast<std::size_t>(Index)]);
			}
			if (Bonus.State.Leaving != 0)
			{
				Shell.Sound.FadeOut(MusicFade);
			}
			const EBonusHalt Now = Bonus.State.Halt;
			const bool bMusicGoesOn = Shell.Rules().bMusicGoesOn;
			if (Before == EBonusHalt::None && Now == EBonusHalt::PauseComes)
			{
				bMusicGoesOn ? Shell.Sound.Hold(true) : Shell.Sound.Silence();
			}
			else if (Before == EBonusHalt::Paused && Now != EBonusHalt::Paused)
			{
				bMusicGoesOn ? Shell.Sound.Hold(false) : Shell.Sound.StartSong();
			}
		}

		/** The next one, and after the coarsest the finest. */
		void ChangeDetail(FBonusInPlay& Bonus)
		{
			Bonus.Detail = Bonus.Detail == EFloorDetail::Ones ? EFloorDetail::Twos
				: Bonus.Detail == EFloorDetail::Twos          ? EFloorDetail::Fours
															  : EFloorDetail::Ones;
			Bonus.Picture.SetFloorDetail(Bonus.Detail);
		}

		void EndStage(FShellParts& Shell)
		{
			constexpr FSoundBoard::FFade LastMusicFade{8, 0};
			Shell.Sound.FadeAway(LastMusicFade);
			Shell.Sound.SetGuests({});
		}

		/** Plays the stage that was read until it is over. */
		TScript<> RunStage(FShellParts& Shell, int32 Player)
		{
			BeginStage(Shell);
			FBonusState& State = Shell.Bonus->State;
			FLevelKeys Keys;
			co_await FNextStep{};
			while (true)
			{
				Keys.Step(Shell.Input, HasLostControls(Shell.Input, Shell.ControlsOfParty));
				const bool bIsHalted = State.Halt != EBonusHalt::None;
				if (!bIsHalted && State.Arriving == 0 && State.Leaving <= FBonusState::LastStep)
				{
					TurnVolumes(Shell, Keys);
					if (Keys.Take(ELevelKey::Detail))
					{
						ChangeDetail(*Shell.Bonus);
					}
					Shell.bSlowMotion = Shell.bSlowMotion != Keys.Take(ELevelKey::SlowMotion);
				}
				FBonusInput Input;
				Input.Keys = static_cast<uint16>(Shell.KeysOf(Player));
				Input.bPauses = Keys.IsWaiting(ELevelKey::Pause);
				Input.bGivesUp = Keys.IsWaiting(ELevelKey::Menu);
				Input.bAnyKey = !Shell.Input.KeysPressed().empty();
				Input.bYes = (Shell.Input.ForScenes().Pressed & (SceneKey::Y | SceneKey::Z)) != 0;
				StepStage(Shell, Input);
				if (bIsHalted || State.Halt != EBonusHalt::None)
				{
					Keys.Forget();
				}
				if (IsBonusOver(State))
				{
					break;
				}
				co_await FNextStep{};
			}
			EndStage(Shell);
			Shell.KeepVolumes();
		}
	}

	TScript<> PlayBonusStage(FShellParts& Shell, int32 Stage, int32 Player)
	{
		Shell.ShowMenus();
		co_await ShowLoading(Shell.Menus, {}, {FComingLevel::EKind::Bonus, 0, 0, Stage});
		co_await FNextStep{};
		co_await ReadStage(Shell, Stage, {}, Player);
		Shell.Bonus->Guest = Shell.Guests[static_cast<std::size_t>(Player)];
		while (Shell.Sound.IsFadingAway())
		{
			co_await FNextStep{};
		}
		co_await RunStage(Shell, Player);
	}

	TScript<> PlayRecordedStage(FShellParts& Shell, FRecording Recording)
	{
		co_await ReadStage(Shell, Recording.BonusStage, std::move(Recording.Keys));
		BeginStage(Shell);
		do
		{
			co_await FNextStep{};
			StepStage(Shell, {});
		} while (!IsBonusOver(Shell.Bonus->State) && Shell.Input.KeysPressed().empty());
		EndStage(Shell);
	}
}
