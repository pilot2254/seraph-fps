#include "SeraphButton.h"

#include "SeraphUI.h"
#include "Blueprint/WidgetTree.h"
#include "CommonTextBlock.h"
#include "Components/Border.h"
#include "Components/SizeBox.h"

namespace
{
	const FLinearColor IdleColor(1.f, 1.f, 1.f, 0.08f);
	const FLinearColor HoverColor(1.f, 0.8f, 0.15f, 0.95f);
}

void USeraphButton::NativeOnInitialized()
{
	// Build BEFORE Super, see the header comment.
	Background = SeraphUI::Box(*WidgetTree, IdleColor, FMargin(40.f, 14.f));
	Label = SeraphUI::Text(*WidgetTree, PendingLabel, 22);
	Label->SetJustification(ETextJustify::Center);
	Background->SetContent(Label);
	Background->SetHorizontalAlignment(HAlign_Center);
	WidgetTree->RootWidget = SeraphUI::Sized(*WidgetTree, Background, 340.f);

	Super::NativeOnInitialized();
}

void USeraphButton::SetLabel(const FString& InLabel)
{
	PendingLabel = InLabel;
	SeraphUI::SetText(Label, InLabel);
}

void USeraphButton::NativeOnHovered()
{
	Super::NativeOnHovered();
	Background->SetBrushColor(HoverColor);
	Label->SetColorAndOpacity(FSlateColor(FLinearColor::Black));
}

void USeraphButton::NativeOnUnhovered()
{
	Super::NativeOnUnhovered();
	Background->SetBrushColor(IdleColor);
	Label->SetColorAndOpacity(FSlateColor(FLinearColor::White));
}
