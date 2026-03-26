// FileButtonWidget.cpp
#include "FileButtonWidget.h"
#include "ComputerWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/WidgetSwitcher.h"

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

    RootSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("RootSizeBox"));
    RootSizeBox->SetWidthOverride(460.f);
    RootSizeBox->SetHeightOverride(96.f);
    WidgetTree->RootWidget = RootSizeBox;

    OpenButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("OpenButton"));
    OpenButton->SetBackgroundColor(UComputerWidget::Hex(TEXT("698aaf")));
    RootSizeBox->AddChild(OpenButton);

    LayoutSwitcher = WidgetTree->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass(), TEXT("LayoutSwitcher"));
    OpenButton->AddChild(LayoutSwitcher);

    WideHBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("WideHBox"));
    LayoutSwitcher->AddChild(WideHBox);

    WideLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("WideLabel"));
    WideLabel->SetJustification(ETextJustify::Center);
    WideLabel->SetColorAndOpacity(UComputerWidget::Hex(TEXT("f1f1f1")));
    {
        FSlateFontInfo Font = WideLabel->GetFont();
        Font.Size = 30;
        WideLabel->SetFont(Font);
    }
    {
        UHorizontalBoxSlot* LabelSlot = WideHBox->AddChildToHorizontalBox(WideLabel);
        LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        LabelSlot->SetPadding(FMargin(18.f, 0.f, 18.f, 0.f));
        LabelSlot->SetVerticalAlignment(VAlign_Center);
    }

    WideBinaryLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("WideBinaryLabel"));
    WideBinaryLabel->SetJustification(ETextJustify::Right);
    WideBinaryLabel->SetColorAndOpacity(UComputerWidget::Hex(TEXT("f1f1f1")));
    {
        FSlateFontInfo Font = WideBinaryLabel->GetFont();
        Font.Size = 24;
        WideBinaryLabel->SetFont(Font);
    }
    {
        UHorizontalBoxSlot* BinSlot = WideHBox->AddChildToHorizontalBox(WideBinaryLabel);
        BinSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
        BinSlot->SetPadding(FMargin(0.f, 0.f, 16.f, 0.f));
        BinSlot->SetVerticalAlignment(VAlign_Center);
    }

    NarrowVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("NarrowVBox"));
    LayoutSwitcher->AddChild(NarrowVBox);

    NarrowLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("NarrowLabel"));
    NarrowLabel->SetJustification(ETextJustify::Center);
    NarrowLabel->SetColorAndOpacity(UComputerWidget::Hex(TEXT("f1f1f1")));
    {
        FSlateFontInfo Font = NarrowLabel->GetFont();
        Font.Size = 28;
        NarrowLabel->SetFont(Font);
    }
    {
        UVerticalBoxSlot* LabelVBoxSlot = NarrowVBox->AddChildToVerticalBox(NarrowLabel);
        LabelVBoxSlot->SetPadding(FMargin(10.f, 8.f, 10.f, 0.f));
        LabelVBoxSlot->SetHorizontalAlignment(HAlign_Fill);
        LabelVBoxSlot->SetVerticalAlignment(VAlign_Center);
    }

    NarrowBinaryLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("NarrowBinaryLabel"));
    NarrowBinaryLabel->SetJustification(ETextJustify::Center);
    NarrowBinaryLabel->SetColorAndOpacity(UComputerWidget::Hex(TEXT("f1f1f1")));
    {
        FSlateFontInfo Font = NarrowBinaryLabel->GetFont();
        Font.Size = 20;
        NarrowBinaryLabel->SetFont(Font);
    }
    {
        UVerticalBoxSlot* BinaryVBoxSlot = NarrowVBox->AddChildToVerticalBox(NarrowBinaryLabel);
        BinaryVBoxSlot->SetPadding(FMargin(10.f, 2.f, 10.f, 8.f));
        BinaryVBoxSlot->SetHorizontalAlignment(HAlign_Fill);
        BinaryVBoxSlot->SetVerticalAlignment(VAlign_Center);
    }

    LayoutSwitcher->SetActiveWidget(WideHBox);

    return Super::RebuildWidget();
}

