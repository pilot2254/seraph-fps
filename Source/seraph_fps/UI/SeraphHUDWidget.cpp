#include "SeraphHUDWidget.h"

#include "SeraphUI.h"
#include "SeraphCharacter.h"
#include "SeraphGameState.h"
#include "SeraphPlayerController.h"
#include "SeraphPlayerState.h"
#include "SeraphWeaponComponent.h"
#include "Blueprint/WidgetTree.h"
#include "CommonTextBlock.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Input/UIActionBindingHandle.h"

namespace
{
	constexpr double FeedLifetime = 6.0;
	constexpr int32 MaxFeedEntries = 6;
	constexpr double AnnounceDuration = 2.6;
	constexpr double PersonalDuration = 1.6;
	constexpr double HitMarkerDuration = 0.18;

	/** Fade out over the last 0.4 s of a message's life. */
	float FadeFor(double Age, double Duration)
	{
		if (Age < 0.0 || Age > Duration)
		{
			return 0.f;
		}
		return FMath::Clamp(float((Duration - Age) / 0.4), 0.f, 1.f);
	}
}

TOptional<FUIInputConfig> USeraphHUDWidget::GetDesiredInputConfig() const
{
	// Game mode: mouse captured and hidden, input goes to the game.
	return FUIInputConfig(ECommonInputMode::Game, EMouseCaptureMode::CapturePermanently_IncludingInitialMouseDown);
}

void USeraphHUDWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildTree();
}

