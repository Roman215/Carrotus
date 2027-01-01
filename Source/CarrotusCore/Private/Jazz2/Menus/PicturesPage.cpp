#include "PicturesPage.h"

#include "Episodes/EpisodeWays.h"

#include "ScaledPictures.h"
#include "SlidingLine.h"

#include <algorithm>
#include <span>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 SeenLines = 6;

		class FPicturesPage
		{
		public:
			FPicturesPage(FMenus& InMenus, std::string_view InHeader, std::span<const FPictureLine> InLines, std::size_t InChosen)
				: Menus(InMenus), Stage(InMenus.Stage), Header(InHeader), Lines(InLines), Chosen(static_cast<int32>(InChosen)), Before(Chosen), First(std::max(Chosen - SeenLines + 1, 0)),
				  ChangedAt(Stage.Clock.Ticks() - LongAgo)
			{
			}

			std::size_t Place() const { return static_cast<std::size_t>(Chosen); }
			bool IsOpen() const { return !Lines[Place()].bIsLocked; }

			void Draw()
			{
				constexpr int32 AboveMiddle = 8;
				constexpr int32 AboveEdge = 32;
				Stage.BeginPicture();
				const auto Show = [this](int32 Index) { return [this, Index](int32 Y, int32 Zoom) { ShowPicture(Index, Y, Zoom); }; };
				ShowChange(Stage.Clock.Ticks() - ChangedAt, Stage.Height() / 2 - AboveMiddle, Show(Before), Show(Chosen));
				Stage.BeginLetters();
				Stage.WriteHeader(Header);
				Stage.WriteHeadline(Lines[Place()].Of);
				for (int32 Index = First; Index < std::min(First + SeenLines, Count()); ++Index)
				{
					DrawLine(Index);
				}
				if (IsOpen())
				{
					Sliding.Reset();
				}
				else if (const std::optional<int32> Aside = Sliding.Step(Stage.OnScreen().Window.Width))
				{
					FLetters(Stage.OnScreen(), EFont::MenuLarge, Stage.NextKey()).Write(FTextPlace::Middle(*Aside, Stage.Height() - AboveEdge), Menus.Text(MenuText::EpisodeLocked));
				}
				Stage.EndLetters();
				Stage.EndPicture({LogoLamp, Stage.LampAt(Stage.Width() / 4, RowOf(Chosen), FMenuLamp::EKind::Bar, 3)});
			}

			void Move(EMenuKey Key)
			{
				if (const int32 Next = NextFor(Key); Next != Chosen)
				{
					Before = std::exchange(Chosen, Next);
					First = std::clamp(First, std::max(Chosen - SeenLines + 1, 0), Chosen);
					ChangedAt = Stage.Clock.LastPicture();
					Sliding.Reset();
				}
			}

		private:
			static constexpr int32 LongAgo = 0x40;

			int32 Count() const { return static_cast<int32>(Lines.size()); }
			/** Below the sign that hangs from the game's name, which stands at the window's edge and so beside a page of any width. */
			int32 RowOf(int32 Index) const { return Stage.Height() * 15 / 32 + (Index - First) * (Stage.Height() / 13); }
			bool AreOfOne(int32 A, int32 B) const { return Lines[static_cast<std::size_t>(A)].Of == Lines[static_cast<std::size_t>(B)].Of; }

			/** Sideways the way leads to the first of those that belong together: of the next, of these or of the ones before. */
			int32 NextFor(EMenuKey Key) const
			{
				int32 Line = Chosen;
				switch (Key)
				{
				case EMenuKey::Up:
				case EMenuKey::Down:
					return LineAfter(Key, Chosen, Count());
				case EMenuKey::Home:
					return 0;
				case EMenuKey::End:
					return Count() - 1;
				case EMenuKey::PageUp:
					return std::max(Chosen - SeenLines, 0);
				case EMenuKey::PageDown:
					return std::min(Chosen + SeenLines, Count() - 1);
				case EMenuKey::Right:
					while (Line < Count() && AreOfOne(Line, Chosen))
					{
						++Line;
					}
					return Line < Count() ? Line : Chosen;
				case EMenuKey::Left:
					Line = std::max(Chosen - 1, 0);
					while (Line > 0 && AreOfOne(Line - 1, Line))
					{
						--Line;
					}
					return Line;
				default:
					return Chosen;
				}
			}

			void ShowPicture(int32 Index, int32 Y, int32 Zoom) const
			{
				if (const FColouredPicture* const Picture = Lines[static_cast<std::size_t>(Index)].Picture)
				{
					ShowScaled(Stage.OnPage(), *Picture, Stage.Width() * 3 / 4, Y, Zoom);
				}
			}

			void DrawLine(int32 Index)
			{
				const FPictureLine& Line = Lines[static_cast<std::size_t>(Index)];
				const FTextPlace Place = FTextPlace::Left(Stage.Width() / 16, RowOf(Index));
				if (Line.bIsLocked && Index != Chosen)
				{
					Stage.WriteGrey(Place, Line.Name);
				}
				else
				{
					Stage.WriteLine(Place, (Index == Chosen ? "#" : "") + Line.Name, Index == Chosen, FMenuStage::Gentle);
				}
			}

			FMenus& Menus;
			FMenuStage& Stage;
			std::string_view Header;
			std::span<const FPictureLine> Lines;
			int32 Chosen;
			int32 Before;
			/** The first that is seen. */
			int32 First;
			int32 ChangedAt = 0;
			FSlidingLine Sliding;
		};
	}

	TScript<std::optional<std::size_t>> ChoosePicture(FMenus& Menus, std::string Header, std::vector<FPictureLine> Lines, std::size_t First)
	{
		FPicturesPage Page(Menus, Header, Lines, First);
		Menus.Stage.BeginPage();
		while (true)
		{
			Page.Draw();
			co_await FNextStep{};
			const EMenuKey Key = Menus.TakeKey(true);
			Page.Move(Key);
			if (Key == EMenuKey::Escape)
			{
				co_return std::nullopt;
			}
			if (Key == EMenuKey::Enter && Page.IsOpen())
			{
				co_return Page.Place();
			}
		}
	}

	TScript<std::optional<std::size_t>> ChooseOtherEpisode(FMenus& Menus, const std::vector<FOtherEpisode>& Episodes)
	{
		std::vector<FPictureLine> Lines;
		for (const FOtherEpisode& Episode : Episodes)
		{
			const std::string By = Episode.Author.empty() ? std::string() : "by " + Episode.Author;
			Lines.push_back({Episode.Name, Episodes::IsOwn(Episode.Key) ? By : std::string(EditionOf(Episode.Game).Title), &Episode.Picture, Episode.bIsLocked});
		}
		return ChoosePicture(Menus, Menus.Text(MenuText::ChooseEpisode), std::move(Lines));
	}
}
