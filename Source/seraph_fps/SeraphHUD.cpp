#include "SeraphHUD.h"

#include "UI/SeraphGameLayout.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/PlayerController.h"

void ASeraphHUD::BeginPlay()
{
	Super::BeginPlay();

	if (PlayerOwner && PlayerOwner->IsLocalController())
	{
		Layout = CreateWidget<USeraphGameLayout>(PlayerOwner, USeraphGameLayout::StaticClass());
		Layout->AddToViewport();
	}
}

void ASeraphHUD::SetScoreboardHeld(bool bHeld)
{
	if (Layout)
	{
		Layout->SetScoreboardHeld(bHeld);
	}
}

void ASeraphHUD::TogglePauseMenu()
{
	if (Layout)
	{
		Layout->TogglePauseMenu();
	}
}
