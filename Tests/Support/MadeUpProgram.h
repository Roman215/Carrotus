#pragma once

#include "Shell/GameProgram.h"

#include <algorithm>
#include <string>
#include <vector>

namespace Carrotus::Tests
{
	/** A program with no window and nobody at it, which remembers what it was told. */
	class FMadeUpProgram final : public IGameProgram
	{
	public:
		void Tell(ETold What, const std::string& Line) override { Told.push_back({What, Line}); }
		const FPlayerSettings& Settings() const override { return Chosen; }
		void ChangeSettings(const FPlayerSettings& Settings) override
		{
			Chosen = Settings;
			++Changes;
		}
		std::vector<FDisplaySize> WindowSizes() const override { return {}; }
		FDisplaySize WindowSize() const override { return {}; }
		bool CanShowFiles() const override { return false; }
		void ShowFile(const std::filesystem::path&) override {}
		bool HasController(int32) const override { return false; }
		EControllerKind KindOfController(int32) const override { return EControllerKind::Xbox; }
		bool IsCapsLockOn() const override { return false; }
		FDay Today() const override { return {6, 1}; }
		void Hear(IGameShell* Shell) override { Heard = Shell; }

		bool WasTold(ETold What) const
		{
			return std::ranges::any_of(Told, [What](const FLine& Line) { return Line.What == What; });
		}

		struct FLine
		{
			ETold What = ETold::Note;
			std::string Text;
		};
		std::vector<FLine> Told;
		FPlayerSettings Chosen;
		int32 Changes = 0;
		IGameShell* Heard = nullptr;
	};
}
