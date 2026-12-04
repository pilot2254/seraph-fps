#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameMode.h"
#include "SeraphGameMode.generated.h"

class ASeraphGameState;
class ASeraphPlayerState;

/**
 * The GameMode only exists on the SERVER. Clients never have one, so it's the
 * place for rules: who spawns where, who scored, when the round ends.
 * Anything clients need to know goes into GameState / PlayerState, which replicate.
 *
 * Rules: free-for-all. First to KillsToWin, or most kills when the clock runs out.
 * Then a short scoreboard break and everything resets.
 */
UCLASS()
class SERAPH_FPS_API ASeraphGameMode : public AGameMode
{
	GENERATED_BODY()

public:
	ASeraphGameMode();

	virtual void StartPlay() override;
	virtual void PostLogin(APlayerController* NewPlayer) override;

	/** Called by a character when it dies. Killer is null when nobody gets credit. */
	void PlayerKilled(AController* Victim, AController* Killer, bool bHeadshot);

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Seraph")
	float RespawnDelay = 3.f;

	UPROPERTY(EditDefaultsOnly, Category = "Seraph")
	int32 KillsToWin = 20;

	UPROPERTY(EditDefaultsOnly, Category = "Seraph")
	int32 RoundSeconds = 300;

	UPROPERTY(EditDefaultsOnly, Category = "Seraph")
	float PostRoundSeconds = 10.f;

private:
	void StartRound(bool bRespawnEveryone);
	void EndRound(ASeraphPlayerState* Winner);
	void TickClock();
	void RespawnPlayer(TWeakObjectPtr<AController> Victim);
	void Announce(const FString& Text, const FLinearColor& Color);
	ASeraphGameState* GetSeraphGameState() const;

	FTimerHandle ClockTimer;
	FTimerHandle NextRoundTimer;
	int32 NextColorIndex = 0;
	bool bFirstBloodTaken = false;
};
