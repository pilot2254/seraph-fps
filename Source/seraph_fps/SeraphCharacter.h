#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SeraphCharacter.generated.h"

class UCameraComponent;
class UStaticMeshComponent;
struct FInputActionValue;

/**
 * The player pawn: a capsule with a cylinder for a body and a cube for a gun.
 *
 * Networking you get for free from ACharacter:
 *  - CharacterMovementComponent replicates position and predicts your own
 *    movement locally, then the server corrects you if you disagree.
 *  - Yaw: we rotate the whole actor with the controller, and actor rotation replicates.
 *  - Pitch: APawn replicates "RemoteViewPitch" to other clients; GetBaseAimRotation()
 *    reads it, so we can tilt the gun on every machine (see Tick).
 *  - Crouch: bIsCrouched replicates, and OnStart/EndCrouch run on every machine.
 */
UCLASS()
class SERAPH_FPS_API ASeraphCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ASeraphCharacter();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	virtual void OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	virtual void OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Seraph")
	TObjectPtr<UCameraComponent> Camera;

	/** Body other players see. Hidden from yourself so it doesn't block your view. */
	UPROPERTY(VisibleAnywhere, Category = "Seraph")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	/** Pitches up/down with the player's aim, on every machine. */
	UPROPERTY(VisibleAnywhere, Category = "Seraph")
	TObjectPtr<USceneComponent> AimPivot;

	UPROPERTY(VisibleAnywhere, Category = "Seraph")
	TObjectPtr<UStaticMeshComponent> GunMesh;

private:
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void StartCrouch();
	void StopCrouch();

	void UpdateBodyForHalfHeight(float HalfHeight);
};
