#pragma once

#include "CoreMinimal.h"
#include "CommonUserWidget.h"
#include "SeraphScoreboardWidget.generated.h"

class UCommonTextBlock;
class UVerticalBox;
class UWidget;

/**
 * The leaderboard: every player, sorted by kills. Shown while holding Tab,
 * and automatically when a round ends (with the winner on top).
 *
 * All data comes from GameState->PlayerArray, which already replicates every PlayerState
 * to every client - so the scoreboard needs zero networking code of its own.
 */
UCLASS()
class SERAPH_FPS_API USeraphScoreboardWidget : public UCommonUserWidget
{
	GENERATED_BODY()

public:
	void Refresh();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	UWidget* MakeRow(const TArray<FString>& Cells, const FLinearColor& TextColor, const FLinearColor& Background, const FLinearColor* Swatch, int32 FontSize);

	UPROPERTY(Transient) TObjectPtr<UCommonTextBlock> Title;
	UPROPERTY(Transient) TObjectPtr<UCommonTextBlock> Subtitle;
	UPROPERTY(Transient) TObjectPtr<UVerticalBox> Rows;

	float RefreshTimer = 0.f;
};
