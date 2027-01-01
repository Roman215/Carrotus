#include "ShellParts.h"

#include "ComingLevel.h"
#include "Episodes/EpisodeWays.h"
#include "Jazz1/Formats/Planet.h"
#include "Jazz1/Menus/MenuColours.h"
#include "Shell/PartyControls.h"
#include "Shell/PartyInput.h"
#include "Shell/SettingTurns.h"

#include <algorithm>
#include <iterator>
#include <ranges>
#include <utility>

namespace Carrotus::Jazz1
{
	namespace
	{
		/** With no panel below it a level has all of the area. */
		constexpr FScreenShape WholeShape{PictureWidth, PictureHeight, MostViewWidth, PictureHeight};
		/** A level seen from as far away as the second game's are. */
		constexpr FScreenShape FarShape{640, 480, MostFarWidth, MostFarHeight * 2 / 3};
		/** One of several views on the screen: little more than the original's, and all of the place it has. */
		constexpr FScreenShape SharedShape{PictureWidth, PictureHeight, MostViewWidth, PictureHeight * 6 / 5};

		/** Its part of a picture that several views share. */
		FScreenShape PartOf(FScreenShape Whole, const FViewGrid& Grid)
		{
			Whole.Width /= Grid.Across;
			Whole.MostWidth /= Grid.Across;
			Whole.Height /= Grid.Down;
			Whole.FreeHeight /= Grid.Down;
			return Whole;
		}

		bool IsChristmasToday(const IShellHost& Host)
		{
			const FDay Today = Host.Today();
			return IsChristmas(Today.Month, Today.Day);
		}
	}

	void FLevelInPlay::CoverPicture()
	{
		if (HasWindow())
		{
			const FMenuBox& Box = Window.Covered;
			const FPicturePutOn& Over = Window.Page.Over;
			Picture.Cover({.Pixels = Window.Page.Pixels(), .Part = {Box.Left, Box.Top, Box.Right - Box.Left + 1, Box.Bottom - Box.Top + 1},
				.Moment = Over.Picture.get(), .MomentX = Over.X, .MomentY = Over.Y});
		}
		else if (Dissolve)
		{
			Picture.Cover(Dissolve->Cover());
		}
		else
		{
			Picture.Uncover();
		}
	}

	FShellParts::FShellParts(EEdition InEdition, FGameFolder InFolder, FProgramTables InTables, FMenuArt InArt, FSoundSet InMenuSounds, IShellHost& InHost)
		: Edition(InEdition), Folder(std::move(InFolder)), Tables(std::move(InTables)), Art(std::move(InArt)), Host(InHost),
		  Cast(Mods::FCast::Find(Host.PlayersFolder(), Host.Settings().ModOptions)), Files(Folder, Host, Art.Words.FirstNames), Sound(Host.Settings().Sound), Menus(Art, *this, Host.Seed(), 0, IsChristmasToday(Host)),
		  MenuSounds(std::make_shared<FSoundSet>(std::move(InMenuSounds)))
	{
		StartGame(Play, EDifficulty::Medium, Tables.BlastAnimation);
		TakeMenuSounds();
	}

	void FShellParts::StartSound(EMenuSound Started) { Sound.StartEffect(static_cast<uint8>(Started)); }
	void FShellParts::StartLevelSound(uint8 Number) { Sound.StartEffect(Number); }
	FHighScores FShellParts::HighScores() { return Files.Scores; }
	void FShellParts::SetHighScores(const FHighScores& Scores) { Files.Scores = Scores; }
	bool FShellParts::SaveHighScores() { return Files.KeepScores(); }
	std::optional<FSavedName> FShellParts::SavedGame(int32 Slot) { return Files.NameOf(Slot); }

	FSlots FShellParts::Slots() const
	{
		const int32 InUse = Files.Slots.InUse();
		// Without the rule a game goes on elsewhere than its picture shows.
		return {FSaveSlots::Count, std::max(InUse, FSlots::Originals), Files.Slots.Latest(), Rules().bWholeSaves && InUse > 0};
	}

