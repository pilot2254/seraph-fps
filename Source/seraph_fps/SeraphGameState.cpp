#include "SeraphGameState.h"

#include "SeraphPlayerState.h"
#include "Net/UnrealNetwork.h"

void ASeraphGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ASeraphGameState, Phase);
	DOREPLIFETIME(ASeraphGameState, TimeRemaining);
	DOREPLIFETIME(ASeraphGameState, KillsToWin);
	DOREPLIFETIME(ASeraphGameState, WinnerName);
}

void ASeraphGameState::MulticastKill_Implementation(const FSeraphKillInfo& Info)
{
	OnKill.Broadcast(Info);
}

void ASeraphGameState::MulticastAnnouncement_Implementation(const FString& Text, FLinearColor Color)
{
	OnAnnouncement.Broadcast(Text, Color);
}

TArray<ASeraphPlayerState*> ASeraphGameState::GetSortedPlayers() const
{
	TArray<ASeraphPlayerState*> Result;
	for (APlayerState* State : PlayerArray)
	{
		if (ASeraphPlayerState* Seraph = Cast<ASeraphPlayerState>(State))
		{
			Result.Add(Seraph);
		}
	}

	Result.Sort([](const ASeraphPlayerState& A, const ASeraphPlayerState& B)
	{
		if (A.GetKills() != B.GetKills())
		{
			return A.GetKills() > B.GetKills();
		}
		return A.GetDeaths() < B.GetDeaths();
	});
	return Result;
}
