#include "DialogueWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Fonts/SlateFontInfo.h"
#include "TimerManager.h"
#include "Engine/World.h"

TSharedRef<SWidget> UDialogueWidget::RebuildWidget()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, UWidgetTree::StaticClass());
	}

	RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
	WidgetTree->RootWidget = RootCanvas;

	// Dialogue Box
	MessageText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("MessageText"));
	MessageText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	MessageText->SetJustification(ETextJustify::Center);
	MessageText->SetAutoWrapText(false);
	FSlateFontInfo MsgFont = MessageText->GetFont();
	MsgFont.Size = 22;

	// Text
	MsgFont.OutlineSettings.OutlineSize = 2;
	MsgFont.OutlineSettings.OutlineColor = FLinearColor::Black;
	MessageText->SetFont(MsgFont);
	UCanvasPanelSlot* CanvasSlot = RootCanvas->AddChildToCanvas(MessageText);
	CanvasSlot->SetAnchors(FAnchors(0.5f, 1.f, 0.5f, 1.f));
	CanvasSlot->SetAlignment(FVector2D(0.5f, 1.f));
	CanvasSlot->SetPosition(FVector2D(0.f, -100.f));
	CanvasSlot->SetSize(FVector2D(1200.f, 80.f));
	CanvasSlot->SetZOrder(140);

	return Super::RebuildWidget();
}

void UDialogueWidget::Show(const FText& InText, float DisplayDuration, FLinearColor TextColor)
{
	UWorld* World = GetWorld();
	if (World)
	{
		World->GetTimerManager().ClearTimer(DisplayTimerHandle);
	}

	if (!IsInViewport())
	{
		AddToViewport(140);
		TakeWidget();
	}
	if (MessageText)
	{
		MessageText->SetText(InText);
		MessageText->SetColorAndOpacity(FSlateColor(TextColor));
	}
	SetVisibility(ESlateVisibility::HitTestInvisible);

	if (World && DisplayDuration > 0.f)
	{
		World->GetTimerManager().SetTimer(DisplayTimerHandle, this, &UDialogueWidget::OnDisplayTimerElapsed, DisplayDuration, false);
	}
}

void UDialogueWidget::TextBuffer()
{
	if (MessageText)
	{
		MessageText->SetText(FText::FromString(TEXT(" ")));
	}
}

void UDialogueWidget::OnDisplayTimerElapsed()
{
	Hide();
}

void UDialogueWidget::Hide()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DisplayTimerHandle);
	}
	SetVisibility(ESlateVisibility::Hidden);
}

void UDialogueWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DisplayTimerHandle);
	}
	Super::NativeDestruct();
}