	std::string FShellParts::NameForNow() const
	{
		constexpr std::array<std::string_view, 4> Heroes{"JAZZ", "SPAZ", "LORI", "JAZZ"};
		constexpr std::size_t MostOfOwn = 10;
		const auto IsLetter = [](char Letter) { return (Letter >= 'A' && Letter <= 'Z') || (Letter >= '0' && Letter <= '9'); };
		std::string Name;
		if (const Mods::FCharacter* Own = OwnOf(Game.Party, 0); Own != nullptr && Game.Party.Count == 1)
		{
			std::ranges::copy_if(Own->Name | std::views::transform([](char Letter) { return Letter >= 'a' && Letter <= 'z' ? static_cast<char>(Letter - 'a' + 'A') : Letter; }), std::back_inserter(Name), IsLetter);
			Name.resize(std::min(Name.size(), MostOfOwn));
		}
		if (Name.empty())
		{
			Name = Game.Party.Count > 1 ? std::to_string(Game.Party.Count) + 'P' : std::string(Heroes[static_cast<std::size_t>(Game.Party.Of(0))]);
		}
		if (const std::optional<FPlanet> Planet = PlanetOfGame(*this))
		{
			Name += ' ';
			std::ranges::copy_if(Planet->Name, std::back_inserter(Name), IsLetter);
		}
		// The end of an episode is a world of a single level.
		const bool bHasMore = Game.Level > 0 || (Game.Own != nullptr ? Game.Own->LevelAt({Game.World - Episodes::FirstOwnWorld, 1}) != nullptr : Folder.Has(LevelFile(Game.World, 1)));
		return bHasMore ? Name + ' ' + std::to_string(Game.Level + 1) : Name;
	}

	std::shared_ptr<const FColouredPicture> FShellParts::PictureOfSaved(int32 Slot)
	{
		const std::optional<FSavedGame> Saved = Files.Load(Slot);
		return Saved && Saved->Moment != nullptr ? Saved->Moment->Picture : nullptr;
	}

	void FShellParts::ShowMenus()
	{
		Shown = EShown::Menus;
		Menus.bIsMenuDrawn = false;
		Menus.bAreColoursSet = false;
		Menus.Keys.Forget();
	}

	void FShellParts::ShowWindows()
	{
		ShowMenus();
		Menus.Screen.bIsMainMenu = false;
		SetMainMenuColours(Menus);
		Menus.Screen.Work.Clear();
		TakeMenuSounds();
	}

	void FShellParts::StartMenuMusic()
	{
		if (bMusicPlays)
		{
			return;
		}
		if (MenuSong == nullptr)
		{
			if (TResult<FSong> Song = LoadSong(Folder, Art.Words.MusicFile))
			{
				MenuSong = std::make_shared<FSong>(std::move(Song.Value()));
			}
		}
		Sound.SetSong(MenuSong);
		Sound.StartSong();
		bMusicPlays = true;
	}

	void FShellParts::StartSong(std::string_view Name)
	{
		TResult<FSong> Song = LoadSong(Folder, Name);
		Sound.SetSong(Song ? std::make_shared<FSong>(std::move(Song.Value())) : nullptr);
		Sound.StartSong();
		bMusicPlays = true;
	}

	void FShellParts::EndMusic()
	{
		if (std::exchange(bMusicPlays, false))
		{
			Sound.FadeAway(FSoundBoard::MenuFade);
		}
	}

	void FShellParts::TakeSounds(std::shared_ptr<const FSoundSet> Sounds)
	{
		LevelSounds = std::move(Sounds);
		Sound.SetSounds(LevelSounds);
	}

