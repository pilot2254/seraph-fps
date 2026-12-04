#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "SeraphPlayerController.generated.h"

class UInputAction;
class UInputMappingContext;

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnSeraphHitConfirmed, bool /*bHeadshot*/, bool /*bKill*/);

/**
 * One PlayerController exists per player on the SERVER, plus a copy on the
 * owning client only. Other clients never see your controller - which makes it
 * the natural target for "tell just this one player" messages (Client RPCs).
 *
 * We build the Enhanced Input assets (actions + mapping context) in code
 * instead of in the editor, so the whole project stays C++.
 */
UCLASS()
class SERAPH_FPS_API ASeraphPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	/** Creates the input objects the first time it's called. Only meaningful on the owning client. */
	void EnsureInputCreated();

	/** Server -> this player only: "your shot landed". Unreliable - a missed hit marker is no big deal. */
	UFUNCTION(Client, Unreliable)
	void ClientHitConfirmed(bool bHeadshot, bool bKill);

	/** The HUD listens to this to flash the hit marker. */
	FOnSeraphHitConfirmed OnHitConfirmed;

	UInputMappingContext* GetMappingContext() const { return MappingContext; }
	UInputAction* GetMoveAction() const { return MoveAction; }
	UInputAction* GetLookAction() const { return LookAction; }
	UInputAction* GetJumpAction() const { return JumpAction; }
	UInputAction* GetCrouchAction() const { return CrouchAction; }
	UInputAction* GetFireAction() const { return FireAction; }
	UInputAction* GetReloadAction() const { return ReloadAction; }

protected:
	/** Runs on the owning client when its input is set up. Binds controller-level keys (Tab, Esc). */
	virtual void SetupInputComponent() override;

private:
	void ShowScoreboard();
	void HideScoreboard();
	void TogglePauseMenu();

	// UPROPERTY keeps these alive - the garbage collector only sees UObject pointers marked as UPROPERTY.
	UPROPERTY(Transient) TObjectPtr<UInputMappingContext> MappingContext;
	UPROPERTY(Transient) TObjectPtr<UInputAction> MoveAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> LookAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> JumpAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> CrouchAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> FireAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> ReloadAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> ScoreboardAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> PauseAction;
};
