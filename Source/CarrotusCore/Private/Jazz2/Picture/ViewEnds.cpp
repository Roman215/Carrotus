#include "Jazz2/Picture/ScreenPictures.h"
#include "Jazz2/Play/Players.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr uint32 LettersKey = 0x90000000;

		class FEndPictures : public FScreenPictures
		{
		public:
			explicit FEndPictures(const FViewContext& InC)
				: FScreenPictures(InC)
				, P(InC.Player())
				, Steps(InC.State.Steps)
				, S(InC.State)
			{
			}

			/** Everything is dark but the player, and a line about it goes by. */
			void AddDeath() const
			{
				constexpr int32 Lasts = 0x15e;
				constexpr int32 LineLasts = 0x118;
				constexpr int32 LargeFrom = 320;
				Darken();
				const int32 Time = Lasts - P.DeathShown;
				if (P.DeathShown > 2 && Time < LineLasts)
				{
					const int32 Away = StepsAway(Time, LineLasts);
					FLetters(C, Width < LargeFrom ? EFont::Small : EFont::Large, LettersKey)
						.WriteWaving(FTextPlace::Middle(Away * std::abs(Away) / 16, 20), Time * 0x10, 0x4000 + Away * 0x40, Text(TextNumber::FirstDeath + P.Messages[0].Amount));
				}
				ShowPlayer(P, false);
			}

			void AddGameOver() const
			{
				Darken();
				WriteAbove(20, Text(TextNumber::GameOver));
				ShowPlayer(P, P.Direction < 0);
				AddPressFire();
			}

			/** The winner and the others: first over their level, then in the dark. */
			void AddVersusEnd() const
			{
				if (P.Finished < FPlayer::LeavesLevel)
				{
					if (P.ViewCloses > 0)
					{
						ShowPlayer(P, false);
					}
					return;
				}
				Darken();
				ShowPlayer(P, false);
				if (C.World.Mode == EGameMode::Race)
				{
					AddLapTimes();
				}
				WriteAbove(12, Text(P.Health == 0 ? TextNumber::Loser : TextNumber::Winner));
				AddPressFire();
			}

			/** What friends see once they have finished: the count of their gems, the view that closes, and their bow. */
			void AddFriendsEnd() const
			{
				constexpr int32 AllIsCounted = 0x4028;
				if (S.LevelEndSteps < AllIsCounted)
				{
					AddCount();
				}
				else if (S.LevelEndSteps < FPlayState::ScoreIsTold)
				{
					ShowPlayer(P, false);
				}
				else
				{
					Darken();
					for (int32 Index = 0; Index < C.World.PlayerCount; ++Index)
					{
						ShowPlayer(S.Players[static_cast<std::size_t>(Index)], false);
					}
				}
			}

		private:
			void WriteAbove(int32 Y, std::string_view Words) const
			{
				FLetters(C, EFont::Large).WriteCircling(FTextPlace::Middle(0, Y), Steps * 0x10, 0x4000, Words);
			}

			void AddPressFire() const
			{
				if (S.bWaitsForKey)
				{
					FLetters(C, EFont::Small).Write(FTextPlace::Middle(0, Height - 12), Text(TextNumber::PressFire));
				}
			}

			/** The best lap circles. */
			void AddLapTimes() const
			{
				const int32 Laps = std::min(P.Laps, FPlayer::RaceLaps);
				const FLetters Letters(C, EFont::Small);
				const int32 Best = Laps > 0 ? *std::min_element(P.LapTimes.begin(), P.LapTimes.begin() + Laps) : 0;
				for (int32 Lap = 0; Lap < FPlayer::RaceLaps; ++Lap)
				{
					const int32 Y = Height - 82 + Lap * 10;
					const int32 Time = P.LapTimes[static_cast<std::size_t>(Lap)];
					Letters.Write(FTextPlace::Left(4, Y), std::to_string(Lap + 1));
					if (Lap >= Laps)
					{
						Letters.Write(FTextPlace::Left(20, Y), Text(TextNumber::Unfinished));
					}
					else if (Time == Best)
					{
						Letters.WriteCircling(FTextPlace::Left(20, Y), Steps * 0x20, 0x8000, LapText(Time));
					}
					else
					{
						Letters.Write(FTextPlace::Left(20, Y), LapText(Time));
					}
				}
			}

			void AddCount() const
			{
				constexpr int32 Arrives = 40;
				constexpr int32 Leaves = 0x4000;
				constexpr int32 Gem = 0x23;
				constexpr std::array<int32, 3> Worth{1, 5, 10};
				const int32 Coming = std::max(Arrives - S.LevelEndSteps, 0);
				const int32 Going = std::max(S.LevelEndSteps - Leaves, 0);
				const int32 Aside = Coming * Coming / 4 - Going * Going / 2;
				const int32 Counted = std::max(S.LevelEndSteps - Arrives, 0);
				// The number of red gems is what all of them together are worth.
				const std::array<int32, 3> Has{P.Gems[0] - 5 * (P.Gems[1] + 2 * P.Gems[2]), P.Gems[1], P.Gems[2]};
				uint32 Key = LettersKey;
				const auto Write = [&](FTextPlace Place, std::string_view Words)
				{
					FLetters(C, EFont::Large, Key).WriteWaving(Place, Steps * 0x10, 0x4000, Words);
					Key += 0x100;
				};
				Write(FTextPlace::Middle(0, 30 - Coming * Coming / 4 - Going * Going / 2), Text(TextNumber::LevelComplete));
				const int32 Frame = FrameAfter(AnimationOf(AnimationSet::Pickups, Gem), Steps / 4);
				int32 Total = 0;
				for (std::size_t Kind = 0; Kind < Has.size(); ++Kind)
				{
					const int32 Y = Height * (4 + static_cast<int32>(Kind)) / 10;
					const int32 Shown = std::min(Has[Kind], Counted);
					ShowGem(Width / 2 + Aside, Y, Frame, static_cast<int32>(Kind), Key + 0xff);
					Write(FTextPlace::Right(Width / 3 + Aside, Y), std::to_string(Shown));
					Write(FTextPlace::Right(Width / 4 + Aside, Y), "x");
					Write(FTextPlace::Right(Width / 5 + Aside, Y), std::to_string(Worth[Kind]));
					Total += Shown * Worth[Kind];
				}
				Write(FTextPlace::Left(Width / 2 + Aside, Height * 8 / 10), Text(TextNumber::Total));
				Write(FTextPlace::Right(Width / 5 + Aside, Height * 8 / 10), std::to_string(Total));
			}

			const FPlayer& P;
			int32 Steps;
			const FPlayState& S;
		};

		bool HasNoLives(const FViewContext& C)
		{
			return C.Player().Lives < 0 && C.World.Mode != EGameMode::Single;
		}
	}

	bool ShowsLevel(const FViewContext& C)
	{
		const FPlayer& P = C.Player();
		return P.DeathShown == 0 && !HasNoLives(C) && C.State.LevelEndSteps < FPlayState::ScoreIsTold && P.Finished < FPlayer::LeavesLevel;
	}

	void AddEnds(const FViewContext& C)
	{
		const FEndPictures Pictures(C);
		if (C.Player().DeathShown != 0)
		{
			Pictures.AddDeath();
		}
		else if (HasNoLives(C))
		{
			Pictures.AddGameOver();
		}
		else if (C.Player().Finished != 0)
		{
			Pictures.AddVersusEnd();
		}
		if (AreFriends(C.World) && C.State.LevelEndSteps != 0)
		{
			Pictures.AddFriendsEnd();
		}
	}

	void AddBars(const FViewContext& C)
	{
		constexpr int32 Thickness = 2;
		constexpr int32 EmptyQuarter = 3;
		const int32 Players = C.World.PlayerCount;
		const FBox& All = C.Window;
		const auto Fill = [&C](int32 X, int32 Y, int32 Width, int32 Height)
		{
			FFrameItem& Item = C.AddFill(ViewLayer::Screen, FInk::Solid(0), Width, Height);
			Item.OffsetX = X;
			Item.OffsetY = Y;
		};
		const FViewGrid Views = C.World.Views();
		const auto EndOf = [&C](int32 Column) { return C.OnScreenX(C.World.ViewWidth * Column * Pixel) / Pixel; };
		const int32 Half = C.OnScreenY(C.World.ViewHeight * Pixel) / Pixel;
		for (int32 Across = 1; Across < Views.Across; ++Across)
		{
			Fill(EndOf(Across) - Thickness, 0, Thickness * 2, All.Height);
		}
		if (Views.Down > 1)
		{
			Fill(0, Half, All.Width, Thickness);
		}
		if (Players == 3 && Views.Down > 1)
		{
			const FScreenPictures Pictures(C);
			const int32 Frame = C.Bank.Animation(Pictures.AnimationOf(AnimationSet::Font, EmptyQuarter)).FirstFrame;
			const EGameMode Mode = C.World.Mode;
			Fill(EndOf(1), Half, All.Width - EndOf(1), All.Height - Half);
			FFrameItem& Item = C.Add(ViewLayer::Screen, C.Images.Sprite(Frame));
			Item.OffsetX = EndOf(1);
			Item.OffsetY = Half;
			if (const int32 Words = Mode == EGameMode::Battle ? TextNumber::Battle : Mode == EGameMode::Race ? TextNumber::Race : Mode == EGameMode::TreasureHunt ? TextNumber::TreasureHunt : 0; Words != 0)
			{
				FLetters(C, EFont::Small).Write(FTextPlace::Middle(All.Width / 4, All.Height - 16), Pictures.Text(Words));
			}
		}
	}
}
