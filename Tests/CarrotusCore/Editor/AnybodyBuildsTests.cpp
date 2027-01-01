#include "Editor/EditorShell.h"
#include "Episodes/LevelBuild.h"
#include "Episodes/OwnEpisode.h"
#include "Presentation/FrameLayout.h"
#include "Support/PlayerGames.h"
#include "Support/StrewnEpisodes.h"
#include "Support/VisitRun.h"
#include "Support/XorShift32.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <array>
#include <cstdio>
#include <format>
#include <optional>
#include <random>

using namespace Carrotus;

namespace
{
	constexpr std::array<FDisplaySize, 6> Windows{{{853, 480}, {1280, 720}, {1280, 800}, {1920, 1080}, {640, 480}, {2560, 720}}};

	/** Somebody with a mouse and a keyboard who makes episodes of whatever comes to hand, and tries them. */
	class FBuilder
	{
	public:
		FBuilder(uint32 Seed, const std::string& Folder) : Dice(Seed * 0x9e3779b9u | 1u), Files(Folder), Host(Tests::HostOf(EEdition::Jazz1))
		{
			Host.Player = Files.Path;
			Home = Any(2) == 0 ? EEdition::Jazz1 : EEdition::Jazz2;
			Tests::WriteStrewn(Files, "First", AnyOf(Tests::FirstModels), Dice);
			Tests::WriteStrewn(Files, "Second", AnyOf(Tests::SecondModels), Dice);
			Open({Home, {}});
			// Right into one of the two, so that all of them build something.
			Run->Game->SetArea(Windows.front());
			Run->Step(5);
			Run->Click({Any(2) == 0 ? 300 : 500, 100});
			Run->Click({280, 45});
			Run->Game->SetArea(Window);
		}

		void Build(int32 Steps)
		{
			std::vector<int16> Sound(IGameShell::SoundRate / 70 * 2);
			for (int32 Step = 0; Step < Steps; ++Step)
			{
				INFO(std::format("step {} {}", Step, bTries ? "in a level" : "in the editor"));
				bTries ? Play() : Work();
				Run->Step();
				if (Run->Game->Failure())
				{
					FAIL(Run->Game->Failure()->Message);
				}
				Run->Game->RenderSound(Sound);
				Look();
				if (Host.WentTo)
				{
					GoOver(*std::exchange(Host.WentTo, std::nullopt));
				}
			}
			Release();
			// Whatever is open is written once it is left.
			for (int32 Left = 0; Left < 8 && !bTries; ++Left)
			{
				Run->Tap("Escape");
			}
		}

		/** All that there is now is as good as what a player writes with care. */
		void CheckFiles()
		{
			const auto Others = [this](EEdition Edition) { return Host.Installed(Edition); };
			for (const Episodes::FOwnEpisode& Episode : Episodes::FindEpisodes(Files.Path, {}))
			{
				for (const Episodes::FOwnWorld& World : Episode.Worlds)
				{
					for (const std::string& Key : World.Levels)
					{
						CAPTURE(Episode.Key, Key);
						const TResult<Episodes::FLevelText> Text = Episode.ReadLevel(Key);
						const std::optional<Episodes::FLevelHead> Head = Episode.HeadOf(Key);
						REQUIRE(Text);
						REQUIRE(Head);
						const FGameFolder Folder(Host.Installed(Head->Model.Edition)->Folder());
						if (EditionOf(Head->Model.Edition).Game == EGame::Jazz1)
						{
							REQUIRE(Episodes::BuildFirst(Folder, Text.Value(), Others));
						}
						else
						{
							REQUIRE(Episodes::BuildSecond(Folder, Text.Value(), {}, Others));
						}
						++Levels;
					}
				}
			}
		}

		int32 Tries = 0;
		int32 StepsInPlay = 0;
		int32 Levels = 0;

	private:
		uint32 Any(uint32 Count) { return Dice.Below(Count); }
		template <typename TList>
		std::string AnyOf(const TList& List) { return std::string(List[Any(static_cast<uint32>(std::size(List)))]); }

