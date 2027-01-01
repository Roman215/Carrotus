#include "GameParts.h"

#include "Guests/FirstSet.h"
#include "Jazz2/Mods/GameSounds.h"
#include "PlaceInGame.h"
#include "Shell/SettingTurns.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** Those of all sets, by the numbers the game has for them. */
		std::vector<FSample> ReadSamples(const FGameFiles& Files)
		{
			const FAnimationLibrary& Animations = Files.Animations;
			Animations.ReadAll();
			std::vector<FSample> Samples;
			for (int32 Number = 0; Number < Animations.SetCount(); ++Number)
			{
				if (const TResult<std::shared_ptr<const FAnimationSet>> Set = Animations.ReadSet(Number))
				{
					Samples.resize(std::max(Samples.size(), Set.Value()->FirstSample));
					std::ranges::copy(Set.Value()->Samples, std::back_inserter(Samples));
				}
			}
			if (Files.FirstJazz != nullptr)
			{
				Samples.resize(Files.FirstJazz->Set.FirstSample);
				std::ranges::copy(Files.FirstJazz->Set.Samples, std::back_inserter(Samples));
			}
			// Those of the first game's things are others in every level.
			Samples.resize(Guests::FirstSampleOfThings(Animations, Files.FirstJazz.get()) + Jazz1::FSoundSet::Count);
			return Samples;
		}

		FPlayFixes FixesOf(const FRules& Rules)
		{
			return {.bLifeForGems = Rules.bLifeForGems, .bPepperAlone = Rules.bPepperAlone, .bSnowGoesOn = Rules.bSnowGoesOn, .bFlagDrops = Rules.bFlagDrops};
		}
	}

	FGameParts::FGameParts(FGameFiles InFiles, FMenuArt Art, IShellHost& InHost)
		: Files(std::move(InFiles))
		, Host(InHost)
		, Kept(Files, Host)
		, Sound(ReadSamples(Files), Host.Settings().SecondGame)
		, Own(Files, Sound, Host)
		, Menus(std::move(Art), Files, Kept, Sound, Own, Host)
	{
	}

	void FGameParts::ShowMenus()
	{
		if (std::exchange(Shown, EShown::Menus) != EShown::Menus)
		{
			Menus.Stage.Clear();
		}
		bPlays = false;
		Menus.Keys.Forget();
	}

	void FGameParts::ShowLevel()
	{
		Shown = EShown::Level;
		Menus.Keys.Forget();
	}

	void FGameParts::ShowWay()
	{
		Shown = EShown::Way;
		bPlays = false;
	}

	std::shared_ptr<const FModule> FGameParts::ReadSong(std::string_view File) const
	{
		TResult<FModule> Song = LoadSong(Files.Folder, File, Files.Tables.AmigaTuning);
		return Song ? std::make_shared<const FModule>(std::move(Song.Value())) : nullptr;
	}

	void FGameParts::BeginSound(std::string_view SongFile, bool bLoops)
	{
		Sound.SilenceEffects();
		Sound.SetSong(ReadSong(SongFile), bLoops);
		Sound.BeginScene();
	}

	void FGameParts::AddSong(std::string_view SongFile)
	{
		Sound.SetSong(ReadSong(SongFile));
		Sound.StartSong();
	}

	void FGameParts::Silence()
	{
		Sound.PauseSong();
		Sound.SilenceEffects();
	}

	TScript<> FGameParts::EndSound()
	{
		constexpr int32 MostSteps = 70;
		ShowMenus();
		Sound.FadeOut();
		for (int32 Step = 0; Sound.IsFading() && Step < MostSteps; ++Step)
		{
			Menus.Stage.ShowNothing();
			co_await FNextStep{};
		}
		Silence();
	}

	void FGameParts::FitToArea()
	{
		const FDisplayOptions& Display = Settings().Display;
		const FScreenFit Fit = FitScreen(SecondGameShape, Area.Width, Area.Height, Display.ViewWidth, Display.Pixels);
		Scale = Fit.Scale;
		Width = Fit.Width;
		Height = Fit.Height;
		Menus.Stage.SetSize(Width, Height);
		WayFit = FitScreen(FirstGameShape, Area.Width, Area.Height, Display.ViewWidth, Display.Pixels);
		FitLevel();
	}

	FPlayFit FGameParts::FitCamera()
	{
		const FDisplayOptions& Display = Settings().Display;
		const FScreenShape& Hud = ShowsPanel() ? FirstGameShape : SecondGameShape;
		const auto FitOf = [&](const FScreenShape& Shape) { return FitPlay(SecondGameShape, Shape, Hud, Area, Display.ViewWidth, Display.Pixels); };
		LevelFit = {Scale, Width, Height};
		if (Display.SecondCamera == ELike::FirstGame && !bShowsRecording)
		{
			// The second game's pixels stay square. Who shares the screen sees a little more, as in the first game.
			const FViewGrid Views = Level->World.ViewsOn(Width, Height);
			const int32 Rows = Level->World.PlayerCount > 1 ? FirstGameShape.Height * 6 / 5 : FirstGameShape.Height;
			FPlayFit Near = FitOf({FirstGameShape.Width * Views.Across, FirstGameShape.Height * Views.Down, FirstGameShape.MostWidth * Views.Across, Rows * Views.Down, false});
			FScreenFit& Found = Near.Level;
			if (Found.Scale.X > Scale.X)
			{
				// As wide a view for each of them, up to the edges.
				const int32 More = (Views.Across - Found.Width % Views.Across) % Views.Across;
				Found.Width += More;
				Near.Seen.X += More * Found.Scale.X / 2;
				LevelFit = Found;
				return Near;
			}
		}
		return FitOf(SecondGameShape);
	}

	void FGameParts::FitLevel(bool bIsNew)
	{
		if (!Level)
		{
			return;
		}
		FPlayWorld& World = Level->World;
		World.Fixes = bShowsRecording ? FPlayFixes{} : FixesOf(Settings().Rules);
		World.Style = bShowsRecording ? EPlayStyle::SecondGame : Settings().Styles.InSecondGame;
		World.Arms = bShowsRecording ? EPlayStyle::SecondGame : Settings().Styles.ArmsInSecondGame;
		World.Endless = bShowsRecording ? FArmSet{} : Settings().Styles.EndlessInSecondGame;
		World.AutoFire = bShowsRecording ? EAutoFire::Off : Settings().Rules.AutoFire;
		// With more awake than the original had a recording goes another way, mostly into a wall.
		const bool bWantsAllAwake = Settings().Rules.bAllInSightAwake && !bShowsRecording;
		const FPlayFit Fit = FitCamera();
		const FPanelFit Below = FitPanel(Fit);
		const int32 LevelHeight = LevelFit.Height - Below.Rows;
		const int32 RowsBeside = Below.bIsBesideLevel ? Below.Rows : 0;
		if (bIsNew || World.ScreenWidth != LevelFit.Width || World.ScreenHeight != LevelHeight || World.ViewBelow != RowsBeside || bAllAwake != bWantsAllAwake)
		{
			bAllAwake = bWantsAllAwake;
			FitViews(World, Level->State, LevelFit.Width, LevelHeight, bAllAwake, RowsBeside);
		}
		FSignsFit Signs;
		if (LevelFit.Scale != Scale)
		{
			const int32 SeenRows = Below.Rows > 0 ? Below.Window.Y - Fit.Seen.Y : Fit.Seen.Height;
			Signs = {LevelFit.Scale, Scale, {Fit.Seen.X, Fit.Seen.Y, Fit.Seen.Width, SeenRows}};
		}
		World.SignWidth = Signs.InSigns({0, 0, World.ViewWidth, World.ViewHeight}).Width;
		Level->Picture.FitPanel(Below);
		Level->Picture.FitSigns(Signs);
		Level->Picture.SeeThroughPassages(Settings().Rules.bSeeThroughPassages);
		Level->Picture.ShowWhatIsLeft(bShowsRecording || World.IsVersus() ? FGuideWishes{} : Settings().Rules.Guides());
	}

	bool FGameParts::HasFirstHud(EGameMode Mode, int32 PlayerCount) const
	{
		return HudIn(EGame::Jazz2, Host) == ELike::FirstGame && !bShowsRecording && PlayerCount == 1 && !IsVersus(Mode);
	}

	FPanelFit FGameParts::FitPanel(const FPlayFit& Fit) const
	{
		if (!ShowsPanel())
		{
			return {};
		}
		if (!Level->Place)
		{
			Level->Place = FindPlace(Files, Kept, Level->Episode, Level->Name);
			Level->Picture.SetPlace(*Level->Place);
		}
		const FBox Window = Fit.AtLowerEdge(IPlayPanel::Width, IPlayPanel::Height);
		// Signs in the level's own pixels are counted from its corner, others from the first that is in sight.
		const int32 FirstSign = LevelFit.Scale == Scale ? 0 : Fit.Seen.X;
		return {Window, {Window.X, Fit.Seen.Y, Window.Width, Window.Y - Fit.Seen.Y}, Fit.Hud, LevelFit.Height - Fit.RowsAbove(IPlayPanel::Height),
			Window.Width < Fit.Seen.Width, (Window.X - FirstSign + IPlayPanel::FaceColumn * Fit.Hud.X) / Scale.X};
	}
}
