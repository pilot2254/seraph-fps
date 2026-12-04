#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "SeraphPlayerState.generated.h"

/**
 * One PlayerState per player, replicated to EVERYONE (unlike the controller).
 * That makes it the right place for things the scoreboard shows: name, ping, kills, deaths, colour.
 * It also survives the pawn dying, which the character doesn't.
 */
UCLASS()
class SERAPH_FPS_API ASeraphPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// --- Server only. Changing a Replicated variable on the server is all it takes to send it to clients. ---
	void AddKill() { ++Kills; }
	void AddDeath() { ++Deaths; }
	void SetPlayerColor(const FLinearColor& Color) { PlayerColor = Color; }
	void ResetForNewRound();

	/** Kills in a row without dying. Server-only bookkeeping, nobody else needs it. */
	int32 KillStreak = 0;
	/** Kills within a few seconds of each other (double kill, triple kill...). */
	int32 MultiKillCount = 0;
	double LastKillTime = -100.0;

	// --- Anyone ---
	int32 GetKills() const { return Kills; }
	int32 GetDeaths() const { return Deaths; }
	const FLinearColor& GetPlayerColor() const { return PlayerColor; }

private:
	UPROPERTY(Replicated)
	int32 Kills = 0;

	UPROPERTY(Replicated)
	int32 Deaths = 0;

	UPROPERTY(Replicated)
	FLinearColor PlayerColor = FLinearColor::White;
};
