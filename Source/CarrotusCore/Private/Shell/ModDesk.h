#pragma once

#include "Mods/CharacterContent.h"
#include "Shell/ShellHost.h"

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace Carrotus
{
	/** The page for mods, which both games have in their options: its lines, and what comes of taking one. */
	class FModDesk
	{
	public:
		struct FLine
		{
			std::string Name;
			/** What stands beside it, which can change by itself; nothing for a switch. */
			std::function<std::string()> Value;
			/** Whether it is on, for a switch. */
			std::optional<bool> bIsOn;
			std::function<void()> Take;
			/** Goes to the next choice (1) or the one before (-1), where there are several to take one of. */
			std::function<void(int32)> Turn;
		};

		/** The characters are those the game was opened with, which outlive this. */
		FModDesk(IShellHost& InHost, EEdition InEdition, const Mods::FCast& InCast);

		std::vector<FLine> Lines();
		/** Sees to what is being done. Once for every picture of the page. */
		void Step();
		/** The page is left: the game opens anew if other files count now than when it was opened. */
		void Leave();

	private:
		void PutOut();
		/** The rabbits that a new character can take after. */
		std::vector<Mods::EPlaysLike> Bases() const;
		std::string NewCharacterNow() const;
		void TurnBase(int32 By);
		void MakeCharacter();
		void Share();
		void Reload();
		void OpenFolder();
		/** The files that cannot be used or shared, and why. */
		std::vector<std::string> Faults() const;
		void ShowFaults();
		/** Changes which files count. */
		template <typename TChange>
		void Change(TChange Do);

		IShellHost& Host;
		const EEdition Edition;
		const std::filesystem::path Player;
		const Mods::FModOptions Before;
		const Mods::FCast& Cast;
		const Mods::FHomes Homes;
		std::vector<std::string> Names;

		/** Whom the next new character plays like. */
		Mods::EPlaysLike Base;
		/** The latest one that was made, by its folder's name. */
		std::string NewCharacter;
		bool bMadeCharacter = false;

		std::unique_ptr<Mods::FPutOut> Out;
		std::unique_ptr<Mods::FPutOut> Making;
		std::unique_ptr<Mods::FSharing> Sharing;
		/** How they went, for their lines to say. */
		std::string OutWent;
		std::string SharingWent;
		/** The mod that is being made. */
		std::string NewMod;
		std::vector<std::string> OwnFaults;
	};
}
