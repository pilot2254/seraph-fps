#include "SeraphWeaponComponent.h"

#include "seraph_fps.h"
#include "SeraphCharacter.h"
#include "SeraphTracer.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

USeraphWeaponComponent::USeraphWeaponComponent()
{
	// Components don't replicate unless you ask. Needed for the Replicated vars and RPCs below.
	SetIsReplicatedByDefault(true);
	PrimaryComponentTick.bCanEverTick = true; // spread recovery
	Ammo = MagazineSize;
}

void USeraphWeaponComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION(USeraphWeaponComponent, Ammo, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(USeraphWeaponComponent, bReloading, COND_OwnerOnly);
}

void USeraphWeaponComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// Bloom shrinks back once you stop spraying.
	if (GetWorld()->GetTimeSeconds() - LastLocalFireTime > FireInterval * 1.5)
	{
		Bloom = FMath::Max(0.f, Bloom - 8.f * DeltaTime);
	}
}

ASeraphCharacter* USeraphWeaponComponent::GetCharacter() const
{
	return Cast<ASeraphCharacter>(GetOwner());
}

float USeraphWeaponComponent::GetSpread() const
{
	float Spread = BaseSpread + Bloom;
	if (const ASeraphCharacter* Character = GetCharacter())
	{
		const UCharacterMovementComponent* Move = Character->GetCharacterMovement();
		Spread += Character->GetVelocity().Size2D() / Move->MaxWalkSpeed * 1.2f; // running = less accurate
		if (Move->IsFalling())
		{
			Spread += 2.5f; // jumping = much less accurate
		}
		if (Character->bIsCrouched)
		{
			Spread *= 0.5f;
		}
	}
	return Spread;
}

void USeraphWeaponComponent::StartFire()
{
	FireShot();
	GetWorld()->GetTimerManager().SetTimer(AutoFireTimer, this, &USeraphWeaponComponent::FireShot, FireInterval, true);
}

void USeraphWeaponComponent::StopFire()
{
	GetWorld()->GetTimerManager().ClearTimer(AutoFireTimer);
}

bool USeraphWeaponComponent::CanFire() const
{
	const ASeraphCharacter* Character = GetCharacter();
	return Character && !Character->IsDead() && !bReloading && Ammo > 0;
}

void USeraphWeaponComponent::FireShot()
{
	ASeraphCharacter* Character = GetCharacter();
	if (!Character || !Character->IsLocallyControlled() || !Character->GetController())
	{
		return;
	}

	if (!CanFire())
	{
		if (Ammo <= 0 && !Character->IsDead())
		{
			StopFire();
			Reload();
		}
		return;
	}

	// Clicking faster than the fire rate does nothing.
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now - LastLocalFireTime < FireInterval * 0.9)
	{
		return;
	}
	LastLocalFireTime = Now;

	// Aim from the camera, not the gun, so the crosshair is accurate. Then wobble it by the spread cone.
	FVector ViewLocation;
	FRotator ViewRotation;
	Character->GetController()->GetPlayerViewPoint(ViewLocation, ViewRotation);
	const FVector Direction = FMath::VRandCone(ViewRotation.Vector(), FMath::DegreesToRadians(GetSpread() * 0.5f));

	// Step 1: our own cosmetic trace, purely so the tracer appears instantly.
	FHitResult Hit;
	const bool bHit = TraceShot(ViewLocation, Direction, Hit);
	SpawnTracer(bHit ? FVector(Hit.ImpactPoint) : ViewLocation + Direction * Range, bHit);

	Bloom = FMath::Min(MaxBloom, Bloom + BloomPerShot);
	ApplyRecoil();

	// Client-side prediction: count the bullet now so the HUD doesn't lag behind.
	// The server's value replicates back and wins. A listen-server host IS the server, so it skips this
	// (ServerFire below runs immediately on the host and would count the bullet a second time).
	if (!Character->HasAuthority())
	{
		--Ammo;
	}

	ServerFire(ViewLocation, Direction);
}

