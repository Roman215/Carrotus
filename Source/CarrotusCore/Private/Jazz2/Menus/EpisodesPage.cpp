#include "Episodes/EpisodeWays.h"
#include "Guests/OtherEpisodes.h"
#include "Jazz2/Shell/EpisodeList.h"
#include "MenuPages.h"
#include "ScaledPictures.h"
#include "SlidingLine.h"

#include <algorithm>
#include <ranges>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** What the player sees and does on the page. */
		class FEpisodesPage
		{
		public:
			explicit FEpisodesPage(FMenus& InMenus)
				: Menus(InMenus), Stage(InMenus.Stage), Episodes(ReadEpisodes(InMenus.Files, InMenus.Kept)), More(ReadMoreEpisodes(InMenus.Host, EGame::Jazz2)), ChangedAt(Stage.Clock.Ticks() - LongAgo)
			{
				if (!More.empty())
				{
					Beyond.push_back({EBeyond::More, "More Episodes", &More.front().Picture});
				}
				if (const FSeenLevel* const Latest = InMenus.Kept.LatestSeen(); Latest != nullptr && !Episodes.empty())
				{
					ViewOfStages = InMenus.Kept.ViewOf(Latest->Level);
					Beyond.push_back({EBeyond::Stages, "Stage Select", ViewOfStages ? &*ViewOfStages : nullptr});
				}
				if (const std::vector<FOtherEpisode>& Others = InMenus.OtherEpisodes(); !Others.empty())
				{
					Beyond.push_back({EBeyond::OtherGames, "Other Games", &Others.front().Picture});
				}
			}
			FEpisodesPage(const FEpisodesPage&) = delete;
			FEpisodesPage& operator=(const FEpisodesPage&) = delete;

			bool IsEmpty() const { return Count() == 0; }
			/** A line is chosen that leads beyond the episodes, and there is no Current. */
			bool IsBeyond() const { return IsBeyond(Chosen); }
			/** Those that players have made. */
			bool IsAtMore() const { return IsBeyond() && BeyondOf(Chosen).Where == EBeyond::More; }
			const std::vector<FOtherEpisode>& MoreEpisodes() const { return More; }
			bool IsAtStages() const { return IsBeyond() && BeyondOf(Chosen).Where == EBeyond::Stages; }
			const FEpisode& Current() const { return Episodes[static_cast<std::size_t>(Chosen)]; }

			void Draw()
			{
				const int32 Since = Stage.Clock.Ticks() - ChangedAt;
				Stage.BeginPicture();
				DrawPictures(Since);
				Stage.BeginLetters();
				Stage.WriteHeader(Menus.Text(MenuText::ChooseEpisode));
				DrawTitles(Since);
				if (IsOpen())
				{
					Sliding.Reset();
					if (!IsBeyond() && Current().bIsFinished && !IsForChristmas())
					{
						Stage.Write(FTextPlace::Middle(Stage.Width() / 4, Stage.Height() / 32), Menus.Text(MenuText::Finished));
					}
				}
				else if (const std::optional<int32> Aside = Sliding.Step(Stage.OnScreen().Window.Width))
				{
					constexpr int32 AboveEdge = 32;
					FLetters(Stage.OnScreen(), EFont::MenuLarge, Stage.NextKey()).Write(FTextPlace::Middle(*Aside, Stage.Height() - AboveEdge), Menus.Text(MenuText::EpisodeLocked));
				}
				Stage.EndLetters();
				Stage.EndPicture({LogoLamp, Stage.LampAt(Stage.Width() / 4, TitleY(Chosen), FMenuLamp::EKind::Bar, 3)});
			}

			void Move(EMenuKey Key)
			{
				if (Key == EMenuKey::Up || Key == EMenuKey::Down)
				{
					Before = std::exchange(Chosen, LineAfter(Key, Chosen, Count()));
					ChangedAt = Stage.Clock.LastPicture();
					Sliding.Reset();
				}
			}

			/** Whoever knows the word may play them all. */
			void Type(char Letter)
			{
				const std::string& Word = Menus.Files.Tables.EpisodeWord;
				if (Letter == FStepInput::Backspace)
				{
					Typed.resize(std::max<std::size_t>(Typed.size(), 1) - 1);
				}
				else if (Letter >= 'a' && Letter <= 'z' && Typed.size() < Word.size())
				{
					Typed.push_back(Letter);
					if (Typed == Word)
					{
						std::ranges::fill(Episodes | std::views::transform(&FEpisode::bIsFinished), true);
					}
				}
			}

			bool IsOpen() const { return IsBeyond() || Carrotus::Jazz2::IsOpen(Episodes, static_cast<std::size_t>(Chosen)); }

		private:
			static constexpr int32 LongAgo = 0x40;
			static constexpr int32 SmallTitle = AsPainted / 2;

			enum class EBeyond : uint8
			{
				More,
				Stages,
				OtherGames,
			};
			struct FBeyond
			{
				EBeyond Where;
				std::string_view Title;
				/** There may be none. */
				const FColouredPicture* Picture;
			};

			int32 Count() const { return static_cast<int32>(Episodes.size() + Beyond.size()); }
			bool IsBeyond(int32 Index) const { return Index >= static_cast<int32>(Episodes.size()); }
			const FBeyond& BeyondOf(int32 Index) const { return Beyond[static_cast<std::size_t>(Index) - Episodes.size()]; }
			bool IsForChristmas() const { return Menus.Files.Tables.bIsForChristmas; }
			int32 TitleY(int32 Index) const
			{
				const int32 Height = Stage.Height();
				if (!IsForChristmas())
				{
					return Height / 4 + Index * (Height / (Count() + 3));
				}
				// These titles are large, and the lower half has room for three.
				return Count() <= 3 ? Height / 2 + Index * (Height / 5) : Height * 9 / 20 + Index * (Height * 9 / 20 / (Count() - 1));
			}

			void ShowPicture(int32 Index, int32 Y, int32 Zoom) const
			{
				const int32 X = Stage.Width() * 3 / 4;
				if (IsBeyond(Index))
				{
					if (const FColouredPicture* const Picture = BeyondOf(Index).Picture)
					{
						ShowScaled(Stage.OnPage(), *Picture, X, Y, Zoom);
					}
					return;
				}
				ShowScaled(Stage.OnPage(), Episodes[static_cast<std::size_t>(Index)].Content.Picture, X, Y, Zoom);
			}

			void DrawPictures(int32 Since) const
			{
				constexpr int32 AboveMiddle = 8;
				const auto Show = [this](int32 Index) { return [this, Index](int32 Y, int32 Zoom) { ShowPicture(Index, Y, Zoom); }; };
				ShowChange(Since, Stage.Height() / 2 - AboveMiddle, Show(Before), Show(Chosen));
			}

			/** These titles are no pictures, but are written. */
			void WriteBeyond(int32 Index) const
			{
				const std::string_view Title = BeyondOf(Index).Title;
				const FTextPlace Place = FTextPlace::Middle(-Stage.Width() / 4, TitleY(Index));
				if (Index == Chosen)
				{
					Stage.WriteChosen(Place, "#" + std::string(Title));
				}
				else
				{
					Stage.WriteGrey(Place, Title);
				}
			}

			void ShowTitle(int32 Index, int32 TwiceZoom) const
			{
				constexpr int32 LitFrom = 0xc0;
				if (IsBeyond(Index))
				{
					WriteBeyond(Index);
					return;
				}
				const FEpisodeFile& Episode = Episodes[static_cast<std::size_t>(Index)].Content;
				ShowScaled(Stage.OnPage(), TwiceZoom < LitFrom ? Episode.TitleUnlit : Episode.Title, Stage.Width() / 4, TitleY(Index), TwiceZoom / 2);
			}

			void DrawTitles(int32 Since) const
			{
				constexpr int32 GrowsFor = 0x10;
				constexpr int32 Grown = 2 * AsPainted;
				const int32 Growth = Since <= GrowsFor ? Since * Since / 2 : AsPainted;
				const bool bGrows = Growth < AsPainted - 1;
				for (int32 Index = 0; Index < Count(); ++Index)
				{
					if (Index != Chosen)
					{
						ShowTitle(Index, bGrows && Index == Before ? Grown - Growth : 2 * SmallTitle);
					}
				}
				ShowTitle(Chosen, bGrows ? 2 * SmallTitle + Growth : Grown);
			}

			FMenus& Menus;
			FMenuStage& Stage;
			std::vector<FEpisode> Episodes;
			std::vector<FOtherEpisode> More;
			std::optional<FColouredPicture> ViewOfStages;
			std::vector<FBeyond> Beyond;
			int32 Chosen = 0;
			int32 Before = 0;
			int32 ChangedAt = 0;
			FSlidingLine Sliding;
			std::string Typed;
		};
	}

	namespace
	{
		/** One of another game's, or that a player has made, which may be played as this game. */
		TScript<std::optional<FChosenEpisode>> ChooseAmong(FMenus& Menus, const std::vector<FOtherEpisode>& Episodes)
		{
			const std::optional<std::size_t> Place = co_await ChooseOtherEpisode(Menus, Episodes);
			if (!Place)
			{
				co_return std::nullopt;
			}
			const FOtherEpisode& Chosen = Episodes[*Place];
			if (Chosen.Game != Menus.Files.Edition)
			{
				co_return FChosenEpisode{.File = Chosen.Key, .OtherGame = Chosen.Game};
			}
			const std::optional<Episodes::FOwnEpisode> Own = Menus.Files.OwnEpisode(Chosen.Key);
			co_return Own ? std::optional(FChosenEpisode{.File = Chosen.Key, .Level = Episodes::NameOf(*Own, Own->FirstLevel())}) : std::nullopt;
		}
	}

	TScript<std::optional<FChosenEpisode>> ChooseEpisode(FMenus& Menus)
	{
		std::optional<FEpisodesPage> Page(std::in_place, Menus);
		if (Page->IsEmpty())
		{
			co_return std::nullopt;
		}
		Menus.Stage.BeginPage();
		Menus.Keys.ForgetLetters();
		while (true)
		{
			Page->Draw();
			co_await FNextStep{};
			while (const char Letter = Menus.Keys.TakeLetter())
			{
				Page->Type(Letter);
			}
			const EMenuKey Key = Menus.TakeKey();
			Page->Move(Key);
			if (Key == EMenuKey::Escape)
			{
				co_return std::nullopt;
			}
			if (Key != EMenuKey::Enter || !Page->IsOpen())
			{
				continue;
			}
			if (Page->IsAtStages())
			{
				if (std::optional<FChosenEpisode> Stage = co_await ChooseStage(Menus))
				{
					co_return Stage;
				}
			}
			else if (Page->IsBeyond())
			{
				if (std::optional<FChosenEpisode> Episode = co_await ChooseAmong(Menus, Page->IsAtMore() ? Page->MoreEpisodes() : Menus.OtherEpisodes()))
				{
					co_return Episode;
				}
			}
			else if (!Page->Current().bIsHome)
			{
				co_return FChosenEpisode{.File = Page->Current().File, .Level = Page->Current().Content.FirstLevel};
			}
			else if (const std::optional<std::string> Level = co_await ChooseOwnLevel(Menus))
			{
				co_return FChosenEpisode{.Level = *Level};
			}
			Page.emplace(Menus);
			Menus.Stage.BeginPage();
		}
	}
}
