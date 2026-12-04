#include "SeraphTracer.h"

#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float TracerSpeed = 30000.f;   // units per second
	constexpr float StreakLength = 600.f;
	constexpr float ImpactDuration = 0.15f;
	constexpr float Glow = 12.f;             // emissive multiplier, makes the colour bloom
}

ASeraphTracer::ASeraphTracer()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = false;
	InitialLifeSpan = 2.f; // safety net

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GlowFinder(TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial"));

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	auto SetupMesh = [&](UStaticMeshComponent* Mesh, UStaticMesh* Asset)
	{
		Mesh->SetupAttachment(Root);
		Mesh->SetStaticMesh(Asset);
		Mesh->SetMaterial(0, GlowFinder.Object);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->CastShadow = false;
	};

	Streak = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Streak"));
	SetupMesh(Streak, CubeFinder.Object);

	Impact = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Impact"));
	SetupMesh(Impact, SphereFinder.Object);
	Impact->SetUsingAbsoluteLocation(true);
	Impact->SetVisibility(false);
}

void ASeraphTracer::Init(const FVector& InStart, const FVector& InEnd, const FLinearColor& Color, bool bInHit)
{
	Start = InStart;
	Direction = (InEnd - InStart).GetSafeNormal();
	Distance = FVector::Dist(InStart, InEnd);
	bHit = bInHit;

	SetActorLocationAndRotation(Start, Direction.Rotation());
	Streak->SetRelativeScale3D(FVector::ZeroVector);
	Impact->SetWorldLocation(InEnd);

	const FLinearColor Emissive = Color * Glow;
	Streak->CreateAndSetMaterialInstanceDynamic(0)->SetVectorParameterValue(TEXT("Color"), Emissive);
	Impact->CreateAndSetMaterialInstanceDynamic(0)->SetVectorParameterValue(TEXT("Color"), Emissive);
}

void ASeraphTracer::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Travelled += TracerSpeed * DeltaSeconds;

	// Head and tail both move at bullet speed and both stop at the target, so the streak
	// "drains" into the impact point instead of sitting there. (The bug was measuring the tail
	// from the clamped head - once the head stopped, the tail stopped too.)
	const float Head = FMath::Min(Travelled, Distance);
	const float Tail = FMath::Clamp(Travelled - StreakLength, 0.f, Distance);

	// Pop the impact the moment the head arrives.
	if (bHit && ImpactAge < 0.f && Head >= Distance)
	{
		ImpactAge = 0.f;
		Impact->SetVisibility(true);
	}

	bool bImpactDone = !bHit;
	if (ImpactAge >= 0.f)
	{
		ImpactAge += DeltaSeconds;
		const float Alpha = FMath::Clamp(ImpactAge / ImpactDuration, 0.f, 1.f);
		Impact->SetWorldScale3D(FVector(FMath::Lerp(0.1f, 0.5f, Alpha) * (1.f - Alpha * 0.8f)));
		bImpactDone = ImpactAge >= ImpactDuration;
		if (bImpactDone)
		{
			Impact->SetVisibility(false);
		}
	}

	const bool bStreakDone = Tail >= Distance - 1.f;
	if (bStreakDone)
	{
		Streak->SetVisibility(false);
	}
	else
	{
		// The cube is 100 units long; stretch it between Tail and Head along the actor's X axis.
		Streak->SetRelativeLocation(FVector((Head + Tail) * 0.5f, 0.f, 0.f));
		Streak->SetRelativeScale3D(FVector(FMath::Max(Head - Tail, 1.f) / 100.f, 0.025f, 0.025f));
	}

	if (bStreakDone && bImpactDone)
	{
		Destroy();
	}
}
