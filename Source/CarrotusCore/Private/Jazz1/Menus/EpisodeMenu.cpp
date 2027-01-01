#include "Jazz1/Menus/EpisodeWindow.h"
#include "Jazz1/Menus/GameChoice.h"
#include "Jazz1/Menus/MessageBoxes.h"

#include <algorithm>
#include <array>
#include <vector>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int32 EpisodeCount = static_cast<int32>(FMenuArt::EpisodeCount);

		/** With two lines more than the original has below it, there is just room for them where the picture stands that much higher. */
		constexpr int32 RaisedForTwo = 11;

		/** All lines from the first to the last, and what they stand for. */
		struct FLines
		{
			/** One of the episodes, or what of FGameChoice lies beyond them. */
			std::vector<int32> Episodes;
			std::vector<FEpisodeLine> Shown;

			int32 Count() const { return static_cast<int32>(Shown.size()); }
			int32 EpisodeAt(int32 Line) const { return Episodes[static_cast<std::size_t>(Line)]; }
			bool IsOpen(int32 Line) const { return Shown[static_cast<std::size_t>(Line)].bIsOpen; }
			/** Nothing for one that is not there. */
			std::optional<int32> LineOf(int32 Episode) const
			{
				const auto Found = std::ranges::find(Episodes, Episode);
				return Found != Episodes.end() ? std::optional(static_cast<int32>(Found - Episodes.begin())) : std::nullopt;
			}

			void Add(int32 Episode, FEpisodeLine Line)
			{
				Episodes.push_back(Episode);
				Shown.push_back(std::move(Line));
			}
		};

		int32 RaisedFor(const FWaysBeyond& Beyond) { return Beyond.Stages != nullptr && Beyond.OtherGames != nullptr ? RaisedForTwo : 0; }

		/** Eleven lines have just room between the window's edges where they lie a little closer than the original's ten. */
		int32 RowOfEleven(int32 Row)
		{
			constexpr int32 First = 36;
			constexpr int32 Last = 174;
			return First + Row * (Last - First) / 10;
		}

		/**
		 * The bonus stages stand beside the others, under the picture, and below them what leads beyond the episodes. What players have
		 * made comes behind the game's own, which move up for it.
		 */
		FLines LinesOf(const FMenuArt& Art, const FWaysBeyond& Beyond)
		{
			FLines Lines;
			const auto Add = [&](std::size_t Episode, int32 X, int32 Y) {
				Lines.Add(static_cast<int32>(Episode), {X, Y, Art.Words.EpisodeKeys.substr(Episode, 1), Art.Words.Episodes[Episode], Art.Episodes[Episode].bIsThere});
			};
			for (std::size_t Episode = 0; Episode < FMenuArt::BonusEpisode; ++Episode)
			{
				const auto Row = static_cast<int32>(Episode);
				Add(Episode, EpisodeLineX, Beyond.More != nullptr ? RowOfEleven(Row) : EpisodeLineY + Row * EpisodeRowHeight);
			}
			if (Beyond.More != nullptr)
			{
				Lines.Add(FGameChoice::More, {EpisodeLineX, RowOfEleven(static_cast<int32>(FMenuArt::BonusEpisode)), "M", "More Episodes"});
			}
			int32 Y = EpisodeLineYBeside - RaisedFor(Beyond);
			Add(FMenuArt::BonusEpisode, EpisodeLineXBeside, Y);
			Y += EpisodeRowHeight;
			if (Beyond.Stages != nullptr)
			{
				Lines.Add(FGameChoice::Stages, {EpisodeLineXBeside, Y, "T", "Stage Select"});
				Y += EpisodeRowHeight;
			}
			if (Beyond.OtherGames != nullptr)
			{
				Lines.Add(FGameChoice::OtherGames, {EpisodeLineXBeside, Y, "O", "Other Games"});
			}
			return Lines;
		}

		/** In the order of the lines. */
		void AddPictures(FEpisodePictures& Pictures, const FLines& Lines, const FWaysBeyond& Beyond)
		{
			for (const int32 Episode : Lines.Episodes)
			{
				switch (Episode)
				{
				case FGameChoice::Stages:
					Pictures.Add(*Beyond.Stages);
					break;
				case FGameChoice::OtherGames:
					Pictures.Add(*Beyond.OtherGames);
					break;
				case FGameChoice::More:
					Pictures.Add(*Beyond.More);
					break;
				default:
					Pictures.AddOwn(static_cast<std::size_t>(Episode));
					break;
				}
			}
		}

		struct FMove
		{
			enum class EKind : uint8
			{
				None,
				By,
				To,
				Back,
				Choose,
				Ending,
			};
			EKind Kind = EKind::None;
			/** So many lines on, or the episode it goes to. */
			int32 Way = 0;
		};

		FMove TakeMove(FMenuKeys& Keys, const FWaysBeyond& Beyond)
		{
			using EKind = FMove::EKind;
			constexpr std::array<uint32, 9> DirectKeys{MenuKey::One | MenuKey::Home, MenuKey::Two, MenuKey::Three, MenuKey::Four,
				MenuKey::Five, MenuKey::Six, MenuKey::A, MenuKey::B, MenuKey::X};
			constexpr int32 EpisodeOfX = 9;
			constexpr int32 EpisodeOfC = 8;

			if (Keys.Take(MenuKey::Down | MenuKey::Right))
			{
				return {EKind::By, 1};
			}
			if (Keys.Take(MenuKey::Up | MenuKey::Left))
			{
				return {EKind::By, -1};
			}
			if (Keys.Take(MenuKey::Escape))
			{
				return {EKind::Back, 0};
			}
			if (Keys.Take(MenuKey::Space | MenuKey::Enter))
			{
				return {EKind::Choose, 0};
			}
			for (std::size_t Index = 0; Index < DirectKeys.size(); ++Index)
			{
				if (Keys.Take(DirectKeys[Index]))
				{
					return {EKind::To, DirectKeys[Index] == MenuKey::X ? EpisodeOfX : static_cast<int32>(Index)};
				}
			}
			// This one the original forgets to take: the picture turns again and again until it is let go.
			if (Keys.IsWaiting(MenuKey::Z))
			{
				return {EKind::To, EpisodeCount - 1};
			}
			if (Keys.Take(MenuKey::C | MenuKey::End))
			{
				return {EKind::To, EpisodeOfC};
			}
			struct FWay
			{
				const FColouredPicture* Picture;
				uint32 Key;
				int32 Episode;
			};
			for (const FWay& Way : {FWay{Beyond.Stages, MenuKey::T, FGameChoice::Stages}, FWay{Beyond.OtherGames, MenuKey::O, FGameChoice::OtherGames}, FWay{Beyond.More, MenuKey::M, FGameChoice::More}})
			{
				if (Way.Picture != nullptr && Keys.Take(Way.Key))
				{
					return {EKind::To, Way.Episode};
				}
			}
			return Keys.Take(MenuKey::Ending) ? FMove{EKind::Ending, 0} : FMove{};
		}

		/** Holiday Hare 95 has none but the last of the numbered ones. */
		int32 FirstChoice(const FMenuArt& Art)
		{
			constexpr std::size_t HolidayHare = 9;
			return !Art.Episodes[0].bIsThere && Art.Episodes[HolidayHare].bIsThere ? static_cast<int32>(HolidayHare) : 0;
		}

		FGameChoice ChoiceOf(const FMenuArt& Art, EDifficulty Difficulty, int32 Episode)
		{
			if (Episode >= EpisodeCount)
			{
				return {Difficulty, Episode};
			}
			const FEpisode Begins = Art.Episodes[static_cast<std::size_t>(Episode)];
			return {Difficulty, Episode, Begins.FirstWorld, Begins.FirstBonusStage};
		}
	}

	std::string EndingOf(int32 Episode)
	{
		constexpr int32 NumberedCount = 9;
		return Episode < NumberedCount ? "ENDE" + std::to_string(Episode + 1) : Episode == NumberedCount ? "ENDEX" : "BONUS";
	}

	TScript<std::optional<FGameChoice>> ChooseEpisode(FMenus& Menus, EDifficulty Difficulty, FWaysBeyond Beyond)
	{
		using EKind = FMove::EKind;
		constexpr int32 EndingFadeSteps = 15;

		FMenuScreen& Screen = Menus.Screen;
		const FLines Lines = LinesOf(Menus.Art, Beyond);
		FEpisodePictures Pictures(Menus, RaisedFor(Beyond));
		AddPictures(Pictures, Lines, Beyond);
		int32 Choice = Lines.LineOf(FirstChoice(Menus.Art)).value_or(0);
		co_await OpenEpisodeWindow(Menus, Menus.Art.Words.EpisodesTitle, Pictures, Choice, [&](FMenuPage& Page) { DrawEpisodeLines(Menus, Page, Lines.Shown, Choice, -1); });

		std::optional<FGameChoice> Decided;
		int32 FadeSteps = 31;
		Menus.Keys.LetterUse = ELetterUse::Episodes;
		for (bool bGoesOn = true; bGoesOn;)
		{
			co_await Screen.MoveBackground(Screen.Shown);
			const FMove Move = TakeMove(Menus.Keys, Beyond);
			const bool bIsOpen = Lines.IsOpen(Choice);
			const int32 Episode = Lines.EpisodeAt(Choice);
			if (Move.Kind == EKind::None)
			{
				continue;
			}
			if (Move.Kind == EKind::Ending && bIsOpen && Episode < EpisodeCount)
			{
				Decided = ChoiceOf(Menus.Art, Difficulty, Episode);
				Decided->bShowsEnding = true;
				FadeSteps = EndingFadeSteps;
				break;
			}
			Menus.Keys.ForgetTouch();
			if (Move.Kind == EKind::By || Move.Kind == EKind::To)
			{
				Menus.Host.StartSound(EMenuSound::Move);
				const int32 Last = Choice;
				Choice = Move.Kind == EKind::To ? Lines.LineOf(Move.Way).value_or(Choice) : (Choice + Move.Way + Lines.Count()) % Lines.Count();
				Screen.TakeOffSnow();
				DrawEpisodeLines(Menus, Screen.Shown, Lines.Shown, Choice, Last);
				co_await Screen.MoveBackground(Screen.Shown);
				co_await Pictures.Turn(Menus, Last, Choice, Move.Kind == EKind::To || Move.Way > 0);
				Screen.TakeOffSnow();
			}
			else if (Move.Kind == EKind::Choose && !bIsOpen && Episode + 1 < EpisodeCount)
			{
				Menus.Host.StartSound(EMenuSound::Choose);
				co_await ShowNotAvailable(Menus);
			}
			else if (Move.Kind != EKind::Ending)
			{
				Menus.Host.StartSound(EMenuSound::Choose);
				if (Move.Kind == EKind::Choose)
				{
					Decided = ChoiceOf(Menus.Art, Difficulty, Episode);
				}
				bGoesOn = false;
			}
		}
		co_await LeaveEpisodeWindow(Menus, FadeSteps);
		Menus.Keys.LetterUse = ELetterUse::Moves;
		co_return Decided;
	}

	TScript<std::optional<FGameChoice>> ChooseGame(FMenus& Menus)
	{
		const std::optional<EDifficulty> Difficulty = co_await ChooseDifficulty(Menus, Menus.Art.Pictures.Difficulties);
		if (!Difficulty)
		{
			co_return std::nullopt;
		}
		co_return co_await ChooseEpisode(Menus, *Difficulty);
	}
}
