#include "poc/UI/PocNoticeWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Border.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "poc/UI/UIResponsiveUtils.h"

void UPocNoticeWidget::SetMessage(const FText& InText, float InSeconds)
{
	MessageText = InText;
	AutoDismissSeconds = InSeconds;

	if (MessageTextBlock)
	{
		MessageTextBlock->SetText(MessageText.IsEmpty() ? FText::FromString(TEXT("...")) : MessageText);
	}

	StartAutoDismiss();
}

TSharedRef<SWidget> UPocNoticeWidget::RebuildWidget()
{
	if (!WidgetTree)
	{
		return Super::RebuildWidget();
	}

	UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
	WidgetTree->RootWidget = RootCanvas;
	
	UBorder* Dim = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("DimBG"));
	Dim->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.65f));
	UCanvasPanelSlot* DimSlot = RootCanvas->AddChildToCanvas(Dim);
	DimSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
	DimSlot->SetOffsets(FMargin(0.f));

	UBorder* Popup = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("PopupBorder"));
	Popup->SetBrushColor(FLinearColor(0.05f, 0.05f, 0.05f, 0.95f));
	Popup->SetPadding(FMargin(24.f));

	UCanvasPanelSlot* PopupSlot = RootCanvas->AddChildToCanvas(Popup);
	PopupSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
	PopupSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	PopupSlot->SetSize(FVector2D(520.f, 200.f));

	UVerticalBox* VBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("PopupVBox"));
	Popup->SetContent(VBox);
	
	MessageTextBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("MessageText"));
	MessageTextBlock->SetText(MessageText.IsEmpty() ? FText::FromString(TEXT("...")) : MessageText);
	MessageTextBlock->SetAutoWrapText(true);
	MessageTextBlock->SetJustification(ETextJustify::Center);
	{
		FSlateFontInfo Font = MessageTextBlock->GetFont();
		Font.Size = 26;
		MessageTextBlock->SetFont(Font);
	}
	MessageTextBlock->SetColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, 1.f));

	if (UVerticalBoxSlot* MsgSlot = VBox->AddChildToVerticalBox(MessageTextBlock))
	{
		MsgSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 18.f));
		MsgSlot->SetHorizontalAlignment(HAlign_Fill);
		MsgSlot->SetVerticalAlignment(VAlign_Fill);
	}

	// OK button
	OkButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("OkButton"));
	OkButton->OnClicked.AddDynamic(this, &UPocNoticeWidget::OnOkClicked);
	OkButton->SetBackgroundColor(FLinearColor(0.9f, 0.9f, 0.9f, 1.f));

	if (UVerticalBoxSlot* OkSlot = VBox->AddChildToVerticalBox(OkButton))
	{
		OkSlot->SetHorizontalAlignment(HAlign_Center);
		OkSlot->SetVerticalAlignment(VAlign_Center);
	}

	UTextBlock* OkLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("OkLabel"));
	OkLabel->SetText(FText::FromString(TEXT("OK")));
	OkLabel->SetJustification(ETextJustify::Center);
	{
		FSlateFontInfo Font = OkLabel->GetFont();
		Font.Size = 22;
		OkLabel->SetFont(Font);
	}
	OkLabel->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
	OkButton->AddChild(OkLabel);

	return Super::RebuildWidget();
}

void UPocNoticeWidget::NativeConstruct()
{
	Super::NativeConstruct();
	PocUIResponsive::ApplyResponsiveWidget(this, FVector2D(1920.f, 1080.f), 0.38f, 1.0f, 0.40f, 220.f, 680.f, 18, true);
	StartAutoDismiss();
}

void UPocNoticeWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	PocUIResponsive::ApplyResponsiveWidget(this, FVector2D(1920.f, 1080.f), 0.38f, 1.0f, 0.40f, 220.f, 680.f, 18);
}

void UPocNoticeWidget::StartAutoDismiss()
{
	if (AutoDismissSeconds <= 0.f)
	{
		return;
	}

	if (UWorld* W = GetWorld())
	{
		W->GetTimerManager().ClearTimer(DismissTimer);
		W->GetTimerManager().SetTimer(DismissTimer, this, &UPocNoticeWidget::Dismiss, AutoDismissSeconds, false);
	}
}

void UPocNoticeWidget::OnOkClicked()
{
	Dismiss();
}

void UPocNoticeWidget::Dismiss()
{
	if (UWorld* W = GetWorld())
	{
		W->GetTimerManager().ClearTimer(DismissTimer);
	}
	RemoveFromParent();
}
