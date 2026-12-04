#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "SeraphPauseMenu.generated.h"

class USeraphButton;

/**
 * Esc / P menu. It's multiplayer, so the game keeps running behind it - "pause" only frees your mouse.
 *
 * Being an activatable widget, it asks CommonUI for Menu input while it's on top: the cursor appears,
 * mouse look stops, and the game stops receiving input. Closing it hands control back to the HUD.
 */
UCLASS()
class SERAPH_FPS_API USeraphPauseMenu : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeOnActivated() override;
	virtual void NativeOnDeactivated() override;
	virtual UWidget* NativeGetDesiredFocusTarget() const override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	void HandleResume();
	void HandleQuality();
	void HandleQuit();
	void RefreshQualityLabel();

	UPROPERTY(Transient) TObjectPtr<USeraphButton> ResumeButton;
	UPROPERTY(Transient) TObjectPtr<USeraphButton> QualityButton;
	UPROPERTY(Transient) TObjectPtr<USeraphButton> QuitButton;
};
