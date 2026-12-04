#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "SeraphPlayerController.generated.h"

class UInputAction;
class UInputMappingContext;

/**
 * One PlayerController exists per player on the SERVER, plus a copy on the
 * owning client only. Other clients never see your controller - which is why
 * input lives here (and in the pawn), not in GameState or PlayerState.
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

	UInputMappingContext* GetMappingContext() const { return MappingContext; }
	UInputAction* GetMoveAction() const { return MoveAction; }
	UInputAction* GetLookAction() const { return LookAction; }
	UInputAction* GetJumpAction() const { return JumpAction; }
	UInputAction* GetCrouchAction() const { return CrouchAction; }
	UInputAction* GetFireAction() const { return FireAction; }

private:
	// UPROPERTY keeps these alive - the garbage collector only sees UObject pointers marked as UPROPERTY.
	UPROPERTY(Transient) TObjectPtr<UInputMappingContext> MappingContext;
	UPROPERTY(Transient) TObjectPtr<UInputAction> MoveAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> LookAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> JumpAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> CrouchAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> FireAction;
};