void USeraphHUDWidget::BuildTree()
{
	UWidgetTree& Tree = *WidgetTree;
	Canvas = Tree.ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	WidgetTree->RootWidget = Canvas;

	const FAnchors Center(0.5f, 0.5f);
	const FAnchors TopLeft(0.f, 0.f);
	const FAnchors TopCenter(0.5f, 0.f);
	const FAnchors TopRight(1.f, 0.f);
	const FAnchors BottomLeft(0.f, 1.f);
	const FAnchors BottomRight(1.f, 1.f);

	// Red full-screen flash when you get hurt. Anchors 0..1 = stretch over the whole canvas.
	DamageFlash = SeraphUI::Box(Tree, FLinearColor(0.8f, 0.f, 0.f, 1.f));
	DamageFlash->SetRenderOpacity(0.f);
	DamageFlash->SetVisibility(ESlateVisibility::HitTestInvisible);
	{
		UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(DamageFlash);
		CanvasSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		CanvasSlot->SetOffsets(FMargin(0.f));
	}

	// Crosshair: four bars that spread apart with weapon spread.
	for (int32 Index = 0; Index < 4; ++Index)
	{
		UBorder* Bar = SeraphUI::Box(Tree, FLinearColor::White);
		UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(Bar);
		CanvasSlot->SetAnchors(Center);
		CanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		CanvasSlot->SetSize(Index < 2 ? FVector2D(10.f, 2.f) : FVector2D(2.f, 10.f));
		CrosshairBars.Add(Bar);
	}

	// Hit marker: an X made of four rotated bars.
	for (int32 Index = 0; Index < 4; ++Index)
	{
		UBorder* Bar = SeraphUI::Box(Tree, FLinearColor::White);
		Bar->SetRenderTransformAngle(45.f + 90.f * Index);
		Bar->SetRenderOpacity(0.f);
		const FVector2D Direction = FVector2D(Index == 0 || Index == 3 ? 1.f : -1.f, Index < 2 ? 1.f : -1.f);
		UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(Bar);
		CanvasSlot->SetAnchors(Center);
		CanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		CanvasSlot->SetSize(FVector2D(12.f, 3.f));
		CanvasSlot->SetPosition(Direction * 11.f);
		HitMarkerBars.Add(Bar);
	}

	// Personal message under the crosshair ("ELIMINATED Bob").
	PersonalText = SeraphUI::Text(Tree, TEXT(""), 20, SeraphUI::AccentColor);
	PersonalText->SetJustification(ETextJustify::Center);
	SeraphUI::Place(Canvas, PersonalText, Center, FVector2D(0.5f, 0.f), FVector2D(0.f, 60.f));

	// Death screen text.
	DeathText = SeraphUI::Text(Tree, TEXT(""), 40, FLinearColor(1.f, 0.3f, 0.25f));
	DeathText->SetJustification(ETextJustify::Center);
	SeraphUI::Place(Canvas, DeathText, Center, FVector2D(0.5f, 0.5f), FVector2D(0.f, -90.f));

	// Health (bottom-left) and ammo (bottom-right), hidden together while dead.
	UCanvasPanel* AliveCanvas = Tree.ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	AliveGroup = AliveCanvas;
	{
		UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(AliveCanvas);
		CanvasSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		CanvasSlot->SetOffsets(FMargin(0.f));
	}
	{
		UVerticalBox* HealthBox = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		HealthText = SeraphUI::Text(Tree, TEXT("100"), 44);
		HealthBox->AddChildToVerticalBox(HealthText);
		HealthBar = Tree.ConstructWidget<UProgressBar>(UProgressBar::StaticClass());
		HealthBar->SetPercent(1.f);
		HealthBox->AddChildToVerticalBox(SeraphUI::Sized(Tree, HealthBar, 280.f, 12.f));
		SeraphUI::Place(AliveCanvas, HealthBox, BottomLeft, FVector2D(0.f, 1.f), FVector2D(40.f, -36.f));
	}
	{
		UVerticalBox* AmmoBox = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		AmmoText = SeraphUI::Text(Tree, TEXT("30"), 44);
		AmmoText->SetJustification(ETextJustify::Right);
		AmmoSubText = SeraphUI::Text(Tree, TEXT("/ 30"), 18, SeraphUI::MutedColor);
		AmmoSubText->SetJustification(ETextJustify::Right);
		AmmoBox->AddChildToVerticalBox(AmmoText)->SetHorizontalAlignment(HAlign_Right);
		AmmoBox->AddChildToVerticalBox(AmmoSubText)->SetHorizontalAlignment(HAlign_Right);
		SeraphUI::Place(AliveCanvas, AmmoBox, BottomRight, FVector2D(1.f, 1.f), FVector2D(-40.f, -36.f));
	}

	// Round clock (top-centre).
	{
		UBorder* ClockPanel = SeraphUI::Box(Tree, SeraphUI::PanelColor, FMargin(22.f, 6.f));
		UVerticalBox* ClockBox = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		TimerText = SeraphUI::Text(Tree, TEXT("5:00"), 30);
		GoalText = SeraphUI::Text(Tree, TEXT(""), 12, SeraphUI::MutedColor);
		ClockBox->AddChildToVerticalBox(TimerText)->SetHorizontalAlignment(HAlign_Center);
		ClockBox->AddChildToVerticalBox(GoalText)->SetHorizontalAlignment(HAlign_Center);
		ClockPanel->SetContent(ClockBox);
		SeraphUI::Place(Canvas, ClockPanel, TopCenter, FVector2D(0.5f, 0.f), FVector2D(0.f, 16.f));
	}

	// Announcement (under the clock).
	AnnounceText = SeraphUI::Text(Tree, TEXT(""), 36, SeraphUI::AccentColor);
	AnnounceText->SetJustification(ETextJustify::Center);
	SeraphUI::Place(Canvas, AnnounceText, TopCenter, FVector2D(0.5f, 0.f), FVector2D(0.f, 120.f));

	// Mini leaderboard (top-left) and kill feed (top-right).
	MiniBoard = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	SeraphUI::Place(Canvas, MiniBoard, TopLeft, FVector2D(0.f, 0.f), FVector2D(24.f, 20.f));

	KillFeed = Tree.ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	SeraphUI::Place(Canvas, KillFeed, TopRight, FVector2D(1.f, 0.f), FVector2D(-24.f, 20.f));
}