		void Open(const FEditorEntry& Entry)
		{
			Release();
			Run.emplace(Editor::FEditorShell::Open(Host, Entry), Host);
			Run->Game->SetArea(Window);
			bTries = false;
		}

		void GoOver(const FGameEntry& Entry)
		{
			if (Entry.Editor)
			{
				Open(*Entry.Editor);
				return;
			}
			if (!Entry.Visit)
			{
				// Back in the menus, and in again.
				Open({Home, {}});
				return;
			}
			Release();
			Run.reset();
			Run.emplace(Tests::Enter(Host, Entry));
			Run->Game->SetArea(Window);
			bTries = true;
			StepsLeft = 200 + static_cast<int32>(Any(1500));
			++Tries;
		}

		void Release()
		{
			if (!Held.empty() && Run)
			{
				Run->Release(Held);
			}
			if (bControl && Run)
			{
				Run->Release("LeftControl");
			}
			Held.clear();
			bControl = false;
			HeldFor = 0;
		}

		void Hold(std::string Key, int32 Steps)
		{
			Held = std::move(Key);
			HeldFor = Steps;
			Run->Press(Held);
		}

		/** In the level, beside it, along the top, or where windows are. */
		FPointerPlace AnyPlace()
		{
			const auto Within = [this](int32 From, int32 To) { return From + static_cast<int32>(Any(static_cast<uint32>(To - From))); };
			switch (Any(6))
			{
			case 0:
			case 1:
				return {Within(0, Window.Width * 6 / 10), Within(Window.Height / 16, Window.Height)};
			case 2:
			case 3:
				return {Within(Window.Width * 6 / 10, Window.Width), Within(Window.Height / 16, Window.Height)};
			case 4:
				return {Within(0, Window.Width), Within(0, Window.Height / 16)};
			default:
				return {Within(Window.Width / 4, Window.Width * 3 / 4), Within(Window.Height / 6, Window.Height * 5 / 6)};
			}
		}

		void Work()
		{
			if (HeldFor > 0)
			{
				if (Any(3) == 0)
				{
					At.X = std::clamp(At.X + static_cast<int32>(Any(61)) - 30, 0, Window.Width - 1);
					At.Y = std::clamp(At.Y + static_cast<int32>(Any(61)) - 30, 0, Window.Height - 1);
					Run->PointAt(At);
				}
				if (--HeldFor == 0)
				{
					Release();
				}
				return;
			}
			if (Any(400) == 0)
			{
				Window = Windows[Any(static_cast<uint32>(Windows.size()))];
				Run->Game->SetArea(Window);
			}
			static constexpr std::array<std::string_view, 24> Shortcuts{"Tab", "Tab", "Tab", "B", "B", "E", "F", "R", "I", "S", "S", "H", "G", "M", "Delete", "Equals", "Hyphen", "Up", "Down", "Left", "Right", "MouseScrollUp",
				"MouseScrollDown", "Enter"};
			static constexpr std::array<std::string_view, 7> WithControl{"Z", "Z", "Z", "Y", "C", "X", "MouseScrollUp"};
			static constexpr std::array<std::string_view, 10> Words{"Medivo", "Diamondus", "Jazz Jackrabbit 2", "Tube", "7", "300", "0", "This level", "A Name", "castle"};
			switch (Any(16))
			{
			case 0:
				At = AnyPlace();
				Run->PointAt(At);
				Hold("RightMouseButton", 1 + static_cast<int32>(Any(30)));
				break;
			case 1:
				Hold("MiddleMouseButton", 1 + static_cast<int32>(Any(30)));
				break;
			case 2:
			case 3:
				Hold(AnyOf(Shortcuts), 1 + static_cast<int32>(Any(10)));
				break;
			case 4:
				bControl = true;
				Run->Press("LeftControl");
				Hold(AnyOf(WithControl), 4);
				break;
			case 5:
				Run->Type(AnyOf(Words));
				Run->Step(2);
				Hold("Enter", 4);
				break;
			case 6:
				Any(3) == 0 ? Hold("F5", 4) : void();
				break;
			case 7:
				Any(8) == 0 ? Hold("Escape", 4) : void();
				break;
			default:
				At = AnyPlace();
				Run->PointAt(At);
				Hold("LeftMouseButton", 1 + static_cast<int32>(Any(Any(3) == 0 ? 40 : 4)));
				break;
			}
		}