	void FShellParts::TakeMenuSounds()
	{
		if (LevelSounds == nullptr)
		{
			Sound.SetSounds(MenuSounds);
			return;
		}
		FSoundSet Both = *LevelSounds;
		for (const EMenuSound Own : {EMenuSound::Move, EMenuSound::Choose})
		{
			const std::size_t Index = static_cast<std::size_t>(Own) - 1;
			Both.Waves[Index] = MenuSounds->Waves[Index];
		}
		Sound.SetSounds(std::make_shared<FSoundSet>(std::move(Both)));
	}

	void FLevelInPlay::ChangeGuest(FPlayState& Play, int32 Player, std::shared_ptr<IGuest> NewGuest)
	{
		std::shared_ptr<IGuest>& Guest = Guests[static_cast<std::size_t>(Player)];
		Guest = std::move(NewGuest);
		Picture.SetGuest(Play, Guest.get(), Player);
	}

	void FLevelInPlay::ChangeHero(FPlayState& Play, int32 Player, std::shared_ptr<const FHeroLook> NewHero)
	{
		// The picture has to do with the one before until it knows the new one.
		std::swap(Heroes[static_cast<std::size_t>(Player)], NewHero);
		Picture.SetHero(Play, Heroes[static_cast<std::size_t>(Player)].get(), Player);
	}

	void FLevelInPlay::EnterGuests()
	{
		for (const std::shared_ptr<IGuest>& Guest : Guests)
		{
			if (Guest != nullptr)
			{
				Guest->EnterLevel(World);
			}
		}
		if (Annex != nullptr)
		{
			Annex->SetGuests(InPlay());
		}
	}

	void FLevelInPlay::TakeAnnex(FPlayState& Play, std::shared_ptr<IAnnex> NewAnnex)
	{
		Annex = std::move(NewAnnex);
		Picture.SetAnnex(Play, Annex.get());
	}

	void FLevelInPlay::EnterAnnex(const FPlayState& Play, const FSavedMoment* Moment)
	{
		if (Annex == nullptr)
		{
			return;
		}
		Annex->EnterLevel(World, Play, InPlay());
		if (Moment != nullptr)
		{
			Annex->GoOn(Moment->Annex);
		}
	}

	std::array<IGuest*, FParty::Most> FLevelInPlay::InPlay() const
	{
		std::array<IGuest*, FParty::Most> All{};
		std::ranges::transform(Guests, All.begin(), [](const std::shared_ptr<IGuest>& Guest) { return Guest.get(); });
		return All;
	}

	void FLevelInPlay::ChangeHud(FPlayState& Play, int32 Player, std::shared_ptr<IPlayHud> NewHud)
	{
		std::shared_ptr<IPlayHud>& Hud = Huds[static_cast<std::size_t>(Player)];
		Hud = std::move(NewHud);
		Picture.SetHud(Play, Hud.get(), Player);
	}

	void FLevelInPlay::Step(FPlayState& Play, const FPlayInput& Input)
	{
		StepPlay(World, Play, Input, Output, InPlay(), Annex.get());
		Picture.Step(Play, Output);
		bMoved = true;
	}

	void FShellParts::KeepVolumes()
	{
		if (Host.Settings().Sound != Sound.Options())
		{
			FPlayerSettings Settings = Host.Settings();
			Settings.Sound = Sound.Options();
			Host.ChangeSettings(Settings);
		}
	}

	void FShellParts::ForgetPlayKeys()
	{
		for (int32 Player = 0; Player < Play.PlayerCount; ++Player)
		{
			Play.Of(Player).HeldKeys = KeysOf(Player);
			Play.Of(Player).KeysDown = 0;
		}
	}

	void FShellParts::TakeControls()
	{
		ControlsOfParty = ControlsOf(Host.Settings().SecondGame, Host, Game.Party.Count);
	}

	uint32 FShellParts::KeysOf(int32 Player) const
	{
		return KeysOfPlay(HeldBy(Input, Host.Settings().SecondGame.SecondKeyboard, ControlsOfParty, static_cast<std::size_t>(Player)));
	}