void USeraphHUDWidget::NativeDestruct()
{
	if (ASeraphGameState* GS = BoundGameState.Get())
	{
		GS->OnKill.RemoveAll(this);
		GS->OnAnnouncement.RemoveAll(this);
	}
	if (ASeraphPlayerController* PC = GetOwningPlayer<ASeraphPlayerController>())
	{
		PC->OnHitConfirmed.RemoveAll(this);
	}
	Super::NativeDestruct();
}

void USeraphHUDWidget::TryBindEvents()
{
	// The GameState replicates in shortly after joining, so keep trying until it's there.
	if (!BoundGameState.IsValid())
	{
		if (ASeraphGameState* GS = GetWorld()->GetGameState<ASeraphGameState>())
		{
			GS->OnKill.AddUObject(this, &USeraphHUDWidget::HandleKill);
			GS->OnAnnouncement.AddUObject(this, &USeraphHUDWidget::HandleAnnouncement);
			BoundGameState = GS;
		}
	}

	if (!bBoundController)
	{
		if (ASeraphPlayerController* PC = GetOwningPlayer<ASeraphPlayerController>())
		{
			PC->OnHitConfirmed.AddUObject(this, &USeraphHUDWidget::HandleHitConfirmed);
			bBoundController = true;
		}
	}
}

void USeraphHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	Now = GetWorld()->GetTimeSeconds();
	TryBindEvents();

	const ASeraphGameState* GS = BoundGameState.Get();
	const ASeraphCharacter* Character = Cast<ASeraphCharacter>(GetOwningPlayerPawn());
	const bool bAlive = Character && !Character->IsDead();

	// --- Health & ammo ---
	AliveGroup->SetVisibility(bAlive ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (bAlive)
	{
		const float Health = Character->GetHealth();
		const float Fraction = Health / Character->GetMaxHealth();
		SeraphUI::SetText(HealthText, FString::FromInt(FMath::CeilToInt(Health)));
		HealthBar->SetPercent(Fraction);
		const FLinearColor HealthColor = FLinearColor::LerpUsingHSV(FLinearColor(1.f, 0.15f, 0.1f), FLinearColor(0.2f, 1.f, 0.35f), Fraction);
		HealthBar->SetFillColorAndOpacity(HealthColor);
		HealthText->SetColorAndOpacity(FSlateColor(HealthColor));

		// Took damage since last frame? Flash.
		if (LastHealth >= 0.f && Health < LastHealth - 0.5f)
		{
			DamageFlashAlpha = FMath::Min(0.45f, DamageFlashAlpha + (LastHealth - Health) / 100.f);
		}
		LastHealth = Health;

		if (const USeraphWeaponComponent* Weapon = Character->GetWeapon())
		{
			if (Weapon->IsReloading())
			{
				SeraphUI::SetText(AmmoText, TEXT("RELOADING"));
			}
			else
			{
				SeraphUI::SetText(AmmoText, FString::FromInt(Weapon->GetAmmo()));
			}
			const bool bLow = Weapon->GetAmmo() <= Weapon->GetMagazineSize() / 4;
			AmmoText->SetColorAndOpacity(FSlateColor(bLow ? FLinearColor(1.f, 0.35f, 0.25f) : FLinearColor::White));
			SeraphUI::SetText(AmmoSubText, FString::Printf(TEXT("/ %d   [R] reload"), Weapon->GetMagazineSize()));
			UpdateCrosshair(Weapon->GetSpread(), InDeltaTime);
		}
	}
	else
	{
		LastHealth = -1.f;
	}

	for (UBorder* Bar : CrosshairBars)
	{
		Bar->SetRenderOpacity(bAlive ? 0.9f : 0.f);
	}

	DamageFlashAlpha = FMath::Max(0.f, DamageFlashAlpha - InDeltaTime * 0.9f);
	DamageFlash->SetRenderOpacity(DamageFlashAlpha);

	// --- Death message ---
	if (Character && Character->IsDead())
	{
		const FString Cause = bLastDeathWasVoid ? FString(TEXT("YOU FELL INTO THE VOID"))
			: LastKillerName.IsEmpty() ? FString(TEXT("ELIMINATED"))
			: FString::Printf(TEXT("ELIMINATED BY %s"), *LastKillerName);
		SeraphUI::SetText(DeathText, Cause + TEXT("\nrespawning..."));
	}
	else
	{
		SeraphUI::SetText(DeathText, TEXT(""));
	}

	// --- Round clock ---
	if (GS)
	{
		if (GS->IsRoundOver())
		{
			SeraphUI::SetText(TimerText, TEXT("ROUND OVER"));
			SeraphUI::SetText(GoalText, TEXT(""));
		}
		else
		{
			SeraphUI::SetText(TimerText, SeraphUI::FormatTime(GS->TimeRemaining));
			SeraphUI::SetText(GoalText, FString::Printf(TEXT("FIRST TO %d"), GS->KillsToWin));
			TimerText->SetColorAndOpacity(FSlateColor(GS->TimeRemaining <= 30 ? FLinearColor(1.f, 0.35f, 0.25f) : FLinearColor::White));
		}

		MiniBoardTimer -= InDeltaTime;
		if (MiniBoardTimer <= 0.f)
		{
			MiniBoardTimer = 0.25f;
			UpdateMiniBoard(GS);
		}
	}

	// --- Fading messages ---
	AnnounceText->SetRenderOpacity(FadeFor(Now - AnnounceTime, AnnounceDuration));
	PersonalText->SetRenderOpacity(FadeFor(Now - PersonalTime, PersonalDuration));

	const float HitAlpha = (Now - HitMarkerTime) < HitMarkerDuration ? 1.f : 0.f;
	for (UBorder* Bar : HitMarkerBars)
	{
		Bar->SetRenderOpacity(HitAlpha);
		Bar->SetBrushColor(HitMarkerColor);
	}

	// --- Expire old kill feed lines ---
	while (FeedEntries.Num() > 0 && (Now - FeedTimes[0] > FeedLifetime || FeedEntries.Num() > MaxFeedEntries))
	{
		FeedEntries[0]->RemoveFromParent();
		FeedEntries.RemoveAt(0);
		FeedTimes.RemoveAt(0);
	}
}

