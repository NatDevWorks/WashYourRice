// FileButtonWidget.cpp
#include "FileButtonWidget.h"
#include "ComputerWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"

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
    
    Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Label"));
    Label->SetJustification(ETextJustify::Center);
    Label->SetColorAndOpacity(UComputerWidget::Hex(TEXT("f1f1f1")));
    FSlateFontInfo Font = Label->GetFont();
    Font.Size = 34;
    Label->SetFont(Font);
    OpenButton->AddChild(Label);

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
}

void UFileButtonWidget::Setup(EComputerFile InFileType, UComputerWidget* InOwner)
{
    FileType = InFileType;
    Owner = InOwner;

    if (Label && Owner)
    {
        Label->SetText(FText::FromString(Owner->GetFileName(FileType)));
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
