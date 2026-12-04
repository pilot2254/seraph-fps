#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SeraphCharacter.generated.h"

class UCameraComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class USeraphWeaponComponent;
struct FInputActionValue;

/**
 * The player pawn: a capsule wearing a cylinder body, a sphere head with googly eyes, and a box rifle.
 *
 * Networking you get for free from ACharacter:
 *  - CharacterMovementComponent replicates position and predicts your own movement locally,
 *    then the server corrects you if you disagree. Double jump (JumpMaxCount) is predicted too.
 *  - On OTHER players' screens, movement updates arrive ~30 times a second, so the capsule
 *    jumps between positions. CharacterMovement hides this by smoothly sliding GetMesh().
 *    That's why every visible part is attached to GetMesh(), not the capsule.
 *  - Pitch: APawn replicates "RemoteViewPitch"; GetBaseAimRotation() reads it (see Tick).
 *  - Crouch: bIsCrouched replicates, and OnStart/EndCrouch run on every machine.
 *
 * Networking we add ourselves: Health (Replicated) and bIsDead (ReplicatedUsing an OnRep).
 */
UCLASS()
class SERAPH_FPS_API ASeraphCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ASeraphCharacter();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	virtual void OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	virtual void OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;

	/** Only ever runs on the server (ApplyPointDamage is server-side). */
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	/** Default behaviour destroys the pawn, which would leave the player with no body. We die properly instead. */
	virtual void FellOutOfWorld(const class UDamageType& DamageType) override;

	float GetHealth() const { return Health; }
	float GetMaxHealth() const { return MaxHealth; }
	bool IsDead() const { return bIsDead; }
	USeraphWeaponComponent* GetWeapon() const { return Weapon; }
	FVector GetMuzzleLocation() const;
	FLinearColor GetPlayerColor() const { return AppliedColor; }

protected:
	UPROPERTY(VisibleAnywhere, Category = "Seraph")
	TObjectPtr<UCameraComponent> Camera;

	/** Body other players see. Hidden from yourself so it doesn't block your view. */
	UPROPERTY(VisibleAnywhere, Category = "Seraph")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	UPROPERTY(VisibleAnywhere, Category = "Seraph")
	TObjectPtr<UStaticMeshComponent> HeadMesh;

	UPROPERTY(VisibleAnywhere, Category = "Seraph")
	TObjectPtr<UStaticMeshComponent> LeftEye;

	UPROPERTY(VisibleAnywhere, Category = "Seraph")
	TObjectPtr<UStaticMeshComponent> RightEye;

	/** Pitches up/down with the player's aim, on every machine. */
	UPROPERTY(VisibleAnywhere, Category = "Seraph")
	TObjectPtr<USceneComponent> AimPivot;

	UPROPERTY(VisibleAnywhere, Category = "Seraph")
	TObjectPtr<UStaticMeshComponent> GunMesh;

	UPROPERTY(VisibleAnywhere, Category = "Seraph")
	TObjectPtr<USeraphWeaponComponent> Weapon;

	UPROPERTY(EditDefaultsOnly, Category = "Seraph")
	float MaxHealth = 100.f;

	UPROPERTY(EditDefaultsOnly, Category = "Seraph")
	float HeadshotMultiplier = 2.f;

	/** Seconds without taking damage before health starts coming back. */
	UPROPERTY(EditDefaultsOnly, Category = "Seraph")
	float RegenDelay = 5.f;

	UPROPERTY(EditDefaultsOnly, Category = "Seraph")
	float RegenPerSecond = 25.f;

private:
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void StartCrouch();
	void StopCrouch();
	void StartFire();
	void StopFire();
	void Reload();

	void Die(AController* Killer, bool bHeadshot, const FVector& HitDirection);

	/** Turns the pawn into flying physics confetti. Runs on every machine. */
	UFUNCTION()
	void OnRep_IsDead();

	void LayoutBody(float HalfHeight);
	void ApplyPlayerColor(const FLinearColor& Color);

	/** Plain Replicated: clients just read the value (the HUD polls it every frame). */
	UPROPERTY(Replicated)
	float Health = 100.f;

	/**
	 * ReplicatedUsing: when the new value arrives on a client, OnRep_IsDead runs.
	 * Use this when a change needs to DO something (play effects), not just be read.
	 * OnReps don't fire on the server - it calls OnRep_IsDead itself in Die().
	 */
	UPROPERTY(ReplicatedUsing = OnRep_IsDead)
	bool bIsDead = false;

	/**
	 * Set right before bIsDead. All properties of one actor that changed together arrive together,
	 * and OnReps run after ALL of them are applied - so OnRep_IsDead can safely read these.
	 */
	UPROPERTY(Replicated)
	FVector_NetQuantize DeathImpulse;

	UPROPERTY(Replicated)
	bool bDiedFromHeadshot = false;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> ColorMaterials;

	FLinearColor AppliedColor = FLinearColor::White;
	double LastDamageTime = -100.0;
};