	FPlayInput FShellParts::InputOfPlay(bool bPauses) const
	{
		FPlayInput Now{KeysOf(0), bPauses};
		for (int32 Player = 1; Player < Game.Party.Count; ++Player)
		{
			Now.KeysOfOthers[static_cast<std::size_t>(Player - 1)] = KeysOf(Player);
		}
		return Now;
	}

	void FShellParts::FitToArea()
	{
		const FDisplayOptions& Display = Host.Settings().Display;
		const FScreenFit Fit = FitScreen(FirstGameShape, Area.Width, Area.Height, Display.ViewWidth, Display.Pixels);
		Scale = Fit.Scale;
		Width = Fit.Width;
		if (Shown == EShown::Level)
		{
			FitLevel();
		}
	}

	void FShellParts::FitLevel()
	{
		const FDisplayOptions& Display = Host.Settings().Display;
		// What a recording shows was awake in the original's view.
		const bool bFar = Display.FirstCamera == ELike::SecondGame && Level->World.Demo.empty();
		const bool bIsShared = Level->PlayerCount > 1;
		const bool bHasPanel = Level->HasPanel();
		const FViewGrid Grid = FViewGrid::For(Level->PlayerCount, Area.Width, Area.Height);
		const FScreenShape& Near = bIsShared ? SharedShape : bHasPanel ? FirstGameShape : WholeShape;
		const FScreenShape Shape = bFar ? PartOf(FarShape, Grid) : Near;
		const FScreenShape& HudShape = bFar ? FirstGameShape : Near;
		const FPartyFit Fit = bIsShared ? FitParty(FirstGameShape, Shape, HudShape, Area, Grid, Display.ViewWidth, Display.Pixels)
										: FPartyFit::Alone(FitPlay(FirstGameShape, Shape, HudShape, Area, Display.ViewWidth, Display.Pixels));
		const auto ScaleOf = [&](const FScreenShape& Of, const FViewGrid& In) { return FitScreen(Of, Area.Width / In.Across, Area.Height / In.Down, Display.ViewWidth, Display.Pixels).Scale; };
		Level->Picture.SetFit(Fit, ScaleOf(SecondGameShape, Grid), ScaleOf(FirstGameShape, {}));
		Level->Picture.SeeThroughPassages(Rules().bSeeThroughPassages);
		Level->Picture.ShowWhatIsLeft(Play, Level->World.Demo.empty() ? Rules().Guides() : FGuideWishes{});
		const FPlayFit& View = Fit.View;
		const int32 Rows = RowsOfLevel(View, bHasPanel);
		const bool bGoesOnBeside = View.Seen.Width > PictureWidth * View.Hud.X;
		ChangeView(Level->World, Play, View.Level.Width, Rows, IsAllAwake(), bGoesOnBeside ? View.Level.Height - Rows : 0);
		const bool bIsPlayed = Level->World.Demo.empty();
		Level->World.Endless = bIsPlayed ? Host.Settings().Styles.EndlessInFirstGame : FArmSet{};
		Level->World.AutoFire = bIsPlayed ? Rules().AutoFire : EAutoFire::Off;
		Level->World.bEndlessTime = bIsPlayed && Rules().bEndlessLevelTime;
		Level->World.bDropsThrough = bIsPlayed && Rules().bDropsThrough;
		Level->World.bKeepsProgress = bIsPlayed && Rules().bKeepsProgress;
	}

	std::optional<FInstalledEdition> FShellParts::SecondGame() const
	{
		std::optional<FInstalledEdition> Found = Host.Installed(EEdition::Jazz2);
		return Found ? Found : Host.Installed(EEdition::ChristmasChronicles);
	}

	Guests::FGuestGames& FShellParts::GamesOfGuests(const FInstalledEdition& Second)
	{
		return BothGames ? *BothGames : BothGames.emplace(Second, Host.Installed(EEdition::Jazz1));
	}

