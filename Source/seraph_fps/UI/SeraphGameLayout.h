#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "SeraphGameLayout.generated.h"

class UCommonActivatableWidgetStack;
class USeraphScoreboardWidget;

/**
 * The root of all in-game UI, in layers (bottom to top):
 *   GameStack   - the HUD
 *   Scoreboard  - shown while holding Tab, or when a round ends
 *   MenuStack   - pause menu
 *
 * The stacks are CommonUI's core idea: push an activatable widget and it becomes the active screen,
 * taking focus and setting the input mode; deactivate it and the one underneath takes over again.
 * Lyra (Epic's sample) uses the same layered setup.
 */
UCLASS()
class SERAPH_FPS_API USeraphGameLayout : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	void SetScoreboardHeld(bool bHeld);
	void TogglePauseMenu();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	UPROPERTY(Transient) TObjectPtr<UCommonActivatableWidgetStack> GameStack;
	UPROPERTY(Transient) TObjectPtr<UCommonActivatableWidgetStack> MenuStack;
	UPROPERTY(Transient) TObjectPtr<USeraphScoreboardWidget> Scoreboard;

	bool bScoreboardHeld = false;
	bool bHudPushed = false;
};
