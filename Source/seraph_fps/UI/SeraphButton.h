#pragma once

#include "CoreMinimal.h"
#include "CommonButtonBase.h"
#include "SeraphButton.generated.h"

class UBorder;
class UCommonTextBlock;

/**
 * A CommonUI button with a text label. CommonButtonBase gives us click/hover/focus handling,
 * gamepad navigation and input-mode awareness; we only supply what's inside it.
 *
 * Trick for C++-only widgets: build the tree in NativeOnInitialized. UCommonButtonBase::Initialize
 * runs that first, THEN wraps whatever root we made inside its internal clickable button.
 */
UCLASS()
class SERAPH_FPS_API USeraphButton : public UCommonButtonBase
{
	GENERATED_BODY()

public:
	void SetLabel(const FString& InLabel);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeOnHovered() override;
	virtual void NativeOnUnhovered() override;

private:
	UPROPERTY(Transient) TObjectPtr<UBorder> Background;
	UPROPERTY(Transient) TObjectPtr<UCommonTextBlock> Label;
	FString PendingLabel;
};