void USeraphHUDWidget::UpdateCrosshair(float SpreadDegrees, float DeltaTime)
{
	// Rough degrees -> pixels; ease toward the target so it breathes instead of jumping.
	const float TargetGap = 5.f + SpreadDegrees * 7.f;
	CrosshairGap = FMath::FInterpTo(CrosshairGap, TargetGap, DeltaTime, 18.f);
	const float Offset = CrosshairGap + 5.f;

	const FVector2D Positions[] = { FVector2D(-Offset, 0.f), FVector2D(Offset, 0.f), FVector2D(0.f, -Offset), FVector2D(0.f, Offset) };
	for (int32 Index = 0; Index < CrosshairBars.Num(); ++Index)
	{
		if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(CrosshairBars[Index]->Slot))
		{
			CanvasSlot->SetPosition(Positions[Index]);
		}
	}
}

void USeraphHUDWidget::UpdateMiniBoard(const ASeraphGameState* GS)
{
	MiniBoard->ClearChildren();
	UWidgetTree& Tree = *WidgetTree;

	const APlayerState* Me = GetOwningPlayerState();
	const TArray<ASeraphPlayerState*> Players = GS->GetSortedPlayers();
	for (int32 Rank = 0; Rank < Players.Num(); ++Rank)
	{
		const ASeraphPlayerState* Player = Players[Rank];
		const bool bIsMe = Player == Me;
		if (Rank >= 3 && !bIsMe)
		{
			continue; // top 3, plus yourself if you're further down
		}

		UBorder* Row = SeraphUI::Box(Tree, bIsMe ? SeraphUI::HighlightColor : SeraphUI::PanelColor, FMargin(8.f, 3.f));
		UHorizontalBox* Line = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		Row->SetContent(Line);

		Line->AddChildToHorizontalBox(SeraphUI::Sized(Tree, SeraphUI::Text(Tree, FString::Printf(TEXT("%d."), Rank + 1), 15, SeraphUI::MutedColor), 30.f));
		Line->AddChildToHorizontalBox(SeraphUI::Sized(Tree, SeraphUI::Text(Tree, Player->GetPlayerName(), 15, Player->GetPlayerColor()), 190.f));
		UCommonTextBlock* Kills = SeraphUI::Text(Tree, FString::FromInt(Player->GetKills()), 15);
		Kills->SetJustification(ETextJustify::Right);
		Line->AddChildToHorizontalBox(SeraphUI::Sized(Tree, Kills, 40.f));

		MiniBoard->AddChildToVerticalBox(Row)->SetPadding(FMargin(0.f, 1.f));
	}
}

