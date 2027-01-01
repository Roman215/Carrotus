#include "Jazz2/Picture/MadePictures.h"
#include "Jazz2/Picture/ScreenPictures.h"
#include "Jazz2/Play/StepContext.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		class FPanel : public FPanelPictures
		{
		public:
			explicit FPanel(const FViewContext& InC)
				: FPanelPictures(InC)
				, P(InC.Player())
				, Steps(InC.State.Steps)
			{
			}

			void Add() const
			{
				const EGameMode Mode = C.World.Mode;
				AddBoss();
				AddMessages(C);
				if (Mode <= EGameMode::Cooperative && !C.bHasPanel)
				{
					FLetters(C, Font).Write(FTextPlace::Left(4, 12), Filled("%07i", {P.ScoreShown}));
				}
				if (P.Character != Character::Bird && P.Character != Character::Frog && !C.bHasPanel)
				{
					AddWeapon();
				}
				AddSugarRush();
				if (Mode != EGameMode::TreasureHunt && Mode != EGameMode::Race && !C.bHasPanel)
				{
					AddHearts();
				}
				switch (Mode)
				{
				case EGameMode::Single:
				case EGameMode::Cooperative:
					if (!C.bHasPanel)
					{
						AddLives();
					}
					break;
				case EGameMode::Battle:
					FLetters(C, Font).Write(FTextPlace::Left(4, 12), Filled(Text(TextNumber::Roasts), {P.Laps, C.World.GemsToWin}));
					break;
				case EGameMode::Race:
					AddRace();
					break;
				case EGameMode::TreasureHunt:
					AddTreasure();
					break;
				case EGameMode::CaptureTheFlag:
					AddFlags();
					break;
				}
				AddShield();
			}

		private:
			int32 FrameNow(int32 Set, int32 Animation, int32 StepsEach = 4) const { return FrameAfter(AnimationOf(Set, Animation), Steps / StepsEach); }

			/** A boss's sign, with a bar as long as the boss is strong; it leaves upwards when the boss is beaten. */
			void AddBoss() const
			{
				constexpr int32 Top = 4;
				constexpr int32 Length = 140;
				constexpr int32 LongGone = -200;
				if (P.BossSong == 0 || P.Boss == 0 || P.Boss < LongGone)
				{
					return;
				}
				const int32 Sign = C.Bank.Animation(AnimationOf(AnimationSet::BonusSign + 1, 0)).FirstFrame;
				if (P.Boss < 0)
				{
					Show(Width / 2, Top + P.Boss + 1, Sign);
					return;
				}
				if (P.Boss >= C.State.ObjectEnd)
				{
					return;
				}
				Show(Width / 2, Top, Sign);
				const FObject& Boss = C.State.Objects[static_cast<std::size_t>(P.Boss)];
				const int32 Strongest = C.World.Templates[Boss.Number].Health;
				const FLoadedFrame& Bar = C.Bank.Drawn(Sign + 1);
				if (const int32 Left = Strongest > 0 ? Boss.Health * Length / Strongest : 0; Left > 0)
				{
					Show(Width / 2, Top, Sign + 1).Source = {0, 0, std::min<int32>(Left, Bar.Width), Bar.Height};
				}
			}

			int32 WeaponSign() const
			{
				struct FSigns
				{
					int32 Plain;
					int32 Powered;
				};
				constexpr std::array<FSigns, WeaponCount> Signs{{{}, {0x19, 0x18}, {0x1d, 0x1c}, {0x22, 0x21}, {0x31, 0x30}, {0x39, 0x38}, {0x3b, 0x3b}, {0x3e, 0x3d}, {0x44, 0x43}, {}}};
				const auto Weapon = static_cast<std::size_t>(P.Weapon);
				const bool bPowered = P.PowerUp[Weapon] != 0;
				if (Weapon == 0)
				{
					const int32 SpazHasNext = P.Character == Character::Spaz ? 1 : 0;
					return bPowered ? FrameNow(AnimationSet::Ammo, 0x12 + SpazHasNext) : FrameNow(AnimationSet::Pickups, 0x1d + SpazHasNext);
				}
				return FrameNow(AnimationSet::Ammo, bPowered ? Signs[Weapon].Powered : Signs[Weapon].Plain);
			}

			void AddWeapon() const
			{
				constexpr int32 Flame = 5;
				constexpr int32 FlameShots = 32;
				const int32 X = Width - Apart(40);
				const int32 Y = Height - Margin - 4;
				const int32 Ammo = P.Ammo[static_cast<std::size_t>(P.Weapon)];
				Show(X - 8, Y, WeaponSign());
				// The letter stands for no end.
				FLetters(C, Font).Write(FTextPlace::Left(X, Y), P.Weapon == 0 || C.World.IsEndless(P.Weapon) ? "x^" : "x" + std::to_string(std::max(P.Weapon == Flame ? Ammo / FlameShots : Ammo, 0)));
			}

			void AddSugarRush() const
			{
				constexpr int32 LastSeconds = 140;
				if (P.SugarRush > LastSeconds || (P.SugarRush != 0 && (Steps & 7) < 5))
				{
					FLetters(C, EFont::Large).WriteCircling(FTextPlace::Middle(0, 20), Steps * 0x10, 0x4000, Filled(Text(TextNumber::SugarRush), {P.SugarRush / 70}));
				}
			}

			/** From the left one on when a player is alone, from the right one on when there are several. */
			void AddHearts() const
			{
				constexpr int32 Heart = 0x29;
				constexpr int32 Apart = 16;
				const bool bAlone = C.World.PlayerCount == 1;
				const int32 Frame = FrameNow(AnimationSet::Pickups, Heart);
				for (int32 Index = 0; Index < P.Health; ++Index)
				{
					if (P.Health > 1 || (Steps & 3) < 2)
					{
						Show(bAlone ? Width - 80 + Index * Apart : Width - 12 - Index * Apart, 8, Frame);
					}
				}
			}

			void AddLives() const
			{
				ShowFace(0);
				FLetters(C, Font).Write(FTextPlace::Left(32, Height - Margin - 4), "x" + std::to_string(P.Lives));
			}

			void AddRace() const
			{
				constexpr int32 WordsUntil = 140;
				constexpr int32 EachNumber = 70;
				constexpr int32 Begins = 420;
				if (Steps < Begins)
				{
					const int32 Number = 3 - (Steps - WordsUntil) / EachNumber;
					FLetters(C, TitleFont).Write(FTextPlace::Middle(0, Height / 2),
						Steps < WordsUntil ? Text(TextNumber::GetReady) : Number > 0 ? std::to_string(Number) : C.World.Tables.Go);
				}
				else if (P.Laps < FPlayer::RaceLaps)
				{
					const FLetters Letters(C, Font);
					Letters.Write(FTextPlace::Left(4, 12), Filled(Text(TextNumber::Lap), {P.Laps + 1}));
					Letters.Write(FTextPlace::Left(4, 12 + Apart(12)), LapText(P.LapTimes[static_cast<std::size_t>(P.Laps)]));
				}
			}

			void AddTreasure() const
			{
				constexpr int32 Gem = 0x23;
				ShowGem(10, 10, FrameNow(AnimationSet::Pickups, Gem), 0);
				if (P.Gems[0] >= C.World.GemsToWin)
				{
					FLetters(C, EFont::Large).WriteWaving(FTextPlace::Middle(0, 14), Steps * 0x10, 0x8000, Text(TextNumber::FindExit));
				}
				FLetters(C, EFont::Small).Write(FTextPlace::Left(20, 12), Filled("%u\\%u", {P.Gems[0], C.World.GemsToWin}));
			}

			/** Each team's points, and beside them the flags its base has: its own, and one that is on its way there. */
			void AddFlags() const
			{
				constexpr std::array<int32, 2> Flags{4, 8};
				constexpr int32 FlagApart = 40;
				const int32 X = bLarge ? 150 : 100;
				const std::array<int32, 2> TextY{12, Apart(24)};
				const std::array<int32, 2> FlagY{Margin + 12, Margin + Apart(24)};
				const std::array<bool, 2> Taken{C.State.FlagHolders[0] != 0, C.State.FlagHolders[1] != 0};
				const bool bBlinks = (Steps * 1000 / 70 & 0x100) != 0;
				for (std::size_t Team = 0; Team < Taken.size(); ++Team)
				{
					const std::size_t Other = 1 - Team;
					FLetters(C, Font).Write(FTextPlace::Left(4, TextY[Team]), Filled(Text(Team == 0 ? TextNumber::BlueScore : TextNumber::RedScore), {C.State.TeamScores[Team], C.World.GemsToWin}));
					if (!Taken[Team])
					{
						Show(X, FlagY[Team], FrameNow(AnimationSet::Flag, Flags[Team], 8));
					}
					if (Taken[Other] && bBlinks)
					{
						Show(Taken[Team] ? X : X + FlagApart, FlagY[Team], FrameNow(AnimationSet::Flag, Flags[Other]));
					}
				}
			}

			/** How long a shield still lasts. It trembles while its player cannot be hurt. */
			void AddShield() const
			{
				constexpr int32 Sign = 0x57;
				constexpr int32 LongestTime = 80 * 70;
				constexpr int32 LastSeconds = 5;
				constexpr int32 Trembles = -140;
				const int32 Seconds = (P.ShieldTime + 70) / 70;
				if (P.ShieldTime <= 0 || P.Shield == 0 || (Seconds <= LastSeconds && (Steps & 1) == 0))
				{
					return;
				}
				const bool bTrembles = P.Blinking < Trembles;
				const int32 X = Width / 2 - 28;
				const int32 Y = bTrembles ? 14 + P.ShieldTrembles[0] : 16;
				const int32 Frame = FrameAfter(AnimationOf(AnimationSet::Pickups, Sign), std::max(LongestTime - P.ShieldTime, 0) / 4);
				FLetters(C, EFont::Large).Write(FTextPlace::Middle(0, Y), std::to_string(Seconds));
				if (!bTrembles)
				{
					Show(X, Y, Frame);
					return;
				}
				// It grows with the view, but not with what a wide one shows more than the widest that was.
				const int32 Size = 0x100 - P.ShieldTrembles[1];
				const int32 AsWide = std::min(Width, std::max(640, Height * 4 / 3));
				const FMadePicture Made = MakeStretched(C.Bank, C.Images, Frame, {AsWide * Size, 320 * 0x100}, {Height * Size, 200 * 0x100});
				if (Made.IsThere())
				{
					FFrameItem& Item = C.Add(ViewLayer::Screen, Made.Picture);
					Item.X = X * Pixel;
					Item.Y = Y * Pixel;
					Item.OffsetX = Made.X;
					Item.OffsetY = Made.Y;
				}
			}

			const FPlayer& P;
			int32 Steps;
		};

		class FNameOfRecorded : public FPanelPictures
		{
		public:
			using FPanelPictures::FPanelPictures;

			void Add() const
			{
				constexpr int32 TitleAnimation = 3;
				const int32 Title = C.Bank.Animation(AnimationOf(AnimationSet::Font, TitleAnimation)).FirstFrame + (bLarge ? 1 : 0);
				C.Add(ViewLayer::Screen, C.Images.Sprite(Title));
				FLetters(C, TitleFont).Write(FTextPlace::Middle(0, Height - Apart(18)), Text(TextNumber::Recorded));
			}
		};
	}

	void AddPanel(const FViewContext& C)
	{
		FPanel(C).Add();
	}

	void AddNameOfRecorded(const FViewContext& C)
	{
		FNameOfRecorded(C).Add();
	}
}
