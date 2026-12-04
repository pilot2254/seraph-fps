#include "SeraphGameLayout.h"

#include "SeraphHUDWidget.h"
#include "SeraphPauseMenu.h"
#include "SeraphScoreboardWidget.h"
#include "SeraphGameState.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Widgets/CommonActivatableWidgetContainer.h"

void USeraphGameLayout::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UWidgetTree& Tree = *WidgetTree;
	UOverlay* Root = Tree.ConstructWidget<UOverlay>(UOverlay::StaticClass());
	WidgetTree->RootWidget = Root;

	auto AddLayer = [Root](UWidget* Layer)
	{
		UOverlaySlot* LayerSlot = Root->AddChildToOverlay(Layer);
		LayerSlot->SetHorizontalAlignment(HAlign_Fill);
		LayerSlot->SetVerticalAlignment(VAlign_Fill);
	};

	GameStack = Tree.ConstructWidget<UCommonActivatableWidgetStack>(UCommonActivatableWidgetStack::StaticClass(), TEXT("GameStack"));
	AddLayer(GameStack);

	Scoreboard = Tree.ConstructWidget<USeraphScoreboardWidget>(USeraphScoreboardWidget::StaticClass(), TEXT("Scoreboard"));
	Scoreboard->SetVisibility(ESlateVisibility::Collapsed);
	AddLayer(Scoreboard);

	MenuStack = Tree.ConstructWidget<UCommonActivatableWidgetStack>(UCommonActivatableWidgetStack::StaticClass(), TEXT("MenuStack"));
	AddLayer(MenuStack);
}

void USeraphGameLayout::NativeConstruct()
{
	Super::NativeConstruct();

	// Push the HUD once we're actually on screen (the stack activates whatever is on top).
	if (!bHudPushed)
	{
		GameStack->AddWidget<USeraphHUDWidget>(USeraphHUDWidget::StaticClass());
		bHudPushed = true;
	}
}

void USeraphGameLayout::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const ASeraphGameState* GS = GetWorld()->GetGameState<ASeraphGameState>();
	const bool bRoundOver = GS && GS->IsRoundOver();
	const bool bMenuOpen = MenuStack->GetActiveWidget() != nullptr;
	const bool bShow = (bScoreboardHeld || bRoundOver) && !bMenuOpen;

	const ESlateVisibility Wanted = bShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
	if (Scoreboard->GetVisibility() != Wanted)
	{
		Scoreboard->SetVisibility(Wanted);
		if (bShow)
		{
			Scoreboard->Refresh();
		}
	}
}

void USeraphGameLayout::SetScoreboardHeld(bool bHeld)
{
	bScoreboardHeld = bHeld;
}

void USeraphGameLayout::TogglePauseMenu()
{
	if (UCommonActivatableWidget* Active = MenuStack->GetActiveWidget())
	{
		Active->DeactivateWidget();
	}
	else
	{
		MenuStack->AddWidget<USeraphPauseMenu>(USeraphPauseMenu::StaticClass());
	}
}