void UFileButtonWidget::NativeConstruct()
{
    Super::NativeConstruct();

    if (OpenButton)
    {
        OpenButton->OnClicked.AddDynamic(this, &UFileButtonWidget::HandleClick);
    }

    RefreshText();
    SetResponsiveLayout(460.f, 96.f, false);
}

void UFileButtonWidget::RefreshText()
{
    const FString FileName = (FileType != EComputerFile::None && Owner) ? Owner->GetFileName(FileType) : FString();
    const FText FileNameText = FText::FromString(FileName);
    const FText BinaryText = BinaryCode.IsEmpty() ? FText::GetEmpty() : FText::FromString(BinaryCode);
    const ESlateVisibility BinaryVisibility = BinaryCode.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::Visible;

    if (WideLabel)
    {
        WideLabel->SetText(FileNameText);
        WideLabel->SetJustification(BinaryCode.IsEmpty() ? ETextJustify::Center : ETextJustify::Left);
    }
    if (NarrowLabel) NarrowLabel->SetText(FileNameText);
    if (WideBinaryLabel)
    {
        WideBinaryLabel->SetText(BinaryText);
        WideBinaryLabel->SetVisibility(BinaryVisibility);
    }
    if (NarrowBinaryLabel)
    {
        NarrowBinaryLabel->SetText(BinaryText);
        NarrowBinaryLabel->SetVisibility(BinaryVisibility);
    }
}

void UFileButtonWidget::ApplyFontSizes(int32 NameFontSize, int32 BinaryFontSize)
{
    auto ApplyFont = [](UTextBlock* Text, int32 Size)
    {
        if (!Text) return;
        FSlateFontInfo Font = Text->GetFont();
        Font.Size = Size;
        Text->SetFont(Font);
    };

    ApplyFont(WideLabel, NameFontSize);
    ApplyFont(NarrowLabel, FMath::Max(16, NameFontSize - 1));
    ApplyFont(WideBinaryLabel, BinaryFontSize);
    ApplyFont(NarrowBinaryLabel, FMath::Max(14, BinaryFontSize - 1));
}

void UFileButtonWidget::SetResponsiveLayout(float InWidth, float InHeight, bool bStackBinary)
{
    const float Width = FMath::Max(220.f, InWidth);
    const float Height = FMath::Max(70.f, InHeight);

    if (RootSizeBox)
    {
        RootSizeBox->SetWidthOverride(Width);
        RootSizeBox->SetHeightOverride(Height);
    }

    const bool bUseStackedLayout = bStackBinary || Width < 430.f || (!BinaryCode.IsEmpty() && Width < 560.f);
    if (LayoutSwitcher)
    {
        LayoutSwitcher->SetActiveWidget(bUseStackedLayout ? static_cast<UWidget*>(NarrowVBox) : static_cast<UWidget*>(WideHBox));
    }

    const int32 NameFontSize = FMath::Clamp(FMath::RoundToInt(FMath::Min(Width / (bUseStackedLayout ? 15.f : 18.f), Height / (bUseStackedLayout ? 3.0f : 2.8f))), 16, 32);
    const int32 BinaryFontSize = FMath::Clamp(FMath::RoundToInt(FMath::Min(Width / (bUseStackedLayout ? 22.f : 26.f), Height / (bUseStackedLayout ? 4.2f : 3.4f))), 13, 24);
    ApplyFontSizes(NameFontSize, BinaryFontSize);

    RefreshText();
}

void UFileButtonWidget::Setup(EComputerFile InFileType, UComputerWidget* InOwner, const FString& InBinaryCode)
{
    FileType = InFileType;
    Owner = InOwner;
    BinaryCode = InBinaryCode;
    RefreshText();
}

// Opens File
void UFileButtonWidget::HandleClick()
{
    if (Owner && FileType != EComputerFile::None)
    {
        Owner->ShowEditor(FileType);
    }
}
