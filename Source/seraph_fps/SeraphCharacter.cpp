#include "SeraphCharacter.h"

#include "SeraphGameMode.h"
#include "SeraphGameState.h"
#include "SeraphPlayerController.h"
#include "SeraphPlayerState.h"
#include "SeraphWeaponComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/DamageEvents.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float CapsuleRadius = 42.f;
	constexpr float CapsuleHalfHeight = 96.f;
	constexpr float EyeHeight = 64.f;       // above capsule centre
	constexpr float HeadDiameter = 50.f;
	constexpr float HeadZone = 45.f;        // top N units of the capsule count as a headshot
	constexpr float BasicShapeSize = 100.f; // engine BasicShapes are 100 units across
}

ASeraphCharacter::ASeraphCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(CapsuleRadius, CapsuleHalfHeight);

	// Turn the body with the mouse; pitch only moves the camera.
	bUseControllerRotationYaw = true;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;

	// Snappy arena-shooter movement.
	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	MoveComp->bOrientRotationToMovement = false;
	MoveComp->GetNavAgentPropertiesRef().bCanCrouch = true;
	MoveComp->MaxWalkSpeed = 750.f;
	MoveComp->MaxWalkSpeedCrouched = 350.f;
	MoveComp->JumpZVelocity = 620.f;
	MoveComp->AirControl = 0.6f;
	MoveComp->GravityScale = 1.5f;
	MoveComp->BrakingDecelerationWalking = 3000.f;
	MoveComp->GroundFriction = 10.f;
	JumpMaxCount = 2; // double jump - fully predicted by CharacterMovement, no extra netcode needed

	// The camera sits EyeHeight above the capsule centre whether crouched or not,
	// so the "eye height" the server uses to validate shots must match in both cases.
	BaseEyeHeight = EyeHeight;
	CrouchedEyeHeight = EyeHeight;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	// A simple engine material with a "Color" parameter - lets us tint each player.
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ColorMaterialFinder(TEXT("/Engine/EngineDebugMaterials/M_SimpleOpaque.M_SimpleOpaque"));

	auto MakePart = [&](FName Name, UStaticMesh* Asset, USceneComponent* Parent, bool bOwnerNoSee)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(Parent);
		Part->SetStaticMesh(Asset);
		Part->SetMaterial(0, ColorMaterialFinder.Object);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision); // the capsule does collision
		Part->SetOwnerNoSee(bOwnerNoSee);
		return Part;
	};

	// GetMesh() is ACharacter's (empty) skeletal mesh. It's the component CharacterMovement smooths
	// on remote machines, and on crouch ACharacter moves it so its origin stays at standing-centre height.
	BodyMesh = MakePart(TEXT("BodyMesh"), CylinderFinder.Object, GetMesh(), true);
	HeadMesh = MakePart(TEXT("HeadMesh"), SphereFinder.Object, GetMesh(), true);
	HeadMesh->SetRelativeScale3D(FVector(HeadDiameter / BasicShapeSize));

	// Googly eyes. Relative to the head sphere, whose local radius is 50 before scaling.
	LeftEye = MakePart(TEXT("LeftEye"), SphereFinder.Object, HeadMesh, true);
	RightEye = MakePart(TEXT("RightEye"), SphereFinder.Object, HeadMesh, true);
	for (UStaticMeshComponent* Eye : { LeftEye.Get(), RightEye.Get() })
	{
		Eye->SetRelativeScale3D(FVector(0.32f));
		Eye->CastShadow = false;
	}
	LeftEye->SetRelativeLocation(FVector(40.f, -18.f, 12.f));
	RightEye->SetRelativeLocation(FVector(40.f, 18.f, 12.f));

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0.f, 0.f, EyeHeight));
	Camera->bUsePawnControlRotation = true; // camera follows the controller's pitch + yaw
	Camera->SetFieldOfView(100.f);

	AimPivot = CreateDefaultSubobject<USceneComponent>(TEXT("AimPivot"));
	AimPivot->SetupAttachment(GetMesh());

	// A long thin box, sitting low and to the right like a held rifle.
	GunMesh = MakePart(TEXT("GunMesh"), CubeFinder.Object, AimPivot, false);
	GunMesh->SetRelativeLocation(FVector(45.f, 20.f, -18.f));
	GunMesh->SetRelativeScale3D(FVector(0.6f, 0.06f, 0.08f));
	GunMesh->CastShadow = false;

	LayoutBody(CapsuleHalfHeight);

	Weapon = CreateDefaultSubobject<USeraphWeaponComponent>(TEXT("Weapon"));
}

void ASeraphCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ASeraphCharacter, Health);
	DOREPLIFETIME(ASeraphCharacter, bIsDead);
	DOREPLIFETIME(ASeraphCharacter, DeathImpulse);
	DOREPLIFETIME(ASeraphCharacter, bDiedFromHeadshot);
}

