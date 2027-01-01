#include "CardPictures.h"
#include "FirstJazzName.h"
#include "MenuPages.h"
#include "ScaledPictures.h"

#include <algorithm>
#include <span>
#include <vector>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** One of the rabbits, or by its number a character of the player's. */
		struct FCandidate
		{
			int32 Character = 0;
			int32 Own = 0;
		};

		/** The last picture of a rabbit that is not chosen. */
		constexpr int32 TurnedAway = 9;
		constexpr int32 FullLight = 32;
		constexpr int32 DarkerEach = 2;

		std::vector<FCandidate> CandidatesFor(const FMenus& Menus)
		{
			std::vector<FCandidate> All{{Character::Jazz}, {Character::Spaz}, {Character::Lori}};
			if (Menus.Stage.HasFirstJazz())
			{
				All.push_back({Character::FirstJazz});
			}
			for (int32 Own = 1; Own <= Menus.Own.Count(); ++Own)
			{
				All.push_back({0, Own});
			}
			return All;
		}

		/** He has one picture that is meant for this, which gets darker as the others turn away. */
		void DrawFirstJazz(FMenuStage& Stage, int32 X, int32 Zoom, int32 Away)
		{
			constexpr int32 WithWeapon = 1;
			if (FFrameItem* const Item = ShowScaled(Stage.OnPage(), Stage.FrameOfFirstJazz(FFirstJazz::Portraits, WithWeapon), X, Stage.Height() * 3 / 4, Zoom))
			{
				Item->Ink.Colours = Stage.OnPage().Colours.Find(EColours::FirstJazzPortrait, FullLight - Away * DarkerEach);
			}
		}

		/** Who turns away is Away pictures from facing the player. */
		void DrawOwn(FMenuStage& Stage, const FCard& Card, int32 X, int32 Zoom, int32 Away)
		{
			const int32 Y = Stage.Height() * 3 / 4;
			if (Card.Turning.Pictures.size() > 1)
			{
				ShowCard(Stage.OnPage(), Card, Card.Turning, std::min(Away, static_cast<int32>(Card.Turning.Pictures.size()) - 1), X, Y, Zoom);
			}
			else
			{
				ShowCard(Stage.OnPage(), Card, Card.Turning, 0, X, Y, Zoom, FullLight - Away * DarkerEach);
			}
		}

		void Draw(FMenus& Menus, std::span<const FCandidate> Candidates, int32 Before, int32 Chosen, int32 Since)
		{
			constexpr int32 MostSeen = 5;
			constexpr int32 AboveSeventh = 4;
			FMenuStage& Stage = Menus.Stage;
			const int32 Turned = std::min(Since, TurnedAway);
			const int32 NameY = Stage.Height() * 7 / 8 - AboveSeventh;
			Stage.BeginPicture();
			Stage.BeginLetters();
			Stage.WriteHeader(Menus.Text(MenuText::ChooseCharacter));
			const auto All = static_cast<int32>(Candidates.size());
			const int32 Count = std::min(All, MostSeen);
			const int32 First = std::clamp(Chosen - Count / 2, 0, All - Count);
			const int32 Apart = Stage.Width() / (Count + 1);
			// Three are as far apart as a third of the page is high; more may have less room.
			const int32 Zoom = std::min(AsPainted, AsPainted * Apart / (Stage.Height() / 3));
			for (int32 Index = First; Index < First + Count; ++Index)
			{
				const FCandidate& Candidate = Candidates[static_cast<std::size_t>(Index)];
				const int32 X = Apart * (Index - First + 1);
				const int32 Away = Index == Chosen ? TurnedAway - Turned : Index == Before ? Turned : TurnedAway;
				const int32 Dark = std::min(Away / 2, DarkestName);
				if (Candidate.Own != 0)
				{
					const FCard& Card = Menus.Own.CardOf(Candidate.Own);
					DrawOwn(Stage, Card, X, Zoom, Away);
					ShowCardName(Stage, Card, X, NameY, Zoom, Dark, Apart - Apart / 8);
					continue;
				}
				if (Candidate.Character == Character::FirstJazz)
				{
					DrawFirstJazz(Stage, X, Zoom, Away);
					ShowFirstJazzName(Stage, X, NameY, Zoom, Dark);
					continue;
				}
				const FMenuPictures Its = *MenuPicturesOf(Candidate.Character);
				ShowScaled(Stage.OnPage(), Stage.FrameOf(Its.Turning, Its.bTurnsBack ? TurnedAway - Away : Away), X, Stage.Height() * 3 / 4, Zoom);
				ShowScaled(Stage.OnPage(), Stage.FrameOf(Its.Name, Its.bNameRunsBack ? DarkestName - Dark : Dark), X, NameY, Zoom);
			}
			if (First > 0)
			{
				Stage.Write(FTextPlace::Left(0, Stage.Height() / 2), "<");
			}
			if (First + Count < All)
			{
				Stage.Write(FTextPlace::Right(0, Stage.Height() / 2), ">");
			}
			Stage.EndLetters();
			Stage.EndPicture({LogoLamp, Stage.LampAt(Apart * (Chosen - First + 1), NameY)});
		}
	}

	TScript<std::optional<FWho>> ChooseCharacter(FMenus& Menus)
	{
		constexpr int32 TicksPerPicture = 5;
		const std::vector<FCandidate> Candidates = CandidatesFor(Menus);
		int32 Chosen = 0;
		int32 Before = 1;
		// They stand still when the page opens.
		int32 ChangedAt = Menus.Stage.Clock.Ticks() - TicksPerPicture * TurnedAway;
		Menus.Stage.BeginPage();
		while (true)
		{
			Draw(Menus, Candidates, Before, Chosen, (Menus.Stage.Clock.Ticks() - ChangedAt) / TicksPerPicture);
			co_await FNextStep{};
			const EMenuKey Key = Menus.TakeKey(true);
			if (const int32 Next = SideAfter(Key, Chosen, static_cast<int32>(Candidates.size())); Next != Chosen)
			{
				Before = std::exchange(Chosen, Next);
				ChangedAt = Menus.Stage.Clock.LastPicture();
			}
			if (Key == EMenuKey::Escape)
			{
				co_return std::nullopt;
			}
			if (Key == EMenuKey::Enter)
			{
				const auto [Character, Own] = Candidates[static_cast<std::size_t>(Chosen)];
				co_return Own != 0 ? Menus.WhoIs(Own) : FWho{Character, {}};
			}
		}
	}
}
