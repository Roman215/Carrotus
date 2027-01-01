#include "ModDesk.h"

#include "Episodes/OwnEpisode.h"
#include "Foundation/WholeFiles.h"
#include "Library/GameLibrary.h"
#include "Mods/ModFiles.h"
#include "Mods/OwnFolders.h"

#include <algorithm>
#include <array>
#include <initializer_list>
#include <iterator>

namespace Carrotus
{
	namespace
	{
		constexpr std::string_view Failed = "Failed";

		/** Neither game's letters have a sign for percents. How many parts there are takes a moment to find out. */
		std::string HowFar(const Mods::FPartsWork& Work)
		{
			return Work.PartCount() > 0 ? std::to_string(Work.PartsDone()) + " of " + std::to_string(Work.PartCount()) : std::string();
		}

		std::optional<FInstalledEdition> FirstOf(const IShellHost& Host, std::initializer_list<EEdition> Editions)
		{
			std::optional<FInstalledEdition> Found;
			for (const EEdition Each : Editions)
			{
				Found = Found ? Found : Host.Installed(Each);
			}
			return Found;
		}
	}

	FModDesk::FModDesk(IShellHost& InHost, EEdition InEdition, const Mods::FCast& InCast)
		: Host(InHost), Edition(InEdition), Player(InHost.PlayersFolder()), Before(InHost.Settings().ModOptions), Cast(InCast),
		  Homes{FirstOf(InHost, {EEdition::Jazz1, EEdition::HolidayHare95}), FirstOf(InHost, {EEdition::Jazz2, EEdition::ChristmasChronicles})}, Names(Mods::NamesOfMods(Player)),
		  Base(Homes.Second ? Mods::EPlaysLike::Jazz : Mods::EPlaysLike::FirstJazz)
	{
	}

	std::vector<FModDesk::FLine> FModDesk::Lines()
	{
		const auto Nothing = [] { return std::string(); };
		std::vector<FLine> All{
			{"Episode Editor", Nothing, {}, [this] { Host.GoTo({.Game = Edition, .bToMenus = true, .Editor = FEditorEntry{Edition, nullptr}}); }},
			{"Export Assets", [this] { return Out ? HowFar(Out->Work()) : OutWent; }, {}, [this] { PutOut(); }},
			{"New Character", [this] { return NewCharacterNow(); }, {}, [this] { MakeCharacter(); }, [this](int32 By) { TurnBase(By); }},
			{"Make Shareable", [this] { return Sharing ? HowFar(Sharing->Work()) : SharingWent; }, {}, [this] { Share(); }},
		};
		if (Host.CanShowFiles())
		{
			All.push_back({"Open Folder", Nothing, {}, [this] { OpenFolder(); }});
		}
		All.push_back({"Reload", Nothing, {}, [this] { Reload(); }});
		if (const std::size_t Count = Faults().size(); Count > 0)
		{
			All.push_back({"Files Not Used", [Count] { return std::to_string(Count); }, {}, [this] { ShowFaults(); }});
		}
		const Mods::FModOptions& Options = Host.Settings().ModOptions;
		All.push_back({"My Files", Nothing, Options.bOwnFiles, [this] { Change([](Mods::FModOptions& O) { O.bOwnFiles = !O.bOwnFiles; }); }});
		for (const std::string& Name : Names)
		{
			All.push_back({Name, Nothing, Options.IsOn(Name), [this, Name] { Change([&Name](Mods::FModOptions& O) { O.Turn(Name); }); }});
		}
		return All;
	}

	template <typename TChange>
	void FModDesk::Change(TChange Do)
	{
		FPlayerSettings Settings = Host.Settings();
		Do(Settings.ModOptions);
		Host.ChangeSettings(Settings);
	}

	void FModDesk::PutOut()
	{
		if (Out)
		{
			Out.reset();
			OutWent.clear();
		}
		else if (const std::optional<FInstalledEdition> Installed = Host.Installed(Edition))
		{
			Out = std::make_unique<Mods::FPutOut>(*Installed, Mods::FolderPutOut(Player, Edition));
		}
	}

	std::vector<Mods::EPlaysLike> FModDesk::Bases() const
	{
		using enum Mods::EPlaysLike;
		std::vector<Mods::EPlaysLike> All{Jazz, Spaz, Lori, FirstJazz};
		std::erase_if(All, [this](Mods::EPlaysLike Each) { return !Homes.Of(Each); });
		return All;
	}

	std::string FModDesk::NewCharacterNow() const
	{
		constexpr std::array<std::string_view, 4> Like{"Like Jazz", "Like Spaz", "Like Lori", "Like Jazz 1"};
		return Making ? HowFar(Making->Work()) : !NewCharacter.empty() ? NewCharacter : std::string(Like[static_cast<std::size_t>(Base)]);
	}

