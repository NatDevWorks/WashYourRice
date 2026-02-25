#include "JumpscareWidget.h"



/* #include "poc/JumpscareWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Fonts/SlateFontInfo.h"

UJumpscareWidget::UJumpscareWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// no-op
}

TSharedRef<SWidget> UJumpscareWidget::RebuildWidget()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, UWidgetTree::StaticClass());
	}

	RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
	WidgetTree->RootWidget = RootCanvas;

	MessageTextBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("JumpscareText"));
	MessageTextBlock->SetJustification(ETextJustify::Center);
	MessageTextBlock->SetAutoWrapText(false);
	MessageTextBlock->SetColorAndOpacity(FSlateColor(FLinearColor::White));

	FSlateFontInfo FontInfo = MessageTextBlock->GetFont();
	FontInfo.Size = FontSize;
	FontInfo.OutlineSettings.OutlineSize = 4;
	FontInfo.OutlineSettings.OutlineColor = FLinearColor::Black;
	MessageTextBlock->SetFont(FontInfo);

	const FText UseText = CurrentMessage.IsEmpty() ? DefaultMessage : CurrentMessage;
	MessageTextBlock->SetText(UseText);

	UCanvasPanelSlot* CanvasSlot = RootCanvas->AddChildToCanvas(MessageTextBlock);
	if (CanvasSlot)
	{
		CanvasSlot->SetAutoSize(true);
		CanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		CanvasSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
		CanvasSlot->SetPosition(FVector2D(0.f, 0.f));
		CanvasSlot->SetZOrder(9999);
	}

	return Super::RebuildWidget();
}

void UJumpscareWidget::NativeDestruct()
{
	RootCanvas = nullptr;
	MessageTextBlock = nullptr;
	Super::NativeDestruct();
}

void UJumpscareWidget::SetMessage(const FText& InText)
{
	CurrentMessage = InText;
	if (MessageTextBlock)
	{
		MessageTextBlock->SetText(CurrentMessage);
		InvalidateLayoutAndVolatility();
	}
}

void UJumpscareWidget::SetFontSize(int32 InSize)
{
	FontSize = FMath::Max(1, InSize);
	if (MessageTextBlock)
	{
		FSlateFontInfo FontInfo = MessageTextBlock->GetFont();
		FontInfo.Size = FontSize;
		MessageTextBlock->SetFont(FontInfo);
	}
}
*/