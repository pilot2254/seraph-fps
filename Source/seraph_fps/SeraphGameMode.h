#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameMode.h"
#include "SeraphGameMode.generated.h"

/**
 * The GameMode only exists on the SERVER. Clients never have one, so it's the
 * place for rules: who spawns where, who scored, when the match ends.
 * Anything clients need to know about the match goes in GameState instead.
 */
UCLASS()
class SERAPH_FPS_API ASeraphGameMode : public AGameMode
{
	GENERATED_BODY()

public:
	ASeraphGameMode();
};
