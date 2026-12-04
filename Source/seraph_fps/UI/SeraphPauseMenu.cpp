#include "SeraphPauseMenu.h"

#include "SeraphButton.h"
#include "SeraphUI.h"
#include "Blueprint/WidgetTree.h"
#include "CommonTextBlock.h"
#include "Components/Border.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "Input/UIActionBindingHandle.h"
#include "Kismet/KismetSystemLibrary.h"

TOptional<FUIInputConfig> USeraphPauseMenu::GetDesiredInputConfig() const
{
	return FUIInputConfig(ECommonInputMode::Menu, EMouseCaptureMode::NoCapture);
}

void USeraphPauseMenu::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UWidgetTree& Tree = *WidgetTree;

	UOverlay* Root = Tree.ConstructWidget<UOverlay>(UOverlay::StaticClass());
	WidgetTree->RootWidget = Root;

	// Dim the game behind the menu.
	UOverlaySlot* DimSlot = Root->AddChildToOverlay(SeraphUI::Box(Tree, FLinearColor(0.f, 0.f, 0.f, 0.55f)));
	DimSlot->SetHorizontalAlignment(HAlign_Fill);
	DimSlot->SetVerticalAlignment(VAlign_Fill);

	UBorder* Panel = SeraphUI::Box(Tree, SeraphUI::PanelColor, FMargin(48.f, 36.f));
	UOverlaySlot* PanelSlot = Root->AddChildToOverlay(Panel);
	PanelSlot->SetHorizontalAlignment(HAlign_Center);
	PanelSlot->SetVerticalAlignment(VAlign_Center);

	UVerticalBox* Column = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Panel->SetContent(Column);

	UCommonTextBlock* Title = SeraphUI::Text(Tree, TEXT("PAUSED"), 44, SeraphUI::AccentColor);
	Column->AddChildToVerticalBox(Title)->SetHorizontalAlignment(HAlign_Center);
	UCommonTextBlock* Hint = SeraphUI::Text(Tree, TEXT("the match keeps going - watch your back"), 14, SeraphUI::MutedColor, false);
	Column->AddChildToVerticalBox(Hint)->SetPadding(FMargin(0.f, 4.f, 0.f, 28.f));

	ResumeButton = Tree.ConstructWidget<USeraphButton>(USeraphButton::StaticClass());
	ResumeButton->SetLabel(TEXT("RESUME"));
	Column->AddChildToVerticalBox(ResumeButton)->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));

	QualityButton = Tree.ConstructWidget<USeraphButton>(USeraphButton::StaticClass());
	Column->AddChildToVerticalBox(QualityButton)->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
	RefreshQualityLabel();

	QuitButton = Tree.ConstructWidget<USeraphButton>(USeraphButton::StaticClass());
	QuitButton->SetLabel(TEXT("QUIT GAME"));
	Column->AddChildToVerticalBox(QuitButton);

	// FCommonButtonEvent is a plain C++ event, so AddUObject works (no UFUNCTION needed).
	ResumeButton->OnClicked().AddUObject(this, &USeraphPauseMenu::HandleResume);
	QualityButton->OnClicked().AddUObject(this, &USeraphPauseMenu::HandleQuality);
	QuitButton->OnClicked().AddUObject(this, &USeraphPauseMenu::HandleQuit);
}

namespace
{
	const TCHAR* QualityNames[] = { TEXT("LOW"), TEXT("MEDIUM"), TEXT("HIGH"), TEXT("EPIC"), TEXT("CINEMATIC") };
}

void USeraphPauseMenu::RefreshQualityLabel()
{
	const int32 Level = GEngine->GetGameUserSettings()->GetOverallScalabilityLevel(); // -1 = mixed/custom
	QualityButton->SetLabel(FString::Printf(TEXT("GRAPHICS: %s"), Level >= 0 && Level < UE_ARRAY_COUNT(QualityNames) ? QualityNames[Level] : TEXT("CUSTOM")));
}

void USeraphPauseMenu::HandleQuality()
{
	// UGameUserSettings is Unreal's built-in "settings menu backend": scalability, resolution, vsync...
	// SaveSettings writes GameUserSettings.ini so the choice sticks between launches.
	UGameUserSettings* Settings = GEngine->GetGameUserSettings();
	const int32 Current = Settings->GetOverallScalabilityLevel();
	const int32 Next = (Current < 0 || Current >= UE_ARRAY_COUNT(QualityNames) - 1) ? 0 : Current + 1;
	Settings->SetOverallScalabilityLevel(Next);
	Settings->SetResolutionScaleNormalized(1.f); // render at full resolution; TSR does the anti-aliasing
	Settings->ApplySettings(false);
	Settings->SaveSettings();
	RefreshQualityLabel();
}

void USeraphPauseMenu::NativeOnActivated()
{
	Super::NativeOnActivated();
	if (APlayerController* PC = GetOwningPlayer())
	{
		PC->SetShowMouseCursor(true);
	}
}

void USeraphPauseMenu::NativeOnDeactivated()
{
	if (APlayerController* PC = GetOwningPlayer())
	{
		PC->SetShowMouseCursor(false);
	}
	Super::NativeOnDeactivated();
}

UWidget* USeraphPauseMenu::NativeGetDesiredFocusTarget() const
{
	// CommonUI focuses this when the menu activates - so gamepad/keyboard navigation starts on Resume.
	return ResumeButton;
}

FReply USeraphPauseMenu::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	// In Menu input mode the game's own Esc/P binding doesn't fire, so the menu closes itself.
	if (InKeyEvent.GetKey() == EKeys::Escape || InKeyEvent.GetKey() == EKeys::P)
	{
		DeactivateWidget();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void USeraphPauseMenu::HandleResume()
{
	DeactivateWidget(); // the stack it lives in removes it once it deactivates
}

void USeraphPauseMenu::HandleQuit()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}
