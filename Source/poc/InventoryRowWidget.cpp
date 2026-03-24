#include "InventoryRowWidget.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Blueprint/WidgetTree.h"
#include "Engine/Texture2D.h"

static constexpr float INV_ICON_SIZE = 32.f;

void UInventoryRowWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (!WidgetTree->RootWidget)
	{
		RowButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("RowButton"));
		UHorizontalBox* HBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HBox"));

		// Icon slot
		USizeBox* IconSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("IconSize"));
		IconSize->SetWidthOverride(INV_ICON_SIZE);
		IconSize->SetHeightOverride(INV_ICON_SIZE);
		ItemIcon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("ItemIcon"));
		IconSize->AddChild(ItemIcon);

		// Text slot
		Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Label"));

		UHorizontalBoxSlot* IconSlot = HBox->AddChildToHorizontalBox(IconSize);
		if (IconSlot)
		{
			IconSlot->SetPadding(FMargin(6.f, 2.f));
			IconSlot->SetVerticalAlignment(VAlign_Center);
		}

		UHorizontalBoxSlot* TextSlot = HBox->AddChildToHorizontalBox(Label);
		if (TextSlot)
		{
			TextSlot->SetPadding(FMargin(6.f, 2.f));
			TextSlot->SetVerticalAlignment(VAlign_Center);
		}

		RowButton->SetContent(HBox);

		WidgetTree->RootWidget = RowButton;
	}
	if (RowButton)
	{
		RowButton->OnClicked.AddDynamic(this, &UInventoryRowWidget::HandleClick);
	}

	RefreshLabel();
	RefreshIcon();
}

void UInventoryRowWidget::Init(FName InItemId, int32 InCount, UTexture2D* InIconTexture)
{
	ItemId = InItemId;
	Count  = InCount;
	IconTexture = InIconTexture;
	RefreshLabel();
	RefreshIcon();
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
		Label->SetAutoWrapText(true);
		Label->SetWrapTextAt(320.f);
		Label->SetText(FText::FromString(Line));
	}
}

void UInventoryRowWidget::RefreshIcon()
{
	if (!ItemIcon)
		return;

	if (IconTexture)
	{
		ItemIcon->SetOpacity(1.f);
		ItemIcon->SetBrushFromTexture(IconTexture, true);
	}
	else
	{
		// No icon: hide the image space without breaking layout
		ItemIcon->SetOpacity(0.f);
		ItemIcon->SetBrushFromTexture(nullptr);
	}
}
