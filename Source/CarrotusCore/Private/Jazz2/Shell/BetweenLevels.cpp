#include "GameScripts.h"

#include "Episodes/EpisodeWays.h"
#include "Jazz2/Menus/ScaledPictures.h"
#include "Jazz2/Menus/WholePicture.h"
#include "Jazz2/Play/Players.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** A figure that asks, and then nods or shakes its head. */
		class FContinuePage
		{
		public:
			FContinuePage(FGameParts& InGame, FScreenPicture InPicture, bool bIsJazz)
				: Menus(InGame.Menus), Picture(InPicture), First(Menus.Stage.Art().Bank.First(AnimationSet::Continue) + (bIsJazz ? 0 : AnimationsOfOne)), bWaitsForRelease(WayHeld() != 0)
			{
			}

			/** The answer once the figure has given it and is gone from the picture. */
			std::optional<bool> Step()
			{
				constexpr int32 StepsOfFrame = 7;
				if (bIsGone)
				{
					return Answer;
				}
				TakeKey();
				if (++Steps == StepsOfFrame)
				{
					Steps = 0;
					if (++Frame == Shown().Count)
					{
						bIsGone = Answer.has_value();
						Frame = 0;
					}
				}
				FMenuStage& Stage = Menus.Stage;
				Picture.Begin(Stage);
				if (!bIsGone)
				{
					ShowSmooth(Stage.OnPage(), Shown().FirstFrame + Frame, 0, 0, 2 * AsPainted);
				}
				Stage.EndPlain();
				return std::nullopt;
			}

		private:
			static constexpr int32 AnimationsOfOne = 3;

			/** The animations are: yes, the question, no. */
			const FLoadedAnimation& Shown() const { return Menus.Stage.Art().Bank.Animation(First + (!Answer ? 1 : *Answer ? 0 : 2)); }
			int32 WayHeld() const { return Menus.Input.IsHeld(EAction::Right) ? 1 : Menus.Input.IsHeld(EAction::Left) ? -1 : 0; }

			void TakeKey()
			{
				const EMenuKey Key = Menus.Keys.Take();
				const int32 Way = WayHeld();
				bWaitsForRelease = bWaitsForRelease && Way != 0;
				const bool bYes = Way > 0 || (Way == 0 && Key == EMenuKey::Yes);
				const bool bNo = Way < 0 || (Way == 0 && (Key == EMenuKey::No || Key == EMenuKey::Escape));
				if (!bWaitsForRelease && (bYes || bNo))
				{
					Answer = bYes;
					Frame = 0;
					Steps = 0;
				}
			}

			FMenus& Menus;
			FWholePicture Picture;
			int32 First;
			bool bWaitsForRelease;
			std::optional<bool> Answer;
			bool bIsGone = false;
			int32 Frame = 0;
			int32 Steps = 0;
		};

		/** Where a level lies: an own one where its episode says. */
		ILevelWay::FWorldToReach WorldOf(const FGameParts& Game, const FSavedLevel& Coming)
		{
			ILevelWay::FWorldToReach World{Game.Level->World.Level.Tileset, {}};
			const std::optional<Episodes::FOwnEpisode> Own = Game.Files.OwnEpisode(Coming.Level);
			if (const std::optional<Episodes::FOwnEpisode::FPlace> Place = Own ? Own->PlaceOf(Episodes::LevelIn(Coming.Level)) : std::nullopt)
			{
				World.Name = Own->Worlds[static_cast<std::size_t>(Place->World)].Name;
				const std::optional<Episodes::FGameLevel> There = Own->PlanetOf(Place->World);
				const TResult<FLevelFile> Level = There ? Game.Files.ReadLevel(There->File) : TResult<FLevelFile>(MakeError("the world lies nowhere"));
				World.Tileset = Level ? Level.Value().Tileset : World.Tileset;
			}
			return World;
		}
	}

	TScript<> ShowLoading(FGameParts& Game, const FSavedLevel& Coming)
	{
		// The original shows it for as long as it reads.
		constexpr int32 StandsFor = 35;
		constexpr int32 PoweredBy = 6;
		const std::string Name = NameOfLevel(Game.Files, Coming.Level);
		if (Game.HasFirstWay(Coming))
		{
			Game.ShowWay();
			co_await Game.Way->ShowLoading(Name);
			for (int32 Step = 0; Step < StandsFor; ++Step)
			{
				co_await FNextStep{};
			}
			co_return;
		}
		TResult<FScreenPicture> Read = ReadPicture(Game.Files.Data, "Picture.Loading");
		Game.ShowMenus();
		if (!Read)
		{
			co_return;
		}
		FMenuStage& Stage = Game.Menus.Stage;
		Stage.WriteInto(Read.Value(), FTextPlace::Middle(0, 0x118), Game.Menus.Text(MenuText::Loading));
		Stage.WriteInto(Read.Value(), FTextPlace::Middle(0, 0x154), Name);
		if (Game.Files.IsEnglish())
		{
			Stage.PutInto(Read.Value(), Stage.FrameOf(PoweredBy, 2), 0x182, 0x1ab);
		}
		FWholePicture Picture(Read.Value());
		for (int32 Step = 0; Step < StandsFor; ++Step)
		{
			Picture.Begin(Stage);
			Stage.EndPlain();
			co_await FNextStep{};
		}
	}

	TScript<bool> TravelToLevel(FGameParts& Game, const FSavedLevel& Coming)
	{
		if (!Game.HasFirstWay(Coming))
		{
			co_return false;
		}
		Game.ShowWay();
		// All grew silent with the level before.
		Game.Silence();
		Game.Sound.FadeIn();
		const bool bTravelled = co_await Game.Way->Travel(WorldOf(Game, Coming), NameOfLevel(Game.Files, Coming.Level));
		// The key that cut it short says nothing to the level.
		Game.Menus.Input.ForgetPressed();
		co_return bTravelled;
	}

	TScript<bool> AskToContinue(FGameParts& Game, int32 Character)
	{
		TResult<FScreenPicture> Picture = ReadPicture(Game.Files.Data, "Picture.Continue");
		if (!Picture)
		{
			co_return false;
		}
		Game.ShowMenus();
		FContinuePage Page(Game, std::move(Picture.Value()), IsJazz(Character));
		std::optional<bool> Answer = Page.Step();
		while (!Answer)
		{
			co_await FNextStep{};
			Answer = Page.Step();
		}
		co_return *Answer;
	}

	TScript<bool> ShowNextEpisode(FGameParts& Game, FEpisodePicture Next)
	{
		constexpr int32 AboveMiddle = 8;
		constexpr int32 AboveEdge = 32;
		constexpr int32 StandsFor = 0x47;
		constexpr int32 GoesOnSound = 0x137;
		FMenus& Menus = Game.Menus;
		FMenuStage& Stage = Menus.Stage;
		Game.ShowMenus();
		Stage.Clear();
		Stage.BeginPage();
		// The line at the foot runs in ever faster, stands and runs out; Way is how far it has come in either.
		int32 Way = 0;
		int32 Speed = 0;
		int32 Stands = 0;
		bool bRunsIn = true;
		EMenuKey Key = EMenuKey::None;
		while (Key == EMenuKey::None)
		{
			const int32 Width = Stage.OnScreen().Window.Width;
			int32 Aside = 0;
			if (Stands > 0)
			{
				bRunsIn = --Stands > 0;
			}
			else
			{
				Way += ++Speed;
				Aside = bRunsIn ? std::max(Width - 4 * Way, 0) : -Way;
				if (bRunsIn && Aside == 0)
				{
					Stands = StandsFor;
					Way = Speed = 0;
				}
				else if (!bRunsIn && Way > Width)
				{
					Way = -0x46;
					Speed = 0;
					bRunsIn = true;
				}
			}
			Stage.BeginPicture();
			ShowScaled(Stage.OnPage(), Next, Stage.Width() / 2, Stage.Height() / 2 - AboveMiddle, AsPainted);
			Stage.WriteHeader(Menus.Text(MenuText::Finished));
			FLetters(Stage.OnScreen(), EFont::MenuLarge, Stage.NextKey()).Write(FTextPlace::Middle(Aside, Stage.Height() - AboveEdge), Menus.Text(MenuText::PressForNextEpisode));
			Stage.EndPicture({LogoLamp});
			co_await FNextStep{};
			Key = Menus.Keys.Take();
		}
		Menus.StartSound(GoesOnSound);
		co_return Key != EMenuKey::Escape;
	}
}
