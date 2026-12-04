#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameState.h"
#include "SeraphGameState.generated.h"

class ASeraphPlayerState;

UENUM()
enum class ESeraphRoundPhase : uint8
{
	Playing,
	PostRound,
};

/** One line in the kill feed. USTRUCT + UPROPERTY so it can be sent in an RPC. */
USTRUCT()
struct FSeraphKillInfo
{
	GENERATED_BODY()

	/** Empty when nobody gets the credit (fell out of the world). */
	UPROPERTY() FString KillerName;
	UPROPERTY() FString VictimName;
	UPROPERTY() FLinearColor KillerColor = FLinearColor::White;
	UPROPERTY() FLinearColor VictimColor = FLinearColor::White;
	UPROPERTY() bool bHeadshot = false;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnSeraphKill, const FSeraphKillInfo&);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnSeraphAnnouncement, const FString& /*Text*/, const FLinearColor& /*Color*/);

/**
 * GameState: exists on the server AND every client, replicated to everyone.
 * The GameMode (server only) makes the decisions; the GameState is how clients find out.
 * It already holds PlayerArray - every PlayerState in the game - which is what the scoreboard reads.
 */
UCLASS()
class SERAPH_FPS_API ASeraphGameState : public AGameState
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Server -> everyone: someone died. Reliable because the kill feed shouldn't skip entries. */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastKill(const FSeraphKillInfo& Info);

	/** Server -> everyone: big text in the middle of the screen ("DOUBLE KILL"). */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastAnnouncement(const FString& Text, FLinearColor Color);

	/** UI subscribes to these. Plain C++ delegates: they only fire locally, they don't replicate. */
	FOnSeraphKill OnKill;
	FOnSeraphAnnouncement OnAnnouncement;

	/** Best player first: most kills, then fewest deaths. */
	TArray<ASeraphPlayerState*> GetSortedPlayers() const;

	bool IsRoundOver() const { return Phase == ESeraphRoundPhase::PostRound; }

	// Written by the GameMode on the server, read by the UI on clients.
	UPROPERTY(Replicated) ESeraphRoundPhase Phase = ESeraphRoundPhase::Playing;
	UPROPERTY(Replicated) int32 TimeRemaining = 0;
	UPROPERTY(Replicated) int32 KillsToWin = 0;
	UPROPERTY(Replicated) FString WinnerName;
};
