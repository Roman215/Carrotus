#pragma once

#include "Menus.h"

namespace Carrotus::Jazz2
{
	using FLocalPlayers = std::array<FLocalPlayer, FSecondGameOptions::MostPlayers>;

	/** Where the player is on the pages that ask who plays. */
	struct FPlayersCursor
	{
		/** The rows of the page of one player; that of all has only the first and the last. */
		enum ERow : int32
		{
			First,
			Second,
			Done,
		};
		/** The places in the first row, and in the second. */
		enum EColumn : int32
		{
			Name = 0,
			FirstColour = 1,
			OwnColours = 5,
			Character = 0,
			Control = 1,
			LastOfSecond = 2,
		};

		/** Whose page is open; none for that of all. */
		std::optional<int32> Open;
		int32 Row = First;
		/** On the page of all, the player who is chosen. */
		int32 Column = 0;
	};

	/** Draws the pages that ask how many play, who they are, how they look and what they play with. */
	class FPlayersPicture
	{
	public:
		FPlayersPicture(FMenus& InMenus, const FLocalPlayers& InPlayers) : Menus(InMenus), Stage(InMenus.Stage), Players(InPlayers) {}

		void DrawCount(int32 Count);
		void DrawPlayers(const FPlayersCursor& Cursor, int32 Count);

		/** Whether somebody else of them has the same controls. */
		bool IsTaken(int32 Player, int32 Count) const;
		bool IsThere(EControlSet Controls) const;
		bool IsReady(int32 Player, int32 Count) const;

	private:
		std::string_view HeaderOf(const FPlayersCursor& Cursor) const;
		/** The rabbits side by side with their numbers and names; gives the light on the one that is chosen. */
		std::optional<FMenuLamp> DrawAll(const FPlayersCursor& Cursor, int32 Count);
		/** The lines below them, or what can be chosen for one of them; gives the light on what is chosen. */
		FMenuLamp DrawLines(const FPlayersCursor& Cursor, int32 Count);
		FMenuLamp DrawOne(const FPlayersCursor& Cursor, int32 Count);
		FMenuLamp DrawColours(const FPlayersCursor& Cursor, const FLocalPlayer& Player);
		FMenuLamp DrawControls(const FPlayersCursor& Cursor, int32 Count);
		void WriteLively(FTextPlace Place, std::string_view Text);
		/** What stands above a field. */
		void WriteCaption(int32 X, int32 FieldY, int32 Text);

		FMenus& Menus;
		FMenuStage& Stage;
		const FLocalPlayers& Players;
	};

	/** The colours a player has without having chosen any, by their place. */
	uint32 UsualColours(int32 Player);
}
