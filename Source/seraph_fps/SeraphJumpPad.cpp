#include "SeraphJumpPad.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

ASeraphJumpPad::ASeraphJumpPad()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GlowFinder(TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial"));

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	SetRootComponent(Trigger);
	Trigger->SetBoxExtent(FVector(70.f, 70.f, 30.f));
	Trigger->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

	PadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PadMesh"));
	PadMesh->SetupAttachment(Trigger);
	PadMesh->SetStaticMesh(CylinderFinder.Object);
	PadMesh->SetMaterial(0, GlowFinder.Object);
	PadMesh->SetRelativeLocation(FVector(0.f, 0.f, -25.f));
	PadMesh->SetRelativeScale3D(FVector(1.4f, 1.4f, 0.08f));
	PadMesh->SetCollisionProfileName(TEXT("BlockAll"));
}

void ASeraphJumpPad::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);

	ACharacter* Character = Cast<ACharacter>(OtherActor);
	if (Character && (Character->HasAuthority() || Character->IsLocallyControlled()))
	{
		Character->LaunchCharacter(GetActorRotation().RotateVector(LaunchVelocity), true, true);
	}
}
