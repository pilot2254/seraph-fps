#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "Layout/Margin.h"
#include "Widgets/Layout/Anchors.h"

class UBorder;
class UCanvasPanel;
class UCanvasPanelSlot;
class UCommonTextBlock;
class USizeBox;
class UWidget;
class UWidgetTree;

/**
 * Small helpers for building widget trees in C++.
 *
 * Normally you'd lay widgets out in the UMG designer (Widget Blueprints). Every widget in the designer
 * is just a UObject, so code can build the exact same tree: WidgetTree->ConstructWidget<T>() creates a
 * widget, and adding it to a panel creates the "slot" that holds its layout (padding, alignment, anchors).
 */
namespace SeraphUI
{
	inline const FLinearColor PanelColor(0.02f, 0.02f, 0.035f, 0.85f);
	inline const FLinearColor RowColor(1.f, 1.f, 1.f, 0.04f);
	inline const FLinearColor HighlightColor(1.f, 0.8f, 0.15f, 0.18f);
	inline const FLinearColor AccentColor(1.f, 0.8f, 0.15f, 1.f);
	inline const FLinearColor MutedColor(0.65f, 0.67f, 0.72f, 1.f);

	FSlateFontInfo Font(int32 Size, bool bBold = true);

	UCommonTextBlock* Text(UWidgetTree& Tree, const FString& Value, int32 Size, const FLinearColor& Color = FLinearColor::White, bool bBold = true);

	/** Only touches the widget when the text actually changed (cheaper re-layout). */
	void SetText(UCommonTextBlock* Block, const FString& Value);

	/** A solid colour rectangle, optionally wrapping content. */
	UBorder* Box(UWidgetTree& Tree, const FLinearColor& Color, const FMargin& Padding = FMargin(0.f));

	USizeBox* Sized(UWidgetTree& Tree, UWidget* Content, float Width, float Height = 0.f);

	/** Add to a canvas with anchors, pivot (alignment) and offset; size comes from the content. */
	UCanvasPanelSlot* Place(UCanvasPanel* Canvas, UWidget* Widget, const FAnchors& Anchors, const FVector2D& Alignment, const FVector2D& Position);

	FString FormatTime(int32 Seconds);
}
