#pragma once

#include "CoreMinimal.h"
#include "Presentation/FrameDrawing.h"
#include "Shell/GameRun.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"

#include <memory>
#include <optional>

#include "GameRunSubsystem.generated.h"

class FRenderTarget;
struct FKey;

/** Runs the game that is played: the player's keys go to it, and the window shows it. */
UCLASS()
class CARROTUS_API UGameRunSubsystem final : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()

public:
	DECLARE_MULTICAST_DELEGATE(FOnFailed);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** The next game keeps its files here and has its mods from there, not among the player's own. */
	void UseFolders(const FString& Saves, const FString& Mods);

	/** Begins the game played last, or the first the library has found; false when it cannot be played, for the reason Problem tells. */
	bool Begin(const Carrotus::FGameStart& Start = {});
	bool IsRunning() const { return Run != nullptr && Run->IsRunning(); }
	/** Why no game runs. */
	FString Problem() const;
	/** Told when a game cannot go on. It has ended, and Problem says why. */
	FOnFailed OnFailed;

	/** Controller is the number of the one the key belongs to; the keyboard and the mouse have none. */
	void Press(const FKey& Key, int32 Controller = 0);
	/** A key that is held is repeated. */
	void Repeat(const FKey& Key, int32 Controller = 0);
	void Release(const FKey& Key, int32 Controller = 0);
	void LoseController(int32 Controller) { Run->PressedKeys().Lose(Controller); }
	void FindController(int32 Controller) { Run->PressedKeys().Find(Controller); }
	/** Where the mouse is over the picture; nothing while it is elsewhere. */
	void PointAt(std::optional<Carrotus::FPointerPlace> Place) { Run->PressedKeys().PointAt(Place); }
	/** What the keyboard writes, by its own layout. */
	void Type(TCHAR Letter);
	/** The window has lost its keys: their releases will go elsewhere. */
	void ReleaseAll() { Run->PressedKeys().ReleaseAll(); }

	/** So much time passes for the game. */
	void Advance(double Seconds);

	/** Draws the game as it is now, as large and as wide as the target holds it. */
	void Draw(FRenderTarget& Target);

	Carrotus::IGameShell* Playing() const { return Run->Playing(); }

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickable() const override { return IsRunning(); }
	virtual ETickableTickType GetTickableTickType() const override { return IsTemplate() ? ETickableTickType::Never : ETickableTickType::Conditional; }
	virtual bool IsTickableWhenPaused() const override { return true; }

private:
	/** Gives the window's pointer to what runs, or takes it back. */
	void FollowPointer();
	/** The player has left the game, or it cannot go on. */
	void Follow(Carrotus::FGameRun::EOutcome Outcome);

	std::unique_ptr<Carrotus::FGameRun> Run;
	FFrameDrawing Drawing;
	Carrotus::IGameShell::EPointer PointerNow = Carrotus::IGameShell::EPointer::None;
};
