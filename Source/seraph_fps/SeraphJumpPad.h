#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SeraphJumpPad.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

/**
 * Drop one in your level (Place Actors panel -> search "SeraphJumpPad"), rotate it to aim.
 *
 * Networking note: a placed level actor exists on every machine already, so it doesn't need to replicate.
 * The overlap happens on both the server and the owning client (both simulate that player's movement),
 * and launching on both keeps them in agreement - so no correction snap.
 */
UCLASS()
class SERAPH_FPS_API ASeraphJumpPad : public AActor
{
	GENERATED_BODY()

public:
	ASeraphJumpPad();

	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

protected:
	/** Launch velocity in the pad's local space: X = forward, Z = up. */
	UPROPERTY(EditAnywhere, Category = "Jump Pad")
	FVector LaunchVelocity = FVector(900.f, 0.f, 1500.f);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UBoxComponent> Trigger;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> PadMesh;
};
