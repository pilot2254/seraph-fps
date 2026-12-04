#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "SeraphHUD.generated.h"

class USeraphGameLayout;

/**
 * AHUD exists only on the machine of the player it belongs to - a handy, always-local
 * owner for the UI. It doesn't draw anything itself any more: it just creates the
 * CommonUI layout widget and forwards a couple of requests to it.
 */
UCLASS()
class SERAPH_FPS_API ASeraphHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;

	void SetScoreboardHeld(bool bHeld);
	void TogglePauseMenu();

private:
	UPROPERTY(Transient)
	TObjectPtr<USeraphGameLayout> Layout;
};
