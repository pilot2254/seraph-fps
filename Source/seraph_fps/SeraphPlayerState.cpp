#include "SeraphPlayerState.h"

#include "Net/UnrealNetwork.h"

void ASeraphPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// Every UPROPERTY(Replicated) must be registered here, or it silently won't replicate.
	DOREPLIFETIME(ASeraphPlayerState, Kills);
	DOREPLIFETIME(ASeraphPlayerState, Deaths);
	DOREPLIFETIME(ASeraphPlayerState, PlayerColor);
}

void ASeraphPlayerState::ResetForNewRound()
{
	Kills = 0;
	Deaths = 0;
	KillStreak = 0;
	MultiKillCount = 0;
	LastKillTime = -100.0;
}
