#include "GameNotificationWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Fonts/SlateFontInfo.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "TimerManager.h"
#include "Engine/World.h"

TSharedRef<SWidget> UGameNotificationWidget::RebuildWidget()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, UWidgetTree::StaticClass());
	}

	RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
	WidgetTree->RootWidget = RootCanvas;

	// Noticiation Box
	UHorizontalBox* HBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HBox"));
	UCanvasPanelSlot* CanvasSlot = RootCanvas->AddChildToCanvas(HBox);
	CanvasSlot->SetAnchors(FAnchors(0.f, 1.f, 1.f, 1.f));
	CanvasSlot->SetAlignment(FVector2D(0.5f, 1.f));
	CanvasSlot->SetPosition(FVector2D(0.f, -100.f));
	CanvasSlot->SetSize(FVector2D(0.f, 80.f));
	CanvasSlot->SetZOrder(150);

	// Left Spacer
	USizeBox* LeftSpacer = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("LeftSpacer"));
	LeftSpacer->SetWidthOverride(0.f);
	UHorizontalBoxSlot* LeftSlot = HBox->AddChildToHorizontalBox(LeftSpacer);
	LeftSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	// Background
	BackgroundBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Background"));
	const FVector2D BrushSize(1.f, 40.f);
	FSlateRoundedBoxBrush RoundedBrush(FLinearColor(0.f, 0.f, 0.f, 0.82f), BrushSize);
	BackgroundBorder->SetBrush(RoundedBrush);
	BackgroundBorder->SetPadding(FMargin(20.f, 12.f));
	UHorizontalBoxSlot* BorderSlot = HBox->AddChildToHorizontalBox(BackgroundBorder);
	BorderSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
	BorderSlot->SetHorizontalAlignment(HAlign_Center);
	BorderSlot->SetVerticalAlignment(VAlign_Center);

	// Text
	MessageText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("MessageText"));
	MessageText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	FSlateFontInfo MsgFont = MessageText->GetFont();
	MsgFont.Size = 20;
	MessageText->SetFont(MsgFont);
	MessageText->SetJustification(ETextJustify::Center);
	MessageText->SetAutoWrapText(false);
	BackgroundBorder->AddChild(MessageText);

	// Right Spacer
	USizeBox* RightSpacer = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("RightSpacer"));
	RightSpacer->SetWidthOverride(0.f);
	UHorizontalBoxSlot* RightSlot = HBox->AddChildToHorizontalBox(RightSpacer);
	RightSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	return Super::RebuildWidget();
}

void UGameNotificationWidget::Show(const FText& InText, float DisplayDuration)
{
	UWorld* World = GetWorld();
	if (World)
	{
		World->GetTimerManager().ClearTimer(DisplayTimerHandle);
	}

	if (!IsInViewport())
	{
		AddToViewport(150);
		TakeWidget();
	}
	if (MessageText)
	{
		MessageText->SetText(InText);
	}
	SetVisibility(ESlateVisibility::HitTestInvisible);

	if (World && DisplayDuration > 0.f)
	{
		World->GetTimerManager().SetTimer(DisplayTimerHandle, this, &UGameNotificationWidget::OnDisplayTimerElapsed, DisplayDuration, false);
	}
}

void UGameNotificationWidget::TextBuffer()
{
	if (MessageText)
	{
		MessageText->SetText(FText::FromString(TEXT(" ")));
	}
}

void UGameNotificationWidget::OnDisplayTimerElapsed()
{
	Hide();
}

void UGameNotificationWidget::Hide()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DisplayTimerHandle);
	}
	SetVisibility(ESlateVisibility::Hidden);
}

void UGameNotificationWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DisplayTimerHandle);
	}
	Super::NativeDestruct();
}
