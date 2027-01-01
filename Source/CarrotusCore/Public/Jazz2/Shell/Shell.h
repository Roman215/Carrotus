#pragma once

#include "Jazz2/Play/PlayerState.h"
#include "Library/GameLibrary.h"
#include "Shell/GameEntry.h"
#include "Shell/GameShell.h"
#include "Shell/Script.h"
#include "Shell/ShellHost.h"

#include <memory>
#include <string>

namespace Carrotus
{
	class FVisitHost;
	class FWayBack;
}

namespace Carrotus::Jazz2
{
	class FGameParts;

	/** Goes past the films at once, to the title or to a level. */
	struct FStartAt
	{
		/** By its file; none for the title. */
		std::string Level;
		/** The file of the episode that the level counts as a part of, if any. */
		std::string Episode;
		int32 Difficulty = 1;
		int32 Character = Character::Jazz;
	};

	/** The second game as its program runs it: the films, the menus, the levels and what lies between them. */
	class FShell final : public IGameShell
	{
	public:
		/** The host outlives the shell. */
		CARROTUSCORE_API static TResult<std::unique_ptr<IGameShell>> Open(
			const FInstalledEdition& Installed, IShellHost& Host, std::optional<FStartAt> StartAt = {});
		/** For a player who comes from another game. */
		CARROTUSCORE_API static TResult<std::unique_ptr<IGameShell>> Open(const FInstalledEdition& Installed, IShellHost& Host, const FGameEntry& Entry);
		~FShell() override;

		FStepRate Rate() const override;
		void SetArea(FDisplaySize Area) override;
		FPixelScale Scale() const override;
		void Step(const FStepInput& Input) override;
		bool IsPlaying() const override;
		bool IsWriting() const override;
		bool HasRun() const override;
		bool FiresWhileHeld() const override;
		bool IsOver() const override;
		void Prepare(double) override {}
		const FFrame& Latest() const override;
		const FFrame* Previous() const override;
		const FImageSheet& Sheet() const override;
		uint32 SheetNumber() const override;
		void RenderSound(std::span<int16> Out) override;
		FRumbles Shaking() const override;
		const std::optional<FError>& Failure() const override { return NoFailure; }

	private:
		FShell(std::unique_ptr<FVisitHost> InVisitor, std::unique_ptr<FGameParts> InGame, TScript<> Program, const FGameEntry& Entry = {});

		/** What the game asks while somebody visits it; none for its own players. */
		std::unique_ptr<FVisitHost> Visitor;
		/** Only for who comes from the editor. */
		std::unique_ptr<FWayBack> ToEditor;
		std::unique_ptr<FGameParts> Game;
		/** Its scripts work with the parts, and go before them. */
		FScriptRun Script;
		FPlayerSettings SettingsBefore;
		/** All it cannot do without is read as it is opened. */
		std::optional<FError> NoFailure;
	};
}
