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
#include "Slate/SlateBrushAsset.h"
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

	UHorizontalBox* HBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HBox"));
	NotificationSlot = RootCanvas->AddChildToCanvas(HBox);
	NotificationSlot->SetZOrder(150);

	USizeBox* LeftSpacer = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("LeftSpacer"));
	LeftSpacer->SetWidthOverride(0.f);
	UHorizontalBoxSlot* LeftSlot = HBox->AddChildToHorizontalBox(LeftSpacer);
	LeftSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	BackgroundBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Background"));
	if (NotificationBackgroundBrush && NotificationBackgroundBrush->Brush.GetResourceObject())
	{
		BackgroundBorder->SetBrush(NotificationBackgroundBrush->Brush);
	}
	else
	{
		const FVector2D BrushSize(1.f, 50.f);
		FSlateRoundedBoxBrush RoundedBrush(FLinearColor(0.f, 0.f, 0.f, 0.2f), BrushSize);
		BackgroundBorder->SetBrush(RoundedBrush);
	}
	BackgroundBorder->SetPadding(FMargin(60.f, 16.f));
	UHorizontalBoxSlot* BorderSlot = HBox->AddChildToHorizontalBox(BackgroundBorder);
	BorderSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
	BorderSlot->SetHorizontalAlignment(HAlign_Center);
	BorderSlot->SetVerticalAlignment(VAlign_Center);

	MessageText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("MessageText"));
	MessageText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	MessageText->SetJustification(ETextJustify::Center);
	MessageText->SetAutoWrapText(false);

	FSlateFontInfo MsgFont = MessageText->GetFont();
	MsgFont.Size = NormalFontSize;

	if (NotificationFontObject)
	{
		MsgFont.FontObject = NotificationFontObject;
		MsgFont.TypefaceFontName = NotificationTypeface; // often "Regular"; or leave NAME_None
	}

	MsgFont.OutlineSettings.OutlineSize = 1;
	MsgFont.OutlineSettings.OutlineColor = FLinearColor(0,0,0,0.6f);
	MessageText->SetFont(MsgFont);

	BackgroundBorder->SetContent(MessageText);

	USizeBox* RightSpacer = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("RightSpacer"));
	RightSpacer->SetWidthOverride(0.f);
	UHorizontalBoxSlot* RightSlot = HBox->AddChildToHorizontalBox(RightSpacer);
	RightSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	ApplyBottomLayout();

	return Super::RebuildWidget();
}

void UGameNotificationWidget::ApplyBottomLayout()
{
	if (!NotificationSlot) return;
	NotificationSlot->SetAnchors(FAnchors(0.f, 1.f, 1.f, 1.f));
	NotificationSlot->SetAlignment(FVector2D(0.5f, 1.f));
	NotificationSlot->SetPosition(FVector2D(0.f, -100.f));
	NotificationSlot->SetSize(FVector2D(1200.f, 80.f));

	if (MessageText)
	{
		FSlateFontInfo Font = MessageText->GetFont();
		Font.Size = NormalFontSize;
		Font.TypefaceFontName = (NotificationTypeface != NAME_None) ? NotificationTypeface : FName("Bold");
		if (NotificationFontObject)
		{
			Font.FontObject = NotificationFontObject;
		}
		Font.OutlineSettings.OutlineSize = 1;
		Font.OutlineSettings.OutlineColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.6f);
		MessageText->SetFont(Font);
	}
}

void UGameNotificationWidget::ApplyCenteredLayout()
{
	if (!NotificationSlot) return;
	NotificationSlot->SetAnchors(FAnchors(0.f, 0.5f, 1.f, 0.5f));
	NotificationSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	NotificationSlot->SetPosition(FVector2D(0.f, 0.f));
	NotificationSlot->SetSize(FVector2D(1200.f, 100.f));

	if (MessageText)
	{
		FSlateFontInfo Font = MessageText->GetFont();
		Font.Size = CenteredFontSize;
		Font.TypefaceFontName = (NotificationTypeface != NAME_None) ? NotificationTypeface : FName("Bold");
		if (NotificationFontObject)
		{
			Font.FontObject = NotificationFontObject;
		}
		Font.OutlineSettings.OutlineSize = 2;
		Font.OutlineSettings.OutlineColor = FLinearColor(0.0f, 0.0f, 0.0f, 0.6f);
		MessageText->SetFont(Font);
	}
}

void UGameNotificationWidget::Show(const FText& InText, float DisplayDuration)
{
	if (bIsCurrentlyShowing)
	{
		NotificationQueue.Add({InText, DisplayDuration, false});
		return;
	}
	ShowImmediate(InText, DisplayDuration, false);
}

void UGameNotificationWidget::ShowCentered(const FText& InText, float DisplayDuration)
{
	if (bIsCurrentlyShowing)
	{
		NotificationQueue.Add({InText, DisplayDuration, true});
		return;
	}
	ShowImmediate(InText, DisplayDuration, true);
}

void UGameNotificationWidget::ShowImmediate(const FText& InText, float DisplayDuration, bool bCentered)
{
	UWorld* World = GetWorld();
	if (World)
	{
		World->GetTimerManager().ClearTimer(DisplayTimerHandle);
	}

	if (bCentered)
	{
		ApplyCenteredLayout();
	}
	else
	{
		ApplyBottomLayout();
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
	bIsCurrentlyShowing = true;

	if (World && DisplayDuration > 0.f)
	{
		World->GetTimerManager().SetTimer(
			DisplayTimerHandle, this,
			&UGameNotificationWidget::OnDisplayTimerElapsed,
			DisplayDuration, false
		);
	}
}

void UGameNotificationWidget::AdvanceQueue()
{
	if (NotificationQueue.Num() > 0)
	{
		FPendingNotification Next = NotificationQueue[0];
		NotificationQueue.RemoveAt(0);
		ShowImmediate(Next.Text, Next.Duration, Next.bCentered);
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
	SetVisibility(ESlateVisibility::Hidden);
	bIsCurrentlyShowing = false;
	AdvanceQueue();
}

void UGameNotificationWidget::Hide()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DisplayTimerHandle);
	}
	SetVisibility(ESlateVisibility::Hidden);
	bIsCurrentlyShowing = false;
	AdvanceQueue();
}

void UGameNotificationWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DisplayTimerHandle);
	}
	NotificationQueue.Empty();
	Super::NativeDestruct();
}