	const Mods::FCharacter* FShellParts::OwnOf(const FParty& Party, int32 Player) const
	{
		const Mods::FCharacter* const Own = Cast.Get(Cast.NumberOf(Party.Own[static_cast<std::size_t>(Player)]));
		// One who has come to play like another hero since a game was saved is only that hero in it.
		return Own != nullptr && Guests::HeroOf(*Own) == Party.Of(Player) ? Own : nullptr;
	}

	std::shared_ptr<const FHeroLook> FShellParts::HeroFor(const FParty& Party, int32 Player)
	{
		const Mods::FCharacter* const Own = OwnOf(Party, Player);
		if (Own == nullptr || Own->Files == nullptr || Party.Of(Player) != EHero::Jazz)
		{
			return nullptr;
		}
		std::shared_ptr<const FHeroLook>& Look = HeroLooks[Own->Key];
		if (Look == nullptr)
		{
			// As a guest from the second game he is read from there too, and has to have his colours at the same numbers.
			const std::optional<FInstalledEdition> First = Host.Installed(EEdition::Jazz1);
			TResult<FHeroLook> Read = ReadHeroLook(First ? First->Files() : Folder, *Own->Files);
			// Whatever is amiss with the game's own files is said by who reads them for a level.
			Look = Read ? std::make_shared<const FHeroLook>(std::move(Read.Value())) : nullptr;
		}
		return Look;
	}

	TResult<std::shared_ptr<IGuest>> FShellParts::GuestFor(const FParty& Party, int32 Player, bool bMeetsThings)
	{
		const EHero Hero = Party.Of(Player);
		const Mods::FCharacter* const Own = OwnOf(Party, Player);
		const std::string Key = Own != nullptr ? Own->Key : std::string();
		const FPlayStyles& Styles = Host.Settings().Styles;
		const std::optional<FInstalledEdition> Second = SecondGame();
		const std::optional<FInstalledEdition> First = Host.Installed(EEdition::Jazz1);
		const bool bIsAtHome = Styles.InFirstGame == EPlayStyle::FirstGame && Styles.ArmsInFirstGame == EPlayStyle::FirstGame && !bMeetsThings;
		if (!Second || (Hero == EHero::Jazz && (bIsAtHome || !First)))
		{
			return std::shared_ptr<IGuest>();
		}
		std::shared_ptr<IGuest>& Latest = LatestGuests[static_cast<std::size_t>(Player)];
		std::string& LatestOwn = LatestParty.Own[static_cast<std::size_t>(Player)];
		if (Latest == nullptr || LatestParty.Of(Player) != Hero || LatestOwn != Key)
		{
			TResult<std::unique_ptr<IGuest>> Opened = OpenGuest(GamesOfGuests(*Second), Hero, Own);
			if (!Opened)
			{
				return Opened.Error();
			}
			Latest = std::move(Opened.Value());
			LatestParty.Of(Player) = Hero;
			LatestOwn = Key;
		}
		Latest->SetStyle(Styles.InFirstGame);
		Latest->SetArms(Styles.ArmsInFirstGame);
		return Latest;
	}

	TResult<std::shared_ptr<IGuest>> FShellParts::GuestIn(const FLevel& Of, int32 Player)
	{
		const std::shared_ptr<IGuest>& Guest = Guests[static_cast<std::size_t>(Player)];
		return Guest != nullptr || Of.Lent == nullptr ? TResult<std::shared_ptr<IGuest>>(Guest) : GuestFor(Game.Party, Player, true);
	}

	TResult<std::shared_ptr<IAnnex>> FShellParts::AnnexOf(const FLevel& Of)
	{
		const std::optional<FInstalledEdition> Second = Of.Lent != nullptr ? SecondGame() : std::nullopt;
		if (!Second)
		{
			return std::shared_ptr<IAnnex>();
		}
		TResult<std::unique_ptr<IAnnex>> Opened = OpenAnnex(GamesOfGuests(*Second), Of);
		return Opened ? TResult<std::shared_ptr<IAnnex>>(std::move(Opened.Value())) : TResult<std::shared_ptr<IAnnex>>(Opened.Error());
	}

