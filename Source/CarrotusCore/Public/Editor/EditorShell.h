#pragma once

#include "Foundation/Result.h"
#include "Shell/GameShell.h"
#include "Shell/ShellHost.h"

#include <memory>

namespace Carrotus::Editor
{
	/** The editor for episodes and levels, run as a game is. */
	class FEditorShell final : public IGameShell
	{
	public:
		/** The host outlives it. */
		CARROTUSCORE_API static std::unique_ptr<IGameShell> Open(IShellHost& Host, const FEditorEntry& Entry);
		~FEditorShell() override;

		FStepRate Rate() const override { return {StepsPerSecond, 1}; }
		void SetArea(FDisplaySize Area) override;
		FPixelScale Scale() const override { return {1, 1}; }
		void Step(const FStepInput& Input) override;
		bool IsPlaying() const override { return false; }
		bool IsWriting() const override;
		EPointer Pointer() const override;
		bool IsOver() const override { return false; }
		void Prepare(double) override {}
		const FFrame& Latest() const override;
		const FFrame* Previous() const override { return nullptr; }
		const FImageSheet& Sheet() const override;
		uint32 SheetNumber() const override;
		void RenderSound(std::span<int16> Out) override;
		const std::optional<FError>& Failure() const override;

	private:
		/** The pointer is to go as smoothly as the display allows. */
		static constexpr int64 StepsPerSecond = 120;

		struct FParts;
		explicit FEditorShell(std::unique_ptr<FParts> InParts);

		std::unique_ptr<FParts> Parts;
	};
}
