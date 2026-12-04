#include "SeraphCharacter.h"

#include "SeraphPlayerController.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float CapsuleRadius = 42.f;
	constexpr float CapsuleHalfHeight = 96.f;
	constexpr float EyeHeight = 64.f; // above capsule centre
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

	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	MoveComp->bOrientRotationToMovement = false;
	MoveComp->GetNavAgentPropertiesRef().bCanCrouch = true;
	MoveComp->MaxWalkSpeed = 600.f;
	MoveComp->MaxWalkSpeedCrouched = 300.f;
	MoveComp->JumpZVelocity = 450.f;
	MoveComp->AirControl = 0.3f;

	BaseEyeHeight = EyeHeight;
	CrouchedEyeHeight = EyeHeight * 0.5f;

	// ACharacter comes with a skeletal mesh slot we don't use.
	GetMesh()->SetVisibility(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(GetCapsuleComponent());
	BodyMesh->SetStaticMesh(CylinderFinder.Object);
	BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); // the capsule does collision
	BodyMesh->SetOwnerNoSee(true);
	UpdateBodyForHalfHeight(CapsuleHalfHeight);

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0.f, 0.f, EyeHeight));
	Camera->bUsePawnControlRotation = true; // camera follows the controller's pitch + yaw

	AimPivot = CreateDefaultSubobject<USceneComponent>(TEXT("AimPivot"));
	AimPivot->SetupAttachment(GetCapsuleComponent());
	AimPivot->SetRelativeLocation(FVector(0.f, 0.f, EyeHeight));

	// A long thin box, sitting low and to the right like a held rifle.
	GunMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GunMesh"));
	GunMesh->SetupAttachment(AimPivot);
	GunMesh->SetStaticMesh(CubeFinder.Object);
	GunMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GunMesh->SetRelativeLocation(FVector(45.f, 20.f, -18.f));
	GunMesh->SetRelativeScale3D(FVector(0.6f, 0.06f, 0.08f));
	GunMesh->CastShadow = false;
}

void ASeraphCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Owner: comes from the controller. Everyone else: from the replicated RemoteViewPitch.
	const float AimPitch = GetBaseAimRotation().Pitch;
	AimPivot->SetRelativeRotation(FRotator(AimPitch, 0.f, 0.f));
}

void ASeraphCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	// Only called on the machine that controls this pawn (a listen-server host for its own pawn, or the owning client).
	ASeraphPlayerController* PC = Cast<ASeraphPlayerController>(GetController());
	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!PC || !Input)
	{
		return;
	}

	PC->EnsureInputCreated();

	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
	{
		Subsystem->ClearAllMappings();
		Subsystem->AddMappingContext(PC->GetMappingContext(), 0);
	}

	Input->BindAction(PC->GetMoveAction(), ETriggerEvent::Triggered, this, &ASeraphCharacter::Move);
	Input->BindAction(PC->GetLookAction(), ETriggerEvent::Triggered, this, &ASeraphCharacter::Look);
	Input->BindAction(PC->GetJumpAction(), ETriggerEvent::Started, this, &ACharacter::Jump);
	Input->BindAction(PC->GetJumpAction(), ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	Input->BindAction(PC->GetCrouchAction(), ETriggerEvent::Started, this, &ASeraphCharacter::StartCrouch);
	Input->BindAction(PC->GetCrouchAction(), ETriggerEvent::Completed, this, &ASeraphCharacter::StopCrouch);
	// Fire gets bound in the weapon milestone.
}

void ASeraphCharacter::Move(const FInputActionValue& Value)
{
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

void ASeraphCharacter::OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnStartCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	UpdateBodyForHalfHeight(GetCharacterMovement()->GetCrouchedHalfHeight());
}

void ASeraphCharacter::OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnEndCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	UpdateBodyForHalfHeight(CapsuleHalfHeight);
}

void ASeraphCharacter::UpdateBodyForHalfHeight(float HalfHeight)
{
	// Stretch the 100x100 cylinder to fill the capsule.
	const float Diameter = CapsuleRadius * 2.f / BasicShapeSize;
	BodyMesh->SetRelativeScale3D(FVector(Diameter, Diameter, HalfHeight * 2.f / BasicShapeSize));
}
