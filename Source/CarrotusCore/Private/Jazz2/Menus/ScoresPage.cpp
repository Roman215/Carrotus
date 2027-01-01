#include "MenuPages.h"
#include "ScoreFloor.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 LastLine = static_cast<int32>(FHighScores::Count) - 1;

		enum class ERoll : uint8
		{
			IsThere,
			/** The player wants to roll the list themselves. */
			Taken,
			Left,
		};

		class FScoresPage
		{
		public:
			explicit FScoresPage(FMenus& InMenus) : Menus(InMenus), Stage(InMenus.Stage) {}

			void Draw(int32 Title = 0)
			{
				constexpr int32 AnglePerTick = 16;
				constexpr int32 Still = 0x20000;
				Stage.BeginPicture();
				if (!bIsWritten)
				{
					Floor.Write(Stage.OnPage(), Menus.Kept.Scores);
					bIsWritten = true;
				}
				Stage.WriteHeader({});
				if (Title != 0)
				{
					FLetters(Stage.OnScreen(), EFont::MenuLarge, Stage.NextKey()).WriteCircling(FTextPlace::Right(0, Stage.Height() / 16), Stage.Clock.Ticks() * AnglePerTick, Still, Menus.Text(Title));
				}
				Floor.Draw(Stage.OnPage(), Place);
				Stage.EndPicture({LogoLamp}, false);
			}

			/** Rolls to a line, faster and faster, and stops dead behind it. */
			TScript<ERoll> RollTo(int32 Line, int32 Haste, int32 Title = 0)
			{
				const int32 Goal = FScoreFloor::PlaceOfLine(Line);
				const int32 Fastest = Haste * 5 * 40 / Stage.Height();
				int32 Speed = 0;
				do
				{
					Place += Speed;
					const int32 Way = Place < Goal ? 1 : Place > Goal ? -1 : 0;
					const bool bIsPast = Speed * Way < 0;
					Speed = bIsPast ? 0 : std::clamp(Speed + Way, -Fastest, Fastest);
					Place = bIsPast ? Goal : Place;
					Draw(Title);
					co_await FNextStep{};
					switch (Menus.Keys.Take())
					{
					case EMenuKey::Up:
					case EMenuKey::Down:
					case EMenuKey::PageUp:
					case EMenuKey::PageDown:
						co_return ERoll::Taken;
					case EMenuKey::Enter:
						if (Menus.Input.IsFreeHeld("SpaceBar"))
						{
							co_return ERoll::Taken;
						}
						break;
					case EMenuKey::Escape:
						co_return ERoll::Left;
					default:
						break;
					}
				} while (Speed != 0);
				co_return ERoll::IsThere;
			}

			/** The player rolls the list until they leave it. */
			TScript<> RollByHand()
			{
				constexpr int32 LinesOfPage = 5;
				const int32 Fastest = 0x3c00 / Stage.Height();
				std::optional<int32> Goal;
				int32 Speed = 0;
				for (EMenuKey Key = EMenuKey::None; Key != EMenuKey::Escape;)
				{
					Move(Goal, Speed);
					Key = Menus.Keys.Take();
					const bool bPageUp = Menus.Input.IsFreeHeld("PageUp");
					if (Menus.Input.IsHeld(EAction::Up) || Menus.Input.IsHeld(EAction::Down))
					{
						Speed = std::clamp(Speed + (Menus.Input.IsHeld(EAction::Up) ? -1 : 1), -Fastest, Fastest);
						Goal.reset();
					}
					else if (bPageUp || Menus.Input.IsFreeHeld("PageDown"))
					{
						const int32 Line = Place / FScoreFloor::PerLine + (bPageUp ? -LinesOfPage : LinesOfPage);
						Goal = std::clamp(Line * FScoreFloor::PerLine, First, Last);
					}
					else if (Menus.Input.IsFreeHeld("SpaceBar"))
					{
						Speed = Speed * 3 / 4;
						Goal.reset();
					}
					Draw();
					co_await FNextStep{};
				}
			}

			TScript<> WriteName(std::size_t Line)
			{
				FHighScores::FLine& Score = Menus.Kept.Scores.Lines[Line];
				Menus.Keys.LetterUse = ELetterUse::Write;
				Menus.Keys.Forget();
				for (EMenuKey Key = EMenuKey::None; Key != EMenuKey::Enter && Key != EMenuKey::Escape; Key = Menus.Keys.Take())
				{
					while (const char Letter = Menus.Keys.TakeLetter())
					{
						const bool bIsLetter = (Letter >= 'A' && Letter <= 'Z') || (Letter >= 'a' && Letter <= 'z') || (Letter >= '0' && Letter <= '9') || Letter == ' ' || Letter == '.';
						if (Letter == FStepInput::Backspace && !Score.Name.empty())
						{
							Score.Name.pop_back();
						}
						else if (bIsLetter && Score.Name.size() < FHighScores::MostLetters)
						{
							Score.Name.push_back(Letter);
						}
						bIsWritten = false;
					}
					Draw(MenuText::EnterName);
					co_await FNextStep{};
				}
				Menus.Keys.LetterUse = ELetterUse::Act;
			}

			int32 Place = Last;

		private:
			static constexpr int32 First = FScoreFloor::PlaceOfLine(0);
			static constexpr int32 Last = FScoreFloor::PlaceOfLine(LastLine);

			void Move(std::optional<int32>& Goal, int32& Speed)
			{
				if (!Goal)
				{
					Place += Speed;
				}
				else if (Place != *Goal)
				{
					const int32 Way = Place < *Goal ? 1 : -1;
					Speed += Way;
					Place += Speed;
					if ((Place - *Goal) * Way > 0)
					{
						Place = *Goal;
						Speed = 0;
						Goal.reset();
					}
				}
				if (Place < First || Place > Last)
				{
					Speed = Place < First ? std::max(Speed, 0) : std::min(Speed, 0);
					Place = std::clamp(Place, First, Last);
				}
			}

			FMenus& Menus;
			FMenuStage& Stage;
			FScoreFloor Floor;
			bool bIsWritten = false;
		};

		constexpr int32 UsualHaste = 0x20;
	}

	TScript<> RunScoresPage(FMenus& Menus)
	{
		constexpr int32 FirstShown = 9;
		FScoresPage Page(Menus);
		for (int32 Line = FirstShown; Line >= 0; --Line)
		{
			const ERoll Roll = co_await Page.RollTo(Line, UsualHaste);
			if (Roll == ERoll::Left)
			{
				co_return;
			}
			if (Roll == ERoll::Taken)
			{
				co_await Page.RollByHand();
				co_return;
			}
		}
	}

	TScript<bool> ShowScoresShortly(FMenus& Menus)
	{
		constexpr int32 StandsFor = 2 * FMenuClock::TicksPerSecond;
		FScoresPage Page(Menus);
		co_await Page.RollTo(0, UsualHaste);
		for (int32 Step = 0; Step < StandsFor; ++Step)
		{
			Page.Draw();
			co_await FNextStep{};
			if (Menus.Keys.Take() == EMenuKey::Escape)
			{
				co_return true;
			}
		}
		co_return false;
	}

	TScript<> EnterScore(FMenus& Menus, int32 Score)
	{
		constexpr int32 GreatHaste = 0x200;
		constexpr int32 Haste = 0x40;
		FScoresPage Page(Menus);
		const std::size_t Line = Menus.Kept.Scores.PlaceOf(Score);
		if (Line >= FHighScores::Count)
		{
			co_await Page.RollTo(0, UsualHaste);
			co_return;
		}
		Menus.Kept.Scores.Insert(Line, {{}, Score});
		co_await Page.RollTo(static_cast<int32>(Line), GreatHaste, MenuText::HighScoresTitle);
		Page.Place = FScoreFloor::PlaceOfLine(static_cast<int32>(Line));
		Page.Draw(MenuText::HighScoresTitle);
		co_await FNextStep{};
		co_await Page.WriteName(Line);
		if (Line > 0)
		{
			co_await Page.RollTo(0, Haste);
		}
		Menus.Kept.KeepScores();
	}
}
