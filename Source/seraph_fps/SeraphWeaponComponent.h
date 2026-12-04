#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SeraphWeaponComponent.generated.h"

class ASeraphCharacter;

/**
 * A hitscan rifle that lives on the character.
 *
 * The flow of one shot:
 *   1. Owning client: presses fire, kicks the camera (recoil), spawns a tracer RIGHT AWAY
 *      (so it feels instant), then sends ServerFire(where I shot from, which way).
 *   2. Server: checks the request is sane (ammo, fire rate, position), does its OWN
 *      trace, applies damage. The server decides what got hit, never the client.
 *   3. Server -> everyone: MulticastShotFired so other players see the tracer.
 *      The shooter skips it - they already drew theirs in step 1.
 *
 * Spread and recoil only exist on the shooter's machine: the server trusts the
 * direction it's sent (it's just "where the player aimed"), but checks everything else.
 */
UCLASS(ClassGroup = (Seraph))
class SERAPH_FPS_API USeraphWeaponComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USeraphWeaponComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// Called from input on the owning client.
	void StartFire();
	void StopFire();
	void Reload();

	int32 GetAmmo() const { return Ammo; }
	int32 GetMagazineSize() const { return MagazineSize; }
	bool IsReloading() const { return bReloading; }

	/** Current cone of fire in degrees (the HUD crosshair opens up with it). */
	float GetSpread() const;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Weapon")
	float Damage = 25.f;

	/** Seconds between shots (0.09 = ~666 rounds per minute). */
	UPROPERTY(EditDefaultsOnly, Category = "Weapon")
	float FireInterval = 0.09f;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon")
	float Range = 20000.f;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon")
	float ReloadTime = 1.4f;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon")
	int32 MagazineSize = 30;

	/** Degrees of spread when standing still and not shooting. */
	UPROPERTY(EditDefaultsOnly, Category = "Weapon")
	float BaseSpread = 0.3f;

	/** Extra spread added per shot, recovers over time. */
	UPROPERTY(EditDefaultsOnly, Category = "Weapon")
	float BloomPerShot = 0.45f;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon")
	float MaxBloom = 4.f;

private:
	void FireShot();
	bool CanFire() const;
	bool TraceShot(const FVector& Start, const FVector& Direction, FHitResult& OutHit) const;
	void SpawnTracer(const FVector& End, bool bHit) const;
	void ApplyRecoil();
	void FinishReload();
	ASeraphCharacter* GetCharacter() const;

	/**
	 * Client -> server. "Reliable" means it's resent until it arrives, so a shot is never lost.
	 * FVector_NetQuantize types are compressed vectors - cheaper to send than full floats.
	 */
	UFUNCTION(Server, Reliable)
	void ServerFire(FVector_NetQuantize TraceStart, FVector_NetQuantizeNormal AimDirection);

	UFUNCTION(Server, Reliable)
	void ServerReload();

	/** Server -> all machines. Unreliable: it's only a visual, dropping one is fine. */
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastShotFired(FVector_NetQuantize ImpactPoint, bool bHit);

	/** Only the owner needs its ammo (see COND_OwnerOnly in the .cpp), so others don't pay the bandwidth. */
	UPROPERTY(Replicated)
	int32 Ammo = 0;

	UPROPERTY(Replicated)
	bool bReloading = false;

	FTimerHandle AutoFireTimer;
	FTimerHandle ReloadTimer;
	double LastLocalFireTime = -1000.0;
	double LastServerFireTime = -1000.0;
	float Bloom = 0.f;
};