	void FModDesk::TurnBase(int32 By)
	{
		const std::vector<Mods::EPlaysLike> All = Bases();
		if (Making || All.empty())
		{
			return;
		}
		// After one was made the line first says again whom the next would take after.
		const auto Count = static_cast<std::ptrdiff_t>(All.size());
		const std::ptrdiff_t Now = std::ranges::find(All, Base) - All.begin() + (NewCharacter.empty() ? By : 0);
		Base = All[static_cast<std::size_t>((Now % Count + Count) % Count)];
		NewCharacter.clear();
	}

	void FModDesk::MakeCharacter()
	{
		if (Making || !Homes.Of(Base))
		{
			return;
		}
		const std::filesystem::path All = Mods::FolderOfCharacters(Player);
		// One that was broken off has no such file, and is gone on with.
		NewCharacter = Mods::FreeName("My Character", [&All](const std::string& Name) {
			std::error_code Error;
			return std::filesystem::exists(All / Name / std::string(Mods::CharacterFile), Error);
		});
		Making = Mods::PutOutCharacter(All / NewCharacter, NewCharacter, Base, Homes);
	}

	void FModDesk::Share()
	{
		if (Sharing)
		{
			return;
		}
		OwnFaults.clear();
		NewMod = Mods::FreeName("My Mod", [this](const std::string& Name) { return std::ranges::find(Names, Name) != Names.end(); });
		std::vector<Mods::FToShare> All;
		for (const FEdition& Each : KnownEditions())
		{
			if (const std::optional<FInstalledEdition> Installed = Host.Installed(Each.Id))
			{
				All.push_back(Mods::ToShare(*Installed, Player, NewMod));
			}
		}
		const Mods::FCast Own = Mods::FCast::Find(Player, {.bOwnFiles = true, .Off = Names});
		for (int32 Number = 1; Number <= Own.Count(); ++Number)
		{
			if (Homes.Of(Own.Get(Number)->Base))
			{
				All.push_back(Mods::ToShare(*Own.Get(Number), Homes, Player, NewMod));
			}
		}
		for (const Episodes::FOwnEpisode& Episode : Episodes::FindEpisodes(Player, {.bOwnFiles = true, .Off = Names}))
		{
			All.push_back(Episodes::ToShare(Episode, Player, NewMod));
		}
		Sharing = std::make_unique<Mods::FSharing>(std::move(All));
	}

	void FModDesk::Step()
	{
		const auto Finish = [this](const std::optional<FError>& Failure, std::string Went) {
			if (Failure)
			{
				OwnFaults.push_back(Failure->Message);
			}
			return Failure ? std::string(Failed) : std::move(Went);
		};
		if (Out && Out->Work().IsOver())
		{
			OutWent = Finish(Out->Failure(), "Done");
			Out.reset();
		}
		if (Making && Making->Work().IsOver())
		{
			NewCharacter = Finish(Making->Failure(), NewCharacter);
			bMadeCharacter = true;
			Making.reset();
		}
		if (Sharing && Sharing->Work().IsOver())
		{
			SharingWent = Finish(Sharing->Failure(), Sharing->Written() > 0 ? NewMod : "Nothing New");
			std::ranges::move(Sharing->LeftOut(), std::back_inserter(OwnFaults));
			Sharing.reset();
			Names = Mods::NamesOfMods(Player);
		}
	}

	void FModDesk::Reload() { Host.GoTo({.Game = Edition, .bToMenus = true}); }

	void FModDesk::Leave()
	{
		if (Making)
		{
			// A moment's work, which nobody leaves on purpose.
			Making->Finish();
			Step();
		}
		if (bMadeCharacter || Host.Settings().ModOptions != Before)
		{
			Reload();
		}
	}

	void FModDesk::OpenFolder()
	{
		std::error_code Error;
		std::filesystem::create_directories(Mods::FolderOfOwnFiles(Player, Edition), Error);
		std::filesystem::create_directories(Mods::FolderOfMods(Player), Error);
		Host.ShowFile(Player);
	}

	std::vector<std::string> FModDesk::Faults() const
	{
		std::vector<std::string> All = OwnFaults;
		std::vector<EEdition> Games = Host.OtherGames();
		Games.push_back(Edition);
		for (const EEdition Game : Games)
		{
			if (const std::optional<FInstalledEdition> Installed = Host.Installed(Game); Installed && Installed->Mods)
			{
				std::ranges::move(Installed->Mods->Notes(), std::back_inserter(All));
			}
		}
		for (int32 Number = 1; Number <= Cast.Count(); ++Number)
		{
			if (const std::shared_ptr<const Mods::FModFiles>& Files = Cast.Get(Number)->Files)
			{
				std::ranges::move(Files->Notes(), std::back_inserter(All));
			}
		}
		return All;
	}

	void FModDesk::ShowFaults()
	{
		std::string Text = "These files are not used, or cannot be given to others:\n\n";
		for (const std::string& Fault : Faults())
		{
			Text += Fault + "\n";
		}
		const std::filesystem::path File = Mods::FolderOfMods(Player) / "files not used.txt";
		if (!ReplaceWholeFile(File, std::span(reinterpret_cast<const uint8*>(Text.data()), Text.size())) && Host.CanShowFiles())
		{
			Host.ShowFile(File);
		}
	}
}
