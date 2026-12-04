#include "SeraphScoreboardWidget.h"

#include "SeraphUI.h"
#include "SeraphGameState.h"
#include "SeraphPlayerState.h"
#include "Blueprint/WidgetTree.h"
#include "CommonTextBlock.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

namespace
{
	// Column widths: rank, name, kills, deaths, K/D, ping
	const float ColumnWidths[] = { 60.f, 330.f, 100.f, 100.f, 100.f, 100.f };
}

void USeraphScoreboardWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UWidgetTree& Tree = *WidgetTree;

	// Root: full-screen overlay with the panel in the middle.
	UOverlay* Root = Tree.ConstructWidget<UOverlay>(UOverlay::StaticClass());
	WidgetTree->RootWidget = Root;

	UBorder* Panel = SeraphUI::Box(Tree, SeraphUI::PanelColor, FMargin(32.f, 24.f));
	UOverlaySlot* PanelSlot = Root->AddChildToOverlay(Panel);
	PanelSlot->SetHorizontalAlignment(HAlign_Center);
	PanelSlot->SetVerticalAlignment(VAlign_Center);

	UVerticalBox* Column = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Panel->SetContent(Column);

	Title = SeraphUI::Text(Tree, TEXT("SCOREBOARD"), 34, SeraphUI::AccentColor);
	Subtitle = SeraphUI::Text(Tree, TEXT(""), 16, SeraphUI::MutedColor, false);
	Column->AddChildToVerticalBox(Title);
	Column->AddChildToVerticalBox(Subtitle)->SetPadding(FMargin(0.f, 2.f, 0.f, 18.f));

	Column->AddChildToVerticalBox(MakeRow({ TEXT("#"), TEXT("PLAYER"), TEXT("KILLS"), TEXT("DEATHS"), TEXT("K/D"), TEXT("PING") },
		SeraphUI::MutedColor, FLinearColor::Transparent, nullptr, 14));

	Rows = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Column->AddChildToVerticalBox(Rows);
}

UWidget* USeraphScoreboardWidget::MakeRow(const TArray<FString>& Cells, const FLinearColor& TextColor, const FLinearColor& Background, const FLinearColor* Swatch, int32 FontSize)
{
	UWidgetTree& Tree = *WidgetTree;
	UBorder* RowBox = SeraphUI::Box(Tree, Background, FMargin(10.f, 6.f));
	UHorizontalBox* Line = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	RowBox->SetContent(Line);

	for (int32 Index = 0; Index < Cells.Num() && Index < UE_ARRAY_COUNT(ColumnWidths); ++Index)
	{
		// The player's colour as a little stripe before their name.
		if (Index == 1)
		{
			UBorder* Stripe = SeraphUI::Box(Tree, Swatch ? *Swatch : FLinearColor::Transparent);
			Line->AddChildToHorizontalBox(SeraphUI::Sized(Tree, Stripe, 6.f, 26.f))->SetPadding(FMargin(0.f, 0.f, 10.f, 0.f));
		}

		UCommonTextBlock* Cell = SeraphUI::Text(Tree, Cells[Index], FontSize, TextColor, Index != 1 || FontSize > 14);
		Cell->SetJustification(Index == 1 ? ETextJustify::Left : ETextJustify::Center);
		UHorizontalBoxSlot* CellSlot = Line->AddChildToHorizontalBox(SeraphUI::Sized(Tree, Cell, ColumnWidths[Index]));
		CellSlot->SetVerticalAlignment(VAlign_Center);
	}
	return RowBox;
}

void USeraphScoreboardWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// Only ticks while visible. A few refreshes per second is plenty for a scoreboard.
	RefreshTimer -= InDeltaTime;
	if (RefreshTimer <= 0.f)
	{
		RefreshTimer = 0.25f;
		Refresh();
	}
}

void USeraphScoreboardWidget::Refresh()
{
	const ASeraphGameState* GS = GetWorld() ? GetWorld()->GetGameState<ASeraphGameState>() : nullptr;
	if (!GS || !Rows)
	{
		return;
	}

	if (GS->IsRoundOver())
	{
		SeraphUI::SetText(Title, GS->WinnerName.IsEmpty() ? FString(TEXT("ROUND OVER")) : FString::Printf(TEXT("%s WINS!"), *GS->WinnerName));
		SeraphUI::SetText(Subtitle, TEXT("Next round starting soon..."));
	}
	else
	{
		SeraphUI::SetText(Title, TEXT("SCOREBOARD"));
		SeraphUI::SetText(Subtitle, FString::Printf(TEXT("Free for all  -  first to %d kills  -  %s left"), GS->KillsToWin, *SeraphUI::FormatTime(GS->TimeRemaining)));
	}

	// Rebuilding the rows from scratch is simplest, and cheap for a handful of players.
	Rows->ClearChildren();

	const APlayerState* Me = GetOwningPlayerState();
	const TArray<ASeraphPlayerState*> Players = GS->GetSortedPlayers();
	for (int32 Rank = 0; Rank < Players.Num(); ++Rank)
	{
		const ASeraphPlayerState* Player = Players[Rank];
		const float KD = Player->GetDeaths() > 0 ? float(Player->GetKills()) / Player->GetDeaths() : float(Player->GetKills());
		const FLinearColor Swatch = Player->GetPlayerColor();
		const bool bIsMe = Player == Me;

		UWidget* Row = MakeRow({
			FString::FromInt(Rank + 1),
			Player->GetPlayerName(),
			FString::FromInt(Player->GetKills()),
			FString::FromInt(Player->GetDeaths()),
			FString::Printf(TEXT("%.2f"), KD),
			FString::Printf(TEXT("%d"), FMath::RoundToInt(Player->GetPingInMilliseconds())),
		}, FLinearColor::White, bIsMe ? SeraphUI::HighlightColor : SeraphUI::RowColor, &Swatch, 18);

		Rows->AddChildToVerticalBox(Row)->SetPadding(FMargin(0.f, 2.f));
	}
}