void ASeraphCharacter::BeginPlay()
{
	Super::BeginPlay();

	// Dynamic material instances let us change the colour per player at runtime.
	for (UStaticMeshComponent* Part : { BodyMesh.Get(), HeadMesh.Get(), GunMesh.Get(), LeftEye.Get(), RightEye.Get() })
	{
		ColorMaterials.Add(Part->CreateAndSetMaterialInstanceDynamic(0));
	}
	ApplyPlayerColor(FLinearColor(0.5f, 0.5f, 0.5f));
}

void ASeraphCharacter::ApplyPlayerColor(const FLinearColor& Color)
{
	AppliedColor = Color;
	const FLinearColor GunColor = Color * 0.25f;
	const FLinearColor EyeColor = FLinearColor::White;

	if (ColorMaterials.Num() == 5)
	{
		ColorMaterials[0]->SetVectorParameterValue(TEXT("Color"), Color);
		ColorMaterials[1]->SetVectorParameterValue(TEXT("Color"), Color);
		ColorMaterials[2]->SetVectorParameterValue(TEXT("Color"), GunColor);
		ColorMaterials[3]->SetVectorParameterValue(TEXT("Color"), EyeColor);
		ColorMaterials[4]->SetVectorParameterValue(TEXT("Color"), EyeColor);
	}
}

void ASeraphCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Owner: comes from the controller. Everyone else: from the replicated RemoteViewPitch.
	const float AimPitch = GetBaseAimRotation().Pitch;
	AimPivot->SetRelativeRotation(FRotator(AimPitch, 0.f, 0.f));

	// The PlayerState (and its colour) can arrive a moment after the pawn does, so just keep checking.
	// Polling a cheap value every frame is often simpler than wiring up events for it.
	if (const ASeraphPlayerState* State = GetPlayerState<ASeraphPlayerState>())
	{
		if (!State->GetPlayerColor().Equals(AppliedColor))
		{
			ApplyPlayerColor(State->GetPlayerColor());
		}
	}

	// Health regen - server only; the new value replicates down on its own.
	if (HasAuthority() && !bIsDead && Health < MaxHealth && GetWorld()->GetTimeSeconds() - LastDamageTime > RegenDelay)
	{
		Health = FMath::Min(MaxHealth, Health + RegenPerSecond * DeltaSeconds);
	}
}

FVector ASeraphCharacter::GetMuzzleLocation() const
{
	// The gun cube is 60 units long and centred on its component, so its tip is 30 units forward.
	return GunMesh->GetComponentLocation() + GunMesh->GetForwardVector() * 30.f;
}

void ASeraphCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	// Only called on the machine that controls this pawn. The controller already added the mapping context.
	ASeraphPlayerController* PC = Cast<ASeraphPlayerController>(GetController());
	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!PC || !Input)
	{
		return;
	}

	PC->EnsureInputCreated();

	Input->BindAction(PC->GetMoveAction(), ETriggerEvent::Triggered, this, &ASeraphCharacter::Move);
	Input->BindAction(PC->GetLookAction(), ETriggerEvent::Triggered, this, &ASeraphCharacter::Look);
	Input->BindAction(PC->GetJumpAction(), ETriggerEvent::Started, this, &ACharacter::Jump);
	Input->BindAction(PC->GetJumpAction(), ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	Input->BindAction(PC->GetCrouchAction(), ETriggerEvent::Started, this, &ASeraphCharacter::StartCrouch);
	Input->BindAction(PC->GetCrouchAction(), ETriggerEvent::Completed, this, &ASeraphCharacter::StopCrouch);
	Input->BindAction(PC->GetFireAction(), ETriggerEvent::Started, this, &ASeraphCharacter::StartFire);
	Input->BindAction(PC->GetFireAction(), ETriggerEvent::Completed, this, &ASeraphCharacter::StopFire);
	Input->BindAction(PC->GetReloadAction(), ETriggerEvent::Started, this, &ASeraphCharacter::Reload);
}

void ASeraphCharacter::Move(const FInputActionValue& Value)
{
	if (bIsDead)
	{
		return;
	}
	const FVector2D Axis = Value.Get<FVector2D>();
	// These run locally; CharacterMovement sends the resulting moves to the server for you.
	AddMovementInput(GetActorForwardVector(), Axis.Y);
	AddMovementInput(GetActorRightVector(), Axis.X);
}

void ASeraphCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(Axis.Y);
}

void ASeraphCharacter::StartCrouch()
{
	Crouch();
}

void ASeraphCharacter::StopCrouch()
{
	UnCrouch();
}

void ASeraphCharacter::StartFire()
{
	if (!bIsDead)
	{
		Weapon->StartFire();
	}
}

void ASeraphCharacter::StopFire()
{
	Weapon->StopFire();
}

void ASeraphCharacter::Reload()
{
	if (!bIsDead)
	{
		Weapon->Reload();
	}
}

void ASeraphCharacter::OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnStartCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	LayoutBody(GetCharacterMovement()->GetCrouchedHalfHeight());
}

void ASeraphCharacter::OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnEndCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	LayoutBody(CapsuleHalfHeight);
}

