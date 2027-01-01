#include "VisitHost.h"

#include "Episodes/EpisodeWays.h"

#include <utility>

namespace Carrotus
{
	std::unique_ptr<FVisitHost> FVisitHost::For(IShellHost& Below, const FGameEntry& Entry)
	{
		const bool bIsOtherGame = Entry.Visit && EditionOf(Entry.Visit->Home).Game != EditionOf(Entry.Game).Game;
		return std::unique_ptr<FVisitHost>(bIsOtherGame ? new FVisitHost(Below, EditionOf(Entry.Visit->Home).Game, Episodes::IsOwn(Entry.Visit->Episode)) : nullptr);
	}

	FVisitHost::FVisitHost(IShellHost& InBelow, EGame InHome, bool bIsForOwn)
		: Below(InBelow), Home(InHome), bHasStyle(bIsForOwn || Below.Settings().Finished.AreAll()), Camera(Below.Settings().Display.SecondCamera)
	{
		if (Home == EGame::Jazz2 && Below.Settings().Display.FirstCamera == ELike::SecondGame)
		{
			Camera = ELike::SecondGame;
		}
		Take();
	}

	void FVisitHost::Take()
	{
		Seen = Below.Settings();
		Shown = Exchanged(Seen);
		Shown.Display.FirstCamera = Camera;
		Shown.Display.SecondCamera = Camera;
	}

	void FVisitHost::Follow()
	{
		if (Below.Settings() != Seen)
		{
			Take();
		}
	}

	void FVisitHost::ChangeSettings(const FPlayerSettings& Settings)
	{
		// The visited game turns only its own.
		Camera = Settings.Display.FirstCamera != Camera ? Settings.Display.FirstCamera : Settings.Display.SecondCamera;
		FPlayerSettings Kept = Exchanged(Settings);
		Kept.Display.FirstCamera = Below.Settings().Display.FirstCamera;
		Kept.Display.SecondCamera = Below.Settings().Display.SecondCamera;
		Shown = Settings;
		Shown.Display.FirstCamera = Camera;
		Shown.Display.SecondCamera = Camera;
		Below.ChangeSettings(Kept);
		Follow();
	}

	FPlayerSettings FVisitHost::Exchanged(FPlayerSettings Settings) const
	{
		if (bHasStyle)
		{
			std::swap(Settings.Styles.InFirstGame, Settings.Styles.InSecondGame);
			std::swap(Settings.Styles.ArmsInFirstGame, Settings.Styles.ArmsInSecondGame);
			std::swap(Settings.Styles.EndlessInFirstGame, Settings.Styles.EndlessInSecondGame);
		}
		return Settings;
	}
}
