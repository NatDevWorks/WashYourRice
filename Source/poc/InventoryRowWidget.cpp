#include "InventoryRowWidget.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Blueprint/WidgetTree.h"

void UInventoryRowWidget::NativeConstruct()
{
	Super::NativeConstruct();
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

FText UInventoryRowWidget::MakePrettyItemName(FName InId) const
{
	FString S = InId.ToString();          // "WORKING_RADIO"
	S.ReplaceInline(TEXT("_"), TEXT(" ")); // "WORKING RADIO"
	S.ToLowerInline();                     // "working radio"

	bool bNextUpper = true;
	for (int32 i = 0; i < S.Len(); ++i)
	{
		TCHAR& Ch = S[i];
		if (bNextUpper && FChar::IsLower(Ch))
		{
			Ch = TChar<TCHAR>::ToUpper(Ch);
			bNextUpper = false;
		}
		else if (Ch == TEXT(' '))
		{
			bNextUpper = true;
		}
	}
	
	return FText::FromString(S);
}

void UInventoryRowWidget::RefreshLabel()
{
	if (Label)
	{
		const FText PrettyName = MakePrettyItemName(ItemId);
		const FString Line = FString::Printf(TEXT("%s  x%d"), *PrettyName.ToString(), Count);
		Label->SetText(FText::FromString(Line));
	}
}