	TScript<> FShellParts::TakeParty(FParty Party)
	{
		if (!SecondGame())
		{
			for (std::size_t Player = 0; Player < Party.Heroes.size(); ++Player)
			{
				if (std::exchange(Party.Heroes[Player], EHero::Jazz) != EHero::Jazz)
				{
					Party.Own[Player].clear();
				}
			}
		}
		Game.Party = Party;
		Guests = {};
		for (int32 Player = 0; Player < Party.Count; ++Player)
		{
			TResult<std::shared_ptr<IGuest>> Guest = GuestFor(Party, Player);
			if (!Guest)
			{
				co_await Fail(Guest.Error());
			}
			Guests[static_cast<std::size_t>(Player)] = std::move(Guest.Value());
		}
	}

	std::shared_ptr<IPlayHud> FShellParts::TakeHud(int32 Player) { return HudFor(Game.Party, Player); }

	std::shared_ptr<IPlayHud> FShellParts::HudFor(const FParty& Party, int32 Player)
	{
		const std::optional<FInstalledEdition> Second = SecondGame();
		if (!Second || HudIn(EGame::Jazz1, Host) != ELike::SecondGame)
		{
			return nullptr;
		}
		std::shared_ptr<IPlayHud>& Latest = LatestHuds[static_cast<std::size_t>(Player)];
		std::string& LatestOwn = OwnOfHuds[static_cast<std::size_t>(Player)];
		const Mods::FCharacter* const Own = OwnOf(Party, Player);
		const std::string Key = Own != nullptr ? Own->Key : std::string();
		if (Latest == nullptr || LatestOwn != Key)
		{
			TResult<std::unique_ptr<IPlayHud>> Opened = OpenSecondHud(GamesOfGuests(*Second), Host.Settings().SecondGame.Language, Host.Seed() + static_cast<uint32>(Player), Own);
			if (!Opened)
			{
				// The game can be played with its own panel just as well.
				return nullptr;
			}
			Latest = std::move(Opened.Value());
			LatestOwn = Key;
		}
		Latest->SetHero(Party.Of(Player));
		return Latest;
	}

	std::optional<FDifficultyPictures> FShellParts::DifficultiesOf(const FParty& Party)
	{
		const std::optional<FInstalledEdition> Second = SecondGame();
		if (!Second || Party.Of(0) == EHero::Jazz)
		{
			const std::shared_ptr<const FHeroLook> Hero = HeroFor(Party, 0);
			return Hero != nullptr ? Hero->Difficulties : std::nullopt;
		}
		TResult<FDifficultyPictures> Pictures = ReadDifficultyPictures(GamesOfGuests(*Second), Party.Of(0), Art.Pictures.Difficulties, OwnOf(Party, 0));
		return Pictures ? std::optional(std::move(Pictures.Value())) : std::nullopt;
	}

	void FShellParts::ExpectParty(const FParty& Party)
	{
		for (int32 Player = 0; Player < Party.Count; ++Player)
		{
			// Whatever is amiss with the player's files is said when a level needs them.
			static_cast<void>(GuestFor(Party, Player));
			HeroFor(Party, Player);
			HudFor(Party, Player);
		}
	}

	std::vector<Episodes::FOwnEpisode> FShellParts::EpisodesOfPlayer() const { return Episodes::FindEpisodes(Host.PlayersFolder(), Host.Settings().ModOptions); }

	const std::vector<FOtherEpisode>& FShellParts::OtherEpisodes()
	{
		if (!Others)
		{
			Others = ReadOtherEpisodes(Host);
		}
		return *Others;
	}

	TScript<> FShellParts::Fail(FError Error)
	{
		Failure = std::move(Error);
		while (true)
		{
			co_await FNextStep{};
		}
	}
}
