#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "SeraphHUDWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UCommonTextBlock;
class UProgressBar;
class UVerticalBox;
class UWidget;
class ASeraphGameState;
struct FSeraphKillInfo;

/**
 * The in-game HUD: crosshair, hit markers, health, ammo, round clock, mini leaderboard,
 * kill feed and big announcements.
 *
 * It's a CommonActivatableWidget so CommonUI knows "while this is the top screen, the game
 * owns the mouse" (see GetDesiredInputConfig). When the pause menu opens above it, CommonUI
 * switches to menu input, and switches back when the menu closes.
 *
 * Two ways the HUD gets data, both worth knowing:
 *   - Polling (NativeTick): health, ammo, timer. Replicated values that change all the time.
 *   - Events (delegates):   kills, announcements, hit markers. One-off moments that would be
 *                           easy to miss by polling.
 */
UCLASS()
class SERAPH_FPS_API USeraphHUDWidget : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	void BuildTree();
	void TryBindEvents();
	void HandleKill(const FSeraphKillInfo& Info);
	void HandleAnnouncement(const FString& Text, const FLinearColor& Color);
	void HandleHitConfirmed(bool bHeadshot, bool bKill);
	void UpdateCrosshair(float SpreadDegrees, float DeltaTime);
	void UpdateMiniBoard(const ASeraphGameState* GS);

	UPROPERTY(Transient) TObjectPtr<UCanvasPanel> Canvas;
	UPROPERTY(Transient) TArray<TObjectPtr<UBorder>> CrosshairBars;
	UPROPERTY(Transient) TArray<TObjectPtr<UBorder>> HitMarkerBars;
	UPROPERTY(Transient) TObjectPtr<UBorder> DamageFlash;
	UPROPERTY(Transient) TObjectPtr<UWidget> AliveGroup;
	UPROPERTY(Transient) TObjectPtr<UCommonTextBlock> HealthText;
	UPROPERTY(Transient) TObjectPtr<UProgressBar> HealthBar;
	UPROPERTY(Transient) TObjectPtr<UCommonTextBlock> AmmoText;
	UPROPERTY(Transient) TObjectPtr<UCommonTextBlock> AmmoSubText;
	UPROPERTY(Transient) TObjectPtr<UCommonTextBlock> TimerText;
	UPROPERTY(Transient) TObjectPtr<UCommonTextBlock> GoalText;
	UPROPERTY(Transient) TObjectPtr<UVerticalBox> MiniBoard;
	UPROPERTY(Transient) TObjectPtr<UVerticalBox> KillFeed;
	UPROPERTY(Transient) TObjectPtr<UCommonTextBlock> AnnounceText;
	UPROPERTY(Transient) TObjectPtr<UCommonTextBlock> PersonalText;
	UPROPERTY(Transient) TObjectPtr<UCommonTextBlock> DeathText;

	/** Kill feed lines and when they were added, so old ones can be removed. */
	UPROPERTY(Transient) TArray<TObjectPtr<UWidget>> FeedEntries;
	TArray<double> FeedTimes;

	TWeakObjectPtr<ASeraphGameState> BoundGameState;
	bool bBoundController = false;

	double Now = 0.0;
	double AnnounceTime = -100.0;
	double PersonalTime = -100.0;
	double HitMarkerTime = -100.0;
	FLinearColor HitMarkerColor = FLinearColor::White;
	float LastHealth = -1.f;
	float DamageFlashAlpha = 0.f;
	float CrosshairGap = 6.f;
	float MiniBoardTimer = 0.f;
	FString LastKillerName;
	bool bLastDeathWasVoid = false;
};