void USeraphWeaponComponent::ApplyRecoil()
{
	// Kick the view up and a little sideways. Purely local: the camera belongs to the shooter.
	if (APlayerController* PC = Cast<APlayerController>(GetCharacter()->GetController()))
	{
		FRotator Control = PC->GetControlRotation();
		Control.Pitch += FMath::FRandRange(0.45f, 0.75f);
		Control.Yaw += FMath::FRandRange(-0.3f, 0.3f);
		PC->SetControlRotation(Control);
	}
}

void USeraphWeaponComponent::ServerFire_Implementation(FVector_NetQuantize TraceStart, FVector_NetQuantizeNormal AimDirection)
{
	ASeraphCharacter* Character = GetCharacter();
	if (!CanFire())
	{
		return;
	}

	// Never trust the client. Reject shots that come too fast...
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now - LastServerFireTime < FireInterval * 0.75)
	{
		return;
	}

	// ...or from somewhere the player obviously isn't. Some slack because of lag.
	if (FVector::DistSquared(TraceStart, Character->GetPawnViewLocation()) > FMath::Square(200.f))
	{
		return;
	}

	LastServerFireTime = Now;
	--Ammo;

	// Step 2: the authoritative trace. This one decides who gets hurt.
	const FVector Direction = FVector(AimDirection).GetSafeNormal();
	FHitResult Hit;
	const bool bHit = TraceShot(TraceStart, Direction, Hit);

	if (bHit && Hit.GetActor())
	{
		// Calls TakeDamage on the hit actor (server side). Controller = who gets credit for the kill.
		UGameplayStatics::ApplyPointDamage(Hit.GetActor(), Damage, Direction, Hit, Character->GetController(), Character, UDamageType::StaticClass());
	}

	// Step 3: let everyone see it.
	MulticastShotFired(bHit ? FVector(Hit.ImpactPoint) : TraceStart + Direction * Range, bHit);
}

void USeraphWeaponComponent::MulticastShotFired_Implementation(FVector_NetQuantize ImpactPoint, bool bHit)
{
	// A multicast runs on the server AND every client.
	const ASeraphCharacter* Character = GetCharacter();
	if (!Character || Character->IsLocallyControlled() || GetNetMode() == NM_DedicatedServer)
	{
		return; // shooter already drew it; a dedicated server has no screen
	}
	SpawnTracer(ImpactPoint, bHit);
}

bool USeraphWeaponComponent::TraceShot(const FVector& Start, const FVector& Direction, FHitResult& OutHit) const
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SeraphWeaponTrace), /*bTraceComplex*/ false, GetOwner());
	return GetWorld()->LineTraceSingleByChannel(OutHit, Start, Start + Direction * Range, ECC_Weapon, Params);
}

void USeraphWeaponComponent::SpawnTracer(const FVector& End, bool bHit) const
{
	const ASeraphCharacter* Character = GetCharacter();
	if (!Character)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FVector Muzzle = Character->GetMuzzleLocation();
	if (ASeraphTracer* Tracer = GetWorld()->SpawnActor<ASeraphTracer>(ASeraphTracer::StaticClass(), Muzzle, FRotator::ZeroRotator, Params))
	{
		Tracer->Init(Muzzle, End, Character->GetPlayerColor(), bHit);
	}
}

void USeraphWeaponComponent::Reload()
{
	if (bReloading || Ammo >= MagazineSize)
	{
		return;
	}
	ServerReload();
}

void USeraphWeaponComponent::ServerReload_Implementation()
{
	const ASeraphCharacter* Character = GetCharacter();
	if (!Character || Character->IsDead() || bReloading || Ammo >= MagazineSize)
	{
		return;
	}

	bReloading = true;
	GetWorld()->GetTimerManager().SetTimer(ReloadTimer, this, &USeraphWeaponComponent::FinishReload, ReloadTime, false);
}

void USeraphWeaponComponent::FinishReload()
{
	Ammo = MagazineSize;
	bReloading = false;
}
