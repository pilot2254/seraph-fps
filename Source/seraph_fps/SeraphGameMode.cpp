#include "SeraphGameMode.h"

#include "SeraphCharacter.h"
#include "SeraphGameState.h"
#include "SeraphHUD.h"
#include "SeraphPlayerController.h"
#include "SeraphPlayerState.h"
#include "EngineUtils.h"
#include "TimerManager.h"

namespace
{
	// Loud, easy-to-tell-apart colours. Player N gets colour N.
	const FLinearColor PlayerPalette[] =
	{
		FLinearColor(1.00f, 0.25f, 0.20f), // red
		FLinearColor(0.15f, 0.55f, 1.00f), // blue
		FLinearColor(0.20f, 0.90f, 0.30f), // green
		FLinearColor(1.00f, 0.80f, 0.10f), // yellow
		FLinearColor(0.80f, 0.30f, 1.00f), // purple
		FLinearColor(1.00f, 0.50f, 0.05f), // orange
		FLinearColor(0.10f, 0.95f, 0.95f), // cyan
		FLinearColor(1.00f, 0.40f, 0.75f), // pink
	};

	constexpr double MultiKillWindow = 4.0; // seconds between kills to keep a multi-kill going

	const FLinearColor AnnounceGold(1.f, 0.8f, 0.15f);
	const FLinearColor AnnounceRed(1.f, 0.3f, 0.2f);
}

ASeraphGameMode::ASeraphGameMode()
{
	DefaultPawnClass = ASeraphCharacter::StaticClass();
	PlayerControllerClass = ASeraphPlayerController::StaticClass();
	PlayerStateClass = ASeraphPlayerState::StaticClass();
	GameStateClass = ASeraphGameState::StaticClass();
	HUDClass = ASeraphHUD::StaticClass(); // the server tells each client which HUD class to create

	// AGameMode waits for a "start match" call by default; start as soon as anyone joins.
	bDelayedStart = false;
}

ASeraphGameState* ASeraphGameMode::GetSeraphGameState() const
{
	return GetGameState<ASeraphGameState>();
}

void ASeraphGameMode::StartPlay()
{
	Super::StartPlay();

	StartRound(/*bRespawnEveryone*/ false); // players spawn normally the first time
	GetWorldTimerManager().SetTimer(ClockTimer, this, &ASeraphGameMode::TickClock, 1.f, true);
}

void ASeraphGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	if (ASeraphPlayerState* State = NewPlayer->GetPlayerState<ASeraphPlayerState>())
	{
		State->SetPlayerColor(PlayerPalette[NextColorIndex % UE_ARRAY_COUNT(PlayerPalette)]);
		++NextColorIndex;
	}
}

void ASeraphGameMode::Announce(const FString& Text, const FLinearColor& Color)
{
	if (ASeraphGameState* GS = GetSeraphGameState())
	{
		GS->MulticastAnnouncement(Text, Color);
	}
}

void ASeraphGameMode::PlayerKilled(AController* Victim, AController* Killer, bool bHeadshot)
{
	ASeraphGameState* GS = GetSeraphGameState();
	if (!GS || GS->IsRoundOver())
	{
		return;
	}

	ASeraphPlayerState* VictimState = Victim ? Victim->GetPlayerState<ASeraphPlayerState>() : nullptr;
	ASeraphPlayerState* KillerState = (Killer && Killer != Victim) ? Killer->GetPlayerState<ASeraphPlayerState>() : nullptr;

	FSeraphKillInfo Info;
	Info.bHeadshot = bHeadshot;

	int32 EndedStreak = 0;
	if (VictimState)
	{
		VictimState->AddDeath();
		EndedStreak = VictimState->KillStreak;
		VictimState->KillStreak = 0;
		VictimState->MultiKillCount = 0;
		Info.VictimName = VictimState->GetPlayerName();
		Info.VictimColor = VictimState->GetPlayerColor();
	}

	if (KillerState)
	{
		KillerState->AddKill();
		++KillerState->KillStreak;

		const double Now = GetWorld()->GetTimeSeconds();
		KillerState->MultiKillCount = (Now - KillerState->LastKillTime <= MultiKillWindow) ? KillerState->MultiKillCount + 1 : 1;
		KillerState->LastKillTime = Now;

		Info.KillerName = KillerState->GetPlayerName();
		Info.KillerColor = KillerState->GetPlayerColor();
	}

	GS->MulticastKill(Info);

	// Hype. Only the most exciting thing that just happened gets announced.
	if (KillerState)
	{
		const FString& Name = Info.KillerName;
		const int32 Multi = KillerState->MultiKillCount;
		const int32 Streak = KillerState->KillStreak;

		if (!bFirstBloodTaken)
		{
			bFirstBloodTaken = true;
			Announce(FString::Printf(TEXT("FIRST BLOOD  -  %s"), *Name), AnnounceRed);
		}
		else if (Multi >= 4)
		{
			Announce(FString::Printf(TEXT("%s  -  MEGA KILL x%d"), *Name, Multi), AnnounceGold);
		}
		else if (Multi == 3)
		{
			Announce(FString::Printf(TEXT("%s  -  TRIPLE KILL"), *Name), AnnounceGold);
		}
		else if (Multi == 2)
		{
			Announce(FString::Printf(TEXT("%s  -  DOUBLE KILL"), *Name), AnnounceGold);
		}
		else if (EndedStreak >= 5)
		{
			Announce(FString::Printf(TEXT("%s SHUT DOWN %s"), *Name, *Info.VictimName), AnnounceRed);
		}
		else if (Streak == 10)
		{
			Announce(FString::Printf(TEXT("%s IS UNSTOPPABLE"), *Name), AnnounceGold);
		}
		else if (Streak == 5)
		{
			Announce(FString::Printf(TEXT("%s IS ON A RAMPAGE"), *Name), AnnounceGold);
		}

		if (KillerState->GetKills() >= KillsToWin)
		{
			EndRound(KillerState);
			return;
		}
	}

	if (Victim)
	{
		// Weak pointer: if the player quits during the delay, the timer just does nothing.
		FTimerHandle Handle;
		const FTimerDelegate Respawn = FTimerDelegate::CreateUObject(this, &ASeraphGameMode::RespawnPlayer, TWeakObjectPtr<AController>(Victim));
		GetWorldTimerManager().SetTimer(Handle, Respawn, RespawnDelay, false);
	}
}

