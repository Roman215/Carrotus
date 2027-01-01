#pragma once

#include "CoreMinimal.h"
#include "Shell/GameProgram.h"

#include <memory>

namespace Carrotus
{
	class FUpdateCheck;
	class IWebPages;
}
class UGameInstance;

/** The port as Unreal runs it: for the game that is played, the player's settings, the window, the controllers, the sound and the log. */
class FUnrealProgram final : public Carrotus::IGameProgram
{
public:
	/** The player's settings are there already. */
	explicit FUnrealProgram(UGameInstance& InGame);
	virtual ~FUnrealProgram() override;

	virtual void Tell(Carrotus::ETold What, const std::string& Line) override;
	virtual const Carrotus::FPlayerSettings& Settings() const override;
	virtual void ChangeSettings(const Carrotus::FPlayerSettings& Settings) override;
	virtual std::vector<Carrotus::FDisplaySize> WindowSizes() const override;
	virtual Carrotus::FDisplaySize WindowSize() const override;
	virtual bool CanShowFiles() const override;
	virtual void ShowFile(const std::filesystem::path& Path) override;
	virtual bool HasController(int32 Number) const override;
	virtual Carrotus::EControllerKind KindOfController(int32 Number) const override;
	virtual bool IsCapsLockOn() const override;
	virtual Carrotus::FDay Today() const override;
	virtual Carrotus::FUpdateCheck* Updates() override { return Version.get(); }
	virtual void Hear(Carrotus::IGameShell* Shell) override;

private:
	UGameInstance& Game;
	/** None where nobody attends. */
	std::unique_ptr<Carrotus::IWebPages> Web;
	std::unique_ptr<Carrotus::FUpdateCheck> Version;
};
