#include "SeraphUI.h"

#include "Blueprint/WidgetTree.h"
#include "CommonTextBlock.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SizeBox.h"
#include "Styling/CoreStyle.h"

namespace SeraphUI
{
	FSlateFontInfo Font(int32 Size, bool bBold)
	{
		// Roboto ships with the engine; no font asset needed.
		FSlateFontInfo Info = FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size);
		Info.OutlineSettings.OutlineSize = FMath::Max(1, Size / 14);
		Info.OutlineSettings.OutlineColor = FLinearColor(0.f, 0.f, 0.f, 0.85f);
		return Info;
	}

	UCommonTextBlock* Text(UWidgetTree& Tree, const FString& Value, int32 Size, const FLinearColor& Color, bool bBold)
	{
		UCommonTextBlock* Block = Tree.ConstructWidget<UCommonTextBlock>(UCommonTextBlock::StaticClass());
		Block->SetFont(Font(Size, bBold));
		Block->SetColorAndOpacity(FSlateColor(Color));
		Block->SetText(FText::FromString(Value));
		return Block;
	}

	void SetText(UCommonTextBlock* Block, const FString& Value)
	{
		if (Block && !Block->GetText().ToString().Equals(Value, ESearchCase::CaseSensitive))
		{
			Block->SetText(FText::FromString(Value));
		}
	}

	UBorder* Box(UWidgetTree& Tree, const FLinearColor& Color, const FMargin& Padding)
	{
		UBorder* Border = Tree.ConstructWidget<UBorder>(UBorder::StaticClass());
		Border->SetBrushColor(Color);
		Border->SetPadding(Padding);
		return Border;
	}

	USizeBox* Sized(UWidgetTree& Tree, UWidget* Content, float Width, float Height)
	{
		USizeBox* Box = Tree.ConstructWidget<USizeBox>(USizeBox::StaticClass());
		if (Width > 0.f)
		{
			Box->SetWidthOverride(Width);
		}
		if (Height > 0.f)
		{
			Box->SetHeightOverride(Height);
		}
		if (Content)
		{
			Box->SetContent(Content);
		}
		return Box;
	}

	UCanvasPanelSlot* Place(UCanvasPanel* Canvas, UWidget* Widget, const FAnchors& Anchors, const FVector2D& Alignment, const FVector2D& Position)
	{
		UCanvasPanelSlot* Slot = Canvas->AddChildToCanvas(Widget);
		Slot->SetAnchors(Anchors);
		Slot->SetAlignment(Alignment);
		Slot->SetPosition(Position);
		Slot->SetAutoSize(true);
		return Slot;
	}

	FString FormatTime(int32 Seconds)
	{
		Seconds = FMath::Max(0, Seconds);
		return FString::Printf(TEXT("%d:%02d"), Seconds / 60, Seconds % 60);
	}
}