void ASeraphGameMode::RespawnPlayer(TWeakObjectPtr<AController> Victim)
{
	AController* Controller = Victim.Get();
	const ASeraphGameState* GS = GetSeraphGameState();
	if (!Controller || !GS || GS->IsRoundOver())
	{
		return;
	}

	if (APawn* OldPawn = Controller->GetPawn())
	{
		const ASeraphCharacter* OldCharacter = Cast<ASeraphCharacter>(OldPawn);
		if (OldCharacter && !OldCharacter->IsDead())
		{
			return; // already alive again (a new round started during the delay)
		}

		// Leave the old body lying around for a few seconds, then let it clean itself up.
		Controller->UnPossess();
		OldPawn->SetLifeSpan(5.f);
	}

	// Spawns a fresh DefaultPawnClass at a PlayerStart and possesses it.
	RestartPlayer(Controller);
}

void ASeraphGameMode::TickClock()
{
	ASeraphGameState* GS = GetSeraphGameState();
	if (!GS || GS->IsRoundOver())
	{
		return;
	}

	GS->TimeRemaining = FMath::Max(0, GS->TimeRemaining - 1);
	if (GS->TimeRemaining == 0)
	{
		const TArray<ASeraphPlayerState*> Sorted = GS->GetSortedPlayers();
		EndRound(Sorted.Num() > 0 ? Sorted[0] : nullptr);
	}
	else if (GS->TimeRemaining == 60)
	{
		Announce(TEXT("ONE MINUTE LEFT"), FLinearColor::White);
	}
}

void ASeraphGameMode::EndRound(ASeraphPlayerState* Winner)
{
	ASeraphGameState* GS = GetSeraphGameState();
	GS->Phase = ESeraphRoundPhase::PostRound;
	GS->WinnerName = Winner ? Winner->GetPlayerName() : FString();

	Announce(Winner ? FString::Printf(TEXT("%s WINS THE ROUND"), *GS->WinnerName) : FString(TEXT("ROUND OVER")),
		Winner ? Winner->GetPlayerColor() : FLinearColor::White);

	GetWorldTimerManager().SetTimer(NextRoundTimer, FTimerDelegate::CreateUObject(this, &ASeraphGameMode::StartRound, true), PostRoundSeconds, false);
}

void ASeraphGameMode::StartRound(bool bRespawnEveryone)
{
	ASeraphGameState* GS = GetSeraphGameState();
	GS->Phase = ESeraphRoundPhase::Playing;
	GS->TimeRemaining = RoundSeconds;
	GS->KillsToWin = KillsToWin;
	GS->WinnerName.Empty();
	bFirstBloodTaken = false;

	if (!bRespawnEveryone)
	{
		return;
	}

	for (APlayerState* State : GS->PlayerArray)
	{
		if (ASeraphPlayerState* Seraph = Cast<ASeraphPlayerState>(State))
		{
			Seraph->ResetForNewRound();
		}
	}

	// Throw away every body (alive or dead) and spawn everyone fresh.
	for (TActorIterator<ASeraphCharacter> It(GetWorld()); It; ++It)
	{
		It->Destroy();
	}
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		if (APlayerController* PC = It->Get())
		{
			RestartPlayer(PC);
		}
	}

	Announce(TEXT("FIGHT!"), FLinearColor::White);
}
