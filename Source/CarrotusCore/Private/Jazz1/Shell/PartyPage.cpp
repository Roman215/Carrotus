#include "Scripts.h"

#include "OptionWindow.h"
#include "Shell/PartyControls.h"

#include <algorithm>
#include <span>

namespace Carrotus::Jazz1
{
	namespace
	{
		std::string NameOf(EControlSet Set)
		{
			const int32 Controller = static_cast<int32>(Set) - static_cast<int32>(EControlSet::FirstController);
			return Set == EControlSet::Keyboard ? "Keyboard" : Set == EControlSet::SecondKeyboard ? "Keyboard 2" : "Controller " + std::to_string(Controller + 1);
		}

		/** The set after a player's, or the one before, that nobody before them has. */
		EControlSet TurnedFrom(std::span<const EControlSet> Now, const std::vector<EControlSet>& There, std::size_t Player, int32 By)
		{
			const auto Count = static_cast<int32>(There.size());
			const std::span<const EControlSet> Before = Now.first(Player);
			auto Place = static_cast<int32>(std::ranges::find(There, Now[Player]) - There.begin());
			do
			{
				Place = (Place + By + Count) % Count;
			} while (std::ranges::find(Before, There[static_cast<std::size_t>(Place)]) != Before.end());
			return There[static_cast<std::size_t>(Place)];
		}

		class FPartyPage
		{
		public:
			explicit FPartyPage(FShellParts& InShell) : Shell(InShell), Party(InShell.LastParty) {}

			TScript<std::optional<FParty>> Run()
			{
				int32 Player = 0;
				while (Player >= 0 && Player < Party.Count)
				{
					bIsChosen = false;
					co_await RunOptionPage(Shell, Player == 0 ? "select character" : "player " + std::to_string(Player + 1), [this, Player] { return LinesFor(Player); });
					Player += bIsChosen ? 1 : -1;
				}
				if (Player < 0)
				{
					co_return std::nullopt;
				}
				Shell.LastParty = Party;
				co_return Party;
			}

		private:
			/** Everybody needs something of their own to play with. */
			int32 Most() const { return std::min(static_cast<int32>(ControlsThere(Shell.Host).size()), FParty::Most); }

			std::vector<EControlSet> Controls() const { return ControlsOf(Shell.Host.Settings().SecondGame, Shell.Host, Party.Count); }

			void Choose(int32 Player, EControlSet Set)
			{
				FPlayerSettings Settings = Shell.Host.Settings();
				ChooseControls(Settings.SecondGame, Shell.Host, Party.Count, Player, Set);
				if (Settings != Shell.Host.Settings())
				{
					Shell.Host.ChangeSettings(Settings);
				}
			}

			void TurnControls(int32 Player, int32 By)
			{
				Choose(Player, TurnedFrom(Controls(), ControlsThere(Shell.Host), static_cast<std::size_t>(Player), By));
			}

			/** Whoever presses a button of a controller has it in their hands. */
			void PressControls(int32 Player)
			{
				if (const std::optional<EControlSet> Pressed = PressedFor(Controls(), Player, Shell.Input.LatestController()))
				{
					Choose(Player, *Pressed);
				}
				else
				{
					TurnControls(Player, 1);
				}
			}

			FOption Hero(std::string Name, int32 Player, EHero Who, std::string Own = {})
			{
				return {std::move(Name), {},
					[this, Player, Who, Own = std::move(Own)](int32)
					{
						Party.Of(Player) = Who;
						Party.Own[static_cast<std::size_t>(Player)] = Own;
						bIsChosen = true;
					},
					{}, true};
			}

			std::vector<FOption> LinesFor(int32 Player)
			{
				// A controller may have come or gone.
				Party.Count = std::min(Party.Count, Most());
				std::vector<FOption> Lines{Hero("Jazz", Player, EHero::Jazz)};
				if (Shell.SecondGame())
				{
					Lines.push_back(Hero("Jazz 2", Player, EHero::SecondJazz));
					Lines.push_back(Hero("Spaz", Player, EHero::Spaz));
					Lines.push_back(Hero("Lori", Player, EHero::Lori));
				}
				for (int32 Number = 1; Number <= Shell.Cast.Count(); ++Number)
				{
					const Mods::FCharacter& Own = *Shell.Cast.Get(Number);
					if (const EHero Like = Guests::HeroOf(Own); Like == EHero::Jazz || Shell.SecondGame())
					{
						Lines.push_back(Hero(Own.Name, Player, Like, Own.Key));
					}
				}
				if (Player == 0)
				{
					Lines.push_back({"Players", std::to_string(Party.Count),
						[this](int32 By) { Party.Count = (Party.Count - 1 + By + Most()) % Most() + 1; }, {}});
				}
				if (Player < Party.Count && Party.Count > 1)
				{
					Lines.push_back({"Controls", NameOf(Controls()[static_cast<std::size_t>(Player)]), [this, Player](int32 By) { TurnControls(Player, By); }, {}, false,
						[this, Player] { PressControls(Player); }});
				}
				Lines.push_back({"Back", {}, {}, {}});
				return Lines;
			}

			FShellParts& Shell;
			FParty Party;
			bool bIsChosen = false;
		};
	}

	TScript<std::optional<FParty>> ChooseParty(FShellParts& Shell)
	{
		FPartyPage Page(Shell);
		co_return co_await Page.Run();
	}
}
