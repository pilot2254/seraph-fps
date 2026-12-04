#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SeraphTracer.generated.h"

class UStaticMeshComponent;

/**
 * A glowing streak that flies from the muzzle to the impact point, then a little pop.
 *
 * Purely cosmetic and NOT replicated: every machine spawns its own copy
 * (the shooter right away, everyone else when the server's multicast arrives).
 * Because it starts at the muzzle and races away, it stays visually glued to the gun
 * even while you strafe - unlike a fixed debug line that hangs in the air.
 */
UCLASS(NotPlaceable)
class SERAPH_FPS_API ASeraphTracer : public AActor
{
	GENERATED_BODY()

public:
	ASeraphTracer();

	void Init(const FVector& InStart, const FVector& InEnd, const FLinearColor& Color, bool bInHit);

	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Streak;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Impact;

	FVector Start = FVector::ZeroVector;
	FVector Direction = FVector::ForwardVector;
	float Distance = 0.f;
	float Travelled = 0.f;
	float ImpactAge = -1.f;
	bool bHit = false;
};
