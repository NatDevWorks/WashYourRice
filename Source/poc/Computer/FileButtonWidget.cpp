// FileButtonWidget.cpp
#include "FileButtonWidget.h"
#include "ComputerWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"

UFileButtonWidget::UFileButtonWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
}

TSharedRef<SWidget> UFileButtonWidget::RebuildWidget()
{
    if (!WidgetTree)
    {
        WidgetTree = NewObject<UWidgetTree>(this, UWidgetTree::StaticClass());
    }

    OpenButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("OpenButton"));
    WidgetTree->RootWidget = OpenButton;
    OpenButton->SetBackgroundColor(UComputerWidget::Hex(TEXT("698aaf")));

	UHorizontalBox* HBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("FileButtonHBox"));
	OpenButton->AddChild(HBox);

	Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Label"));
	Label->SetJustification(ETextJustify::Center);
	Label->SetColorAndOpacity(UComputerWidget::Hex(TEXT("f1f1f1")));
	{
		FSlateFontInfo Font = Label->GetFont();
		Font.Size = 34;
		Label->SetFont(Font);
	}
	UHorizontalBoxSlot* LabelSlot = HBox->AddChildToHorizontalBox(Label);
	LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	LabelSlot->SetPadding(FMargin(12.f, 0.f, 12.f, 0.f));

	BinaryLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("BinaryLabel"));
	BinaryLabel->SetJustification(ETextJustify::Center);
	BinaryLabel->SetColorAndOpacity(UComputerWidget::Hex(TEXT("f1f1f1")));
	{
		FSlateFontInfo Font = BinaryLabel->GetFont();
		Font.Size = 28;
		BinaryLabel->SetFont(Font);
	}
	UHorizontalBoxSlot* BinSlot = HBox->AddChildToHorizontalBox(BinaryLabel);
	BinSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
	BinSlot->SetPadding(FMargin(0.f, 0.f, 12.f, 0.f));

    return Super::RebuildWidget();
}

void UFileButtonWidget::NativeConstruct()
{
    Super::NativeConstruct();

    if (OpenButton)
    {
        OpenButton->OnClicked.AddDynamic(this, &UFileButtonWidget::HandleClick);
    }
    
    if (Label && FileType != EComputerFile::None && Owner)
    {
        Label->SetText(FText::FromString(Owner->GetFileName(FileType)));
    }
	if (BinaryLabel)
	{
		BinaryLabel->SetText(BinaryCode.IsEmpty() ? FText::GetEmpty() : FText::FromString(BinaryCode));
		BinaryLabel->SetVisibility(BinaryCode.IsEmpty() ? ESlateVisibility::Hidden : ESlateVisibility::Visible);
	}
}

void UFileButtonWidget::Setup(EComputerFile InFileType, UComputerWidget* InOwner, const FString& InBinaryCode)
{
    FileType = InFileType;
    Owner = InOwner;
	BinaryCode = InBinaryCode;

    if (Label && Owner)
    {
        Label->SetText(FText::FromString(Owner->GetFileName(FileType)));
    }
	if (BinaryLabel)
	{
		BinaryLabel->SetText(BinaryCode.IsEmpty() ? FText::GetEmpty() : FText::FromString(BinaryCode));
		BinaryLabel->SetVisibility(BinaryCode.IsEmpty() ? ESlateVisibility::Hidden : ESlateVisibility::Visible);
	}
}

// Opens File
void UFileButtonWidget::HandleClick()
{
    if (Owner && FileType != EComputerFile::None)
    {
        Owner->ShowEditor(FileType);
    }
}