void ASeraphCharacter::LayoutBody(float HalfHeight)
{
	// Positions are relative to GetMesh(), whose origin is always at the STANDING capsule centre
	// (ACharacter shifts it up when crouching), so the feet are always at -CapsuleHalfHeight.
	const float Feet = -CapsuleHalfHeight;
	const float Top = Feet + HalfHeight * 2.f;
	const float BodyHeight = HalfHeight * 2.f - HeadDiameter * 0.7f;
	const float Diameter = CapsuleRadius * 2.f / BasicShapeSize;

	BodyMesh->SetRelativeLocation(FVector(0.f, 0.f, Feet + BodyHeight * 0.5f));
	BodyMesh->SetRelativeScale3D(FVector(Diameter, Diameter, BodyHeight / BasicShapeSize));
	HeadMesh->SetRelativeLocation(FVector(0.f, 0.f, Top - HeadDiameter * 0.5f));
	AimPivot->SetRelativeLocation(FVector(0.f, 0.f, Feet + HalfHeight + EyeHeight));
}

float ASeraphCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	const ASeraphGameState* GS = GetWorld()->GetGameState<ASeraphGameState>();
	if (!HasAuthority() || bIsDead || (GS && GS->IsRoundOver()))
	{
		return 0.f;
	}

	bool bHeadshot = false;
	FVector HitDirection = -GetActorForwardVector();
	if (DamageEvent.IsOfType(FPointDamageEvent::ClassID))
	{
		const FPointDamageEvent& Point = static_cast<const FPointDamageEvent&>(DamageEvent);
		HitDirection = Point.ShotDirection;
		const float CapsuleTop = GetActorLocation().Z + GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		bHeadshot = Point.HitInfo.ImpactPoint.Z >= CapsuleTop - HeadZone;
	}

	const float Applied = Super::TakeDamage(DamageAmount * (bHeadshot ? HeadshotMultiplier : 1.f), DamageEvent, EventInstigator, DamageCauser);
	Health = FMath::Max(0.f, Health - Applied);
	LastDamageTime = GetWorld()->GetTimeSeconds();
	const bool bKilled = Health <= 0.f;

	// Tell ONLY the shooter they hit something (hit marker). A Client RPC on their controller does exactly that.
	ASeraphPlayerController* Shooter = Cast<ASeraphPlayerController>(EventInstigator);
	if (Shooter && Shooter != GetController())
	{
		Shooter->ClientHitConfirmed(bHeadshot, bKilled);
	}

	if (bKilled)
	{
		Die(EventInstigator, bHeadshot, HitDirection);
	}
	return Applied;
}

void ASeraphCharacter::FellOutOfWorld(const UDamageType& DamageType)
{
	// Deliberately NOT calling Super, which would Destroy() us.
	if (HasAuthority() && !bIsDead)
	{
		Health = 0.f;
		Die(nullptr, false, FVector::UpVector);
	}
}

void ASeraphCharacter::Die(AController* Killer, bool bHeadshot, const FVector& HitDirection)
{
	// Server only. Set the "extra info" first, then the flag that triggers OnRep_IsDead.
	DeathImpulse = HitDirection.GetSafeNormal() * 900.f + FVector(0.f, 0.f, 450.f);
	bDiedFromHeadshot = bHeadshot;
	bIsDead = true;
	OnRep_IsDead(); // the server doesn't get OnRep callbacks, so run the visuals by hand (the listen-server host needs them)

	if (ASeraphGameMode* GameMode = GetWorld()->GetAuthGameMode<ASeraphGameMode>())
	{
		GameMode->PlayerKilled(GetController(), Killer, bHeadshot);
	}
}

void ASeraphCharacter::OnRep_IsDead()
{
	if (!bIsDead)
	{
		return;
	}

	Weapon->StopFire();
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GunMesh->SetVisibility(false);

	// Turn a mesh into a loose physics object and send it flying.
	auto Launch = [](UStaticMeshComponent* Part, const FVector& Velocity, const FVector& Spin)
	{
		Part->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		Part->SetOwnerNoSee(false);
		Part->SetCollisionProfileName(UCollisionProfile::PhysicsActor_ProfileName);
		Part->SetSimulatePhysics(true);
		Part->SetPhysicsLinearVelocity(Velocity);
		Part->SetPhysicsAngularVelocityInDegrees(Spin);
	};

	// Local physics on each machine, not replicated - bodies may land differently per player. Fine for confetti.
	const FVector Impulse = DeathImpulse;
	if (bDiedFromHeadshot)
	{
		// The head pops off and goes for a ride of its own.
		Launch(HeadMesh, Impulse * 0.8f + FVector(0.f, 0.f, 700.f), FVector(FMath::FRandRange(-720.f, 720.f), 720.f, 0.f));
	}
	else
	{
		HeadMesh->AttachToComponent(BodyMesh, FAttachmentTransformRules::KeepWorldTransform);
		HeadMesh->SetOwnerNoSee(false);
	}
	LeftEye->SetOwnerNoSee(false);
	RightEye->SetOwnerNoSee(false);
	Launch(BodyMesh, Impulse, FVector(FMath::FRandRange(-360.f, 360.f), FMath::FRandRange(-360.f, 360.f), 0.f));
}
