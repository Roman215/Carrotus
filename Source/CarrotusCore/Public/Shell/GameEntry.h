#pragma once

#include "Library/Editions.h"
#include "Presentation/ColouredPicture.h"

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace Carrotus::Editor
{
	class FDesk;
}

namespace Carrotus
{
	/** One of the rabbits, both games' Jazz told apart. */
	enum class EVisitor : uint8
	{
		FirstJazz,
		SecondJazz,
		Spaz,
		Lori,
	};

	/** Who goes to play in another game. */
	struct FVisitor
	{
		FVisitor(EVisitor InRabbit = EVisitor::FirstJazz, std::string InOwn = {}) : Rabbit(InRabbit), Own(std::move(InOwn)) {}

		EVisitor Rabbit;
		/** One of the player's characters, by its folder's name, who plays like that rabbit. */
		std::string Own;

		bool operator==(const FVisitor&) const = default;
	};

	/** An episode, or a saved game, that was chosen in the menus of another game. When it is over the player is back in these. */
	struct FVisit
	{
		/** Whose menus they are. */
		EEdition Home = EEdition::Jazz1;
		/** What its own game knows it by: its number in the first, its file in the second; one that a player has made, or a level in it, by Episodes::NameOf. */
		std::string Episode;
		/** From easy, 0, to turbo, 3. */
		int32 Difficulty = 1;
		/** Each of the players. */
		std::vector<FVisitor> Who{EVisitor::FirstJazz};
		/** One of the games that were saved there goes on, which the player then chooses, and no episode begins. */
		bool bGoesOn = false;
		/** The player tries a level of the episode they are making, and that alone: what is open in the editor waits for them here. */
		std::shared_ptr<Editor::FDesk> Desk;
	};

	/** The editor is opened. */
	struct FEditorEntry
	{
		/** Whose menus it was opened from, and is left to. */
		EEdition Home = EEdition::Jazz1;
		/** What was open in it before a level was tried; nothing at first. */
		std::shared_ptr<Editor::FDesk> Desk;
	};

	/** How the player comes into a game from another one. */
	struct FGameEntry
	{
		EEdition Game = EEdition::Jazz1;
		/** Right into its menus, past all it shows before them. */
		bool bToMenus = false;
		std::optional<FVisit> Visit;
		/** In place of a game. */
		std::optional<FEditorEntry> Editor;
	};

	/** An episode of another game than the one that runs, or one that a player has made, for its menus to offer. */
	struct FOtherEpisode
	{
		/** The one it is played in. */
		EEdition Game = EEdition::Jazz1;
		/** As FVisit has it. */
		std::string Key;
		std::string Name;
		FColouredPicture Picture;
		/** The one before it has to be finished first. */
		bool bIsLocked = false;
		/** Of one that a player has made, if they say it. */
		std::string Author;
	};
}