		void Play()
		{
			StepsInPlay += Run->Game->IsPlaying() ? 1 : 0;
			if (HeldFor > 0 && --HeldFor > 0)
			{
				return;
			}
			Release();
			if (--StepsLeft <= 0)
			{
				Hold("F5", 4);
				return;
			}
			static constexpr std::array<std::string_view, 12> InPlay{"Right", "Right", "Right", "Right", "Left", "Up", "Down", "LeftAlt", "LeftAlt", "SpaceBar", "SpaceBar", "LeftShift"};
			HeldFor = 1 + static_cast<int32>(Any(40));
			StepsLeft -= HeldFor;
			Hold(AnyOf(InPlay), HeldFor);
		}

		/** What is shown lies on the display. */
		void Look()
		{
			IGameShell& Game = *Run->Game;
			Game.Prepare(1.0);
			const FFrame& Frame = Game.Latest();
			const FPixelScale Scale = Game.Scale();
			Layout.LayOut(Frame, Game.Previous(), 1.0, Game.Sheet(), Scale);
			const FBox Whole{0, 0, Frame.Width * Scale.X, Frame.Height * Scale.Y};
			const bool bAllInside = std::ranges::all_of(Layout.AllQuads(), [&](const FFrameQuad& Quad) { return Common(Quad.Box, Whole) == Quad.Box; });
			REQUIRE(bAllInside);
			if (Any(300) == 0)
			{
				Run->OnDisplay();
			}
		}

		Tests::FXorShift32 Dice;
		Tests::FScratchFolder Files;
		Tests::FMadeUpHost Host;
		EEdition Home = EEdition::Jazz1;
		FDisplaySize Window = Windows.front();
		std::optional<Tests::FShellRun> Run;
		FFrameLayout Layout;
		FPointerPlace At;
		std::string Held;
		int32 HeldFor = 0;
		bool bControl = false;
		/** A level is tried, for so many steps more. */
		bool bTries = false;
		int32 StepsLeft = 0;
	};

	/** One that no other run of the tests writes to. */
	std::string AnyFolder() { return std::format("AnybodyBuilds{}", std::random_device{}()); }
}

TEST_CASE("Whatever anybody does in the editor, it goes on, and what they made can be played", "[Editor][Anybody]")
{
	if (!Tests::HasAllGames())
	{
		SKIP("not all games were found");
	}
	constexpr uint32 People = 12;
	constexpr int32 Steps = 6000;
	int32 Tries = 0;
	int32 Levels = 0;
	const std::string Folder = AnyFolder();
	for (uint32 Seed = 1; Seed <= People; ++Seed)
	{
		CAPTURE(Seed);
		FBuilder Somebody(Seed, Folder);
		Somebody.Build(Steps);
		Somebody.CheckFiles();
		Tries += Somebody.Tries;
		Levels += Somebody.Levels;
	}
	CHECK(Tries > static_cast<int32>(People));
	CHECK(Levels >= static_cast<int32>(People) * 2);
}

TEST_CASE("Many more people build, the first of them by --rng-seed", "[.][ManyBuilders]")
{
	REQUIRE(Tests::HasAllGames());
	constexpr uint32 People = 200;
	constexpr int32 Steps = 20000;
	const uint32 First = Catch::rngSeed();
	const std::string Folder = AnyFolder();
	for (uint32 Seed = First; Seed < First + People; ++Seed)
	{
		CAPTURE(Seed);
		// Told before they begin, so that it is known who brought the program down.
		std::fputs(std::format("{}: ", Seed).c_str(), stderr);
		FBuilder Somebody(Seed, Folder);
		Somebody.Build(Steps);
		Somebody.CheckFiles();
		std::fputs(std::format("{} steps in play in {} tries, {} levels at the end\n", Somebody.StepsInPlay, Somebody.Tries, Somebody.Levels).c_str(), stderr);
	}
}
