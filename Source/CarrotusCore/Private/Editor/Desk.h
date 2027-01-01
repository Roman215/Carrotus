#pragma once

#include "Editor/EditionStock.h"
#include "Editor/OpenLevel.h"
#include "Editor/ThingLender.h"
#include "Episodes/OwnEpisode.h"
#include "Guests/Planets.h"
#include "Jazz1/Formats/Planet.h"
#include "Shell/ShellHost.h"

#include <map>
#include <set>

namespace Carrotus::Editor
{
	struct FGameEpisode;

	/** An episode as it is open in the editor: all of its files, changed or not. */
	class FOpenEpisode
	{
	public:
		/** One of the player's own. */
		explicit FOpenEpisode(Episodes::FOwnEpisode InEpisode);
		/** One of a game's, or of somebody else's, as a copy that has no folder before anything is done to it. */
		static FOpenEpisode CopyOf(const Episodes::FOwnEpisode& Other);
		static FOpenEpisode CopyOf(const FInstalledEdition& Installed, const FGameEpisode& Other, const FPlanets& Planets);
		/** One with a world and no levels yet. */
		static FOpenEpisode New(EGame Game);

		const Episodes::FOwnEpisode& Is() const { return Episode; }
		/** Says that it is changed. */
		Episodes::FOwnEpisode& Change();

		const Episodes::FLevelText& TextOf(const std::string& Level) const { return Texts.at(Level); }
		void SetText(const std::string& Level, Episodes::FLevelText Text);
		/** Nothing for a level whose file makes no sense. */
		std::optional<Episodes::FLevelHead> HeadOf(std::string_view Level) const;
		void SetHead(const std::string& Level, const Episodes::FLevelHead& Head);
		/** What all its levels are built from; nothing while it has none. */
		std::optional<EEdition> BuiltFrom() const;

		/** Puts a new level into a world before the one at Place, or behind the last, and says what its file is called. */
		std::string Add(Episodes::FOwnEpisode::FPlace Place, std::string_view Key, Episodes::FLevelText Text);
		void Move(const std::string& Level, Episodes::FOwnEpisode::FPlace To);
		void Remove(const std::string& Level);

		bool IsUnwritten() const { return bIsChanged; }
		/** Its files, into the folder it has or a new one among these. */
		std::optional<FError> Write(const std::filesystem::path& Folders);
		/** Another number whenever a level or the order of them is otherwise. */
		uint32 Version() const { return Versions; }

	private:
		FOpenEpisode() = default;

		Episodes::FOwnEpisode Episode;
		std::map<std::string, Episodes::FLevelText, std::less<>> Texts;
		std::set<std::string> Unwritten;
		/** Their files are still there, and are put aside. */
		std::vector<std::string> Removed;
		bool bIsChanged = false;
		uint32 Versions = 1;
	};

	/** All that is open in the editor. While the player tries a level it waits, as it was, until they come back. */
	class FDesk
	{
	public:
		explicit FDesk(EEdition InHome) : Home(InHome) {}

		enum class EPage : uint8
		{
			Shelf,
			Episode,
			Level,
		};
		const EEdition Home;
		EPage Page = EPage::Shelf;
		std::optional<FOpenEpisode> Episode;
		/** The one whose page it is. */
		std::string Level;
		FScroll ShelfScroll;
		FScroll EpisodeScroll;
		/** How levels are tried. */
		int32 Difficulty = 1;
		FVisitor Who;
		FLentThings Lent;

		void Open(FOpenEpisode InEpisode);
		/** In whose menus it is. Who is tried as Jazz is then the one of that game. */
		void SetGame(EGame Game);
		/** Nothing of the episode is open any more. */
		void CloseEpisode();

		TResult<std::shared_ptr<const FEditionStock>> StockOf(const IShellHost& Host, EEdition Edition);
		/** Reads what the level needs where it is not open yet. */
		TResult<FOpenLevel*> OpenLevel(const IShellHost& Host, const std::string& Key);
		/** What is painted in a level that is open; nothing for any other. */
		const FDrawing* DrawingOf(std::string_view Key) const;
		/** What is said of a level, open or not. */
		std::optional<Episodes::FLevelHead> HeadOf(std::string_view Key) const;
		void SetHead(const std::string& Key, const Episodes::FLevelHead& Head);
		/** The one the episode begins with; empty while it has none. */
		std::string FirstLevel() const;
		/** Where the end of a level leads; empty at the episode's end. */
		std::string LevelAfter(const std::string& Key) const;
		void RemoveLevel(const std::string& Key);
		/** Puts the same once more behind it. */
		void DoubleLevel(const std::string& Key);
		/** Another number whenever a level is otherwise. */
		uint32 VersionOf(const std::string& Key) const;

		static FPlanets PlanetsOf(const IShellHost& Host);
		/** The planet a level of a game lies on; nothing where the player does not have the game. */
		std::shared_ptr<const Jazz1::FPlanet> PlanetAt(const IShellHost& Host, const Episodes::FGameLevel& Where);

		/** Something is changed that no file has. */
		bool IsUnwritten() const;
		/** Writes all that is changed; bAll for a copy that nothing was done to, too. */
		std::optional<FError> Write(const IShellHost& Host, bool bAll = false);

	private:
		FOpenLevel* FindOpen(std::string_view Key) const;
		/** Puts what was painted into the episode's texts. */
		void TakeWork();

		std::vector<std::unique_ptr<FOpenLevel>> Levels;
		std::map<EEdition, std::shared_ptr<const FEditionStock>> Stocks;
		/** By the level they are of. */
		std::map<std::string, std::shared_ptr<const FKit>> Kits;
		std::map<std::string, std::shared_ptr<const Jazz1::FPlanet>> Planets;
	};
}
