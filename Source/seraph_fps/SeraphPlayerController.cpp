#include "SeraphPlayerController.h"

#include "SeraphHUD.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

namespace
{
	UInputAction* MakeAction(UObject* Outer, FName Name, EInputActionValueType Type)
	{
		UInputAction* Action = NewObject<UInputAction>(Outer, Name);
		Action->ValueType = Type;
		return Action;
	}
}

void ASeraphPlayerController::EnsureInputCreated()
{
	if (MappingContext)
	{
		return;
	}

	MoveAction       = MakeAction(this, TEXT("IA_Move"),       EInputActionValueType::Axis2D);
	LookAction       = MakeAction(this, TEXT("IA_Look"),       EInputActionValueType::Axis2D);
	JumpAction       = MakeAction(this, TEXT("IA_Jump"),       EInputActionValueType::Boolean);
	CrouchAction     = MakeAction(this, TEXT("IA_Crouch"),     EInputActionValueType::Boolean);
	FireAction       = MakeAction(this, TEXT("IA_Fire"),       EInputActionValueType::Boolean);
	ReloadAction     = MakeAction(this, TEXT("IA_Reload"),     EInputActionValueType::Boolean);
	ScoreboardAction = MakeAction(this, TEXT("IA_Scoreboard"), EInputActionValueType::Boolean);
	PauseAction      = MakeAction(this, TEXT("IA_Pause"),      EInputActionValueType::Boolean);

	MappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Default"));

	// WASD -> one 2D vector. A key on its own produces (1,0,0) - X only.
	// Swizzle moves that 1 into Y (forward/back), Negate flips the sign.
	// Result: X = right(+)/left(-), Y = forward(+)/back(-).
	auto Swizzle = [this]() { return NewObject<UInputModifierSwizzleAxis>(this); };
	auto Negate  = [this]() { return NewObject<UInputModifierNegate>(this); };

	MappingContext->MapKey(MoveAction, EKeys::D);
	MappingContext->MapKey(MoveAction, EKeys::A).Modifiers.Add(Negate());
	MappingContext->MapKey(MoveAction, EKeys::W).Modifiers.Add(Swizzle());
	{
		FEnhancedActionKeyMapping& S = MappingContext->MapKey(MoveAction, EKeys::S);
		S.Modifiers.Add(Swizzle());
		S.Modifiers.Add(Negate());
	}

	// Mouse: up should look up, but pitch input works the other way round, so flip Y only.
	{
		UInputModifierNegate* FlipY = Negate();
		FlipY->bX = false;
		FlipY->bY = true;
		FlipY->bZ = false;
		MappingContext->MapKey(LookAction, EKeys::Mouse2D).Modifiers.Add(FlipY);
	}

	MappingContext->MapKey(JumpAction, EKeys::SpaceBar);
	MappingContext->MapKey(CrouchAction, EKeys::LeftControl);
	MappingContext->MapKey(CrouchAction, EKeys::C);
	MappingContext->MapKey(FireAction, EKeys::LeftMouseButton);
	MappingContext->MapKey(ReloadAction, EKeys::R);
	MappingContext->MapKey(ScoreboardAction, EKeys::Tab);
	// Esc stops Play-In-Editor before the game sees it, so P works too.
	MappingContext->MapKey(PauseAction, EKeys::Escape);
	MappingContext->MapKey(PauseAction, EKeys::P);
}

void ASeraphPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	EnsureInputCreated();

	// The mapping context belongs to the local player, so it survives dying and respawning.
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Subsystem->AddMappingContext(MappingContext, 0);
	}

	if (UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(InputComponent))
	{
		Input->BindAction(ScoreboardAction, ETriggerEvent::Started, this, &ASeraphPlayerController::ShowScoreboard);
		Input->BindAction(ScoreboardAction, ETriggerEvent::Completed, this, &ASeraphPlayerController::HideScoreboard);
		Input->BindAction(PauseAction, ETriggerEvent::Started, this, &ASeraphPlayerController::TogglePauseMenu);
	}
}

void ASeraphPlayerController::ClientHitConfirmed_Implementation(bool bHeadshot, bool bKill)
{
	OnHitConfirmed.Broadcast(bHeadshot, bKill);
}

void ASeraphPlayerController::ShowScoreboard()
{
	if (ASeraphHUD* SeraphHUD = GetHUD<ASeraphHUD>())
	{
		SeraphHUD->SetScoreboardHeld(true);
	}
}

void ASeraphPlayerController::HideScoreboard()
{
	if (ASeraphHUD* SeraphHUD = GetHUD<ASeraphHUD>())
	{
		SeraphHUD->SetScoreboardHeld(false);
	}
}

void ASeraphPlayerController::TogglePauseMenu()
{
	if (ASeraphHUD* SeraphHUD = GetHUD<ASeraphHUD>())
	{
		SeraphHUD->TogglePauseMenu();
	}
}