void USeraphHUDWidget::HandleKill(const FSeraphKillInfo& Info)
{
	UWidgetTree& Tree = *WidgetTree;

	// One line: [Killer] > [Victim], or "Victim fell into the void".
	UBorder* Line = SeraphUI::Box(Tree, SeraphUI::PanelColor, FMargin(10.f, 4.f));
	UHorizontalBox* Row = Tree.ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Line->SetContent(Row);

	if (Info.KillerName.IsEmpty())
	{
		Row->AddChildToHorizontalBox(SeraphUI::Text(Tree, Info.VictimName, 16, Info.VictimColor));
		Row->AddChildToHorizontalBox(SeraphUI::Text(Tree, TEXT("  fell into the void"), 16, SeraphUI::MutedColor, false));
	}
	else
	{
		Row->AddChildToHorizontalBox(SeraphUI::Text(Tree, Info.KillerName, 16, Info.KillerColor));
		Row->AddChildToHorizontalBox(SeraphUI::Text(Tree, Info.bHeadshot ? TEXT("  [HEADSHOT]  ") : TEXT("  >  "), 16,
			Info.bHeadshot ? FLinearColor(1.f, 0.3f, 0.25f) : SeraphUI::MutedColor));
		Row->AddChildToHorizontalBox(SeraphUI::Text(Tree, Info.VictimName, 16, Info.VictimColor));
	}

	KillFeed->AddChildToVerticalBox(Line)->SetHorizontalAlignment(HAlign_Right);
	FeedEntries.Add(Line);
	FeedTimes.Add(Now);

	// Was it about me?
	const APlayerState* Me = GetOwningPlayerState();
	const FString MyName = Me ? Me->GetPlayerName() : FString();
	if (Info.VictimName == MyName)
	{
		LastKillerName = Info.KillerName;
		bLastDeathWasVoid = Info.KillerName.IsEmpty();
	}
	else if (Info.KillerName == MyName)
	{
		SeraphUI::SetText(PersonalText, FString::Printf(TEXT("%sELIMINATED %s"), Info.bHeadshot ? TEXT("HEADSHOT!  ") : TEXT(""), *Info.VictimName));
		PersonalTime = Now;
	}
}

void USeraphHUDWidget::HandleAnnouncement(const FString& Text, const FLinearColor& Color)
{
	SeraphUI::SetText(AnnounceText, Text);
	AnnounceText->SetColorAndOpacity(FSlateColor(Color));
	AnnounceTime = Now;
}

void USeraphHUDWidget::HandleHitConfirmed(bool bHeadshot, bool bKill)
{
	HitMarkerTime = Now;
	HitMarkerColor = bKill ? FLinearColor(1.f, 0.2f, 0.15f) : bHeadshot ? SeraphUI::AccentColor : FLinearColor::White;
}
