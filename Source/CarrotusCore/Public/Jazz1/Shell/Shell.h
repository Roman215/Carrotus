#pragma once

#include "Jazz1/Play/Hero.h"
#include "Jazz1/Play/PlayState.h"
#include "Library/GameLibrary.h"
#include "Presentation/Canvas.h"
#include "Presentation/CanvasScreen.h"
#include "Shell/GameEntry.h"
#include "Shell/GameShell.h"
#include "Shell/Script.h"
#include "Shell/ShellHost.h"

#include <memory>

namespace Carrotus
{
	class FVisitHost;
	class FWayBack;
}

namespace Carrotus::Jazz1
{
	class FFineStage;
	class FMenuMark;
	class FShellParts;

	/** A level that is played at once, without the menus before it. */
	struct FStartAt
	{
		int32 World = 0;
		int32 Level = 0;
		EDifficulty Difficulty = EDifficulty::Medium;
		FParty Party;
	};

	/** The first game as its program runs it: the start, the menus, the levels, the bonus stages and the scenes between them. */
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
		void Prepare(double Alpha) override;
		const FFrame& Latest() const override;
		const FFrame* Previous() const override;
		const FImageSheet& Sheet() const override;
		uint32 SheetNumber() const override;
		void RenderSound(std::span<int16> Out) override;
		FRumbles Shaking() const override;
		const std::optional<FError>& Failure() const override;

	private:
		FShell(std::unique_ptr<FVisitHost> InVisitor, std::unique_ptr<FShellParts> InParts, TScript<> Program, const FGameEntry& Entry = {});

		bool ShowsLevel() const;
		/** A bonus stage that is not shown on the canvas. */
		const FFineStage* FineStage() const;
		void FitMenus();
		void ShowCanvas();
		/** The port's own mark beside the main menu. */
		void ShowMark();

		/** What the parts ask while somebody visits this game; none for its own players. */
		std::unique_ptr<FVisitHost> Visitor;
		/** Only for who comes from the editor. */
		std::unique_ptr<FWayBack> ToEditor;
		std::unique_ptr<FShellParts> Parts;
		/** Its scripts work with the parts, and go before them. */
		FScriptRun Script;
		FCanvasScreen Canvas;
		std::unique_ptr<FMenuMark> Mark;
		FCanvas Stage;
	};
}
