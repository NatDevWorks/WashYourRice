// InventoryRowWidget.cpp
#include "InventoryRowWidget.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Blueprint/WidgetTree.h"

void UInventoryRowWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// If created purely from C++ (no BP), build the button + label
	if (!RowButton)
	{
		RowButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("RowButton"));
		if (!Label)
		{
			Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Label"));
		}
		RowButton->SetContent(Label);

		if (!WidgetTree->RootWidget)
		{
			WidgetTree->RootWidget = RowButton;
		}
	}

	if (RowButton)
	{
		RowButton->OnClicked.AddDynamic(this, &UInventoryRowWidget::HandleClick);
	}

	RefreshLabel();
}

void UInventoryRowWidget::Init(FName InItemId, int32 InCount)
{
	ItemId = InItemId;
	Count  = InCount;
	RefreshLabel();
}

void UInventoryRowWidget::HandleClick()
{
	OnRowClicked.Broadcast(ItemId);
}

void UInventoryRowWidget::RefreshLabel()
{
	if (Label)
	{
		Label->SetText(FText::FromString(FString::Printf(TEXT("%s  x%d"), *ItemId.ToString(), Count)));
	}
}
