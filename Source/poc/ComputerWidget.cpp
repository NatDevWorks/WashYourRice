// ComputerWidget.cpp
#include "ComputerWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/WidgetSwitcher.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/ScrollBox.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Engine.h"
#include "InputCoreTypes.h"
#include "Styling/SlateColor.h"
#include "Fonts/SlateFontInfo.h"

static const int32 Z_OVERLAY = 100;

UComputerWidget::UComputerWidget(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    SetIsFocusable(true);
    SetVisibility(ESlateVisibility::Visible);
    ColorBg = Hex(TEXT("045c8f"));
    ColorPanel = Hex(TEXT("698aaf"));
    ColorLight = Hex(TEXT("f1f1f1"));
    ColorAccent = Hex(TEXT("f0b8b8"));
}

FLinearColor UComputerWidget::Hex(const FString& HexStr)
{
    FColor SRGB = FColor::FromHex(HexStr);
    return FLinearColor(SRGB);
}

TSharedRef<SWidget> UComputerWidget::RebuildWidget()
{
    if (!WidgetTree)
    {
        WidgetTree = NewObject<UWidgetTree>(this, UWidgetTree::StaticClass());
    }

    RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
    WidgetTree->RootWidget = RootCanvas;
    BackgroundImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Background"));
    {
        UCanvasPanelSlot* CanvasSlot = RootCanvas->AddChildToCanvas(BackgroundImage);
        CanvasSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
        CanvasSlot->SetOffsets(FMargin(0.f));
        BackgroundImage->SetColorAndOpacity(FLinearColor(ColorBg.R, ColorBg.G, ColorBg.B, 1.0f));
    }

    ScreenSwitcher = WidgetTree->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass(), TEXT("ScreenSwitcher"));
    {
        UCanvasPanelSlot* CanvasSlot = RootCanvas->AddChildToCanvas(ScreenSwitcher);
        CanvasSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
        CanvasSlot->SetOffsets(FMargin(0.f));
        CanvasSlot->SetZOrder(1);
    }

    BuildHomeScreen();
    BuildEditorScreen();

    return Super::RebuildWidget();
}

void UComputerWidget::NativeConstruct()
{
    Super::NativeConstruct();

    if (OpenSumButton) { OpenSumButton->OnClicked.AddDynamic(this, &UComputerWidget::OnOpenSumClicked); }
    if (OpenFibButton) { OpenFibButton->OnClicked.AddDynamic(this, &UComputerWidget::OnOpenFibClicked); }
    if (ExitButton) { ExitButton->OnClicked.AddDynamic(this, &UComputerWidget::OnExitClicked); }

    ShowHome();

    if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 2.f, FColor::Purple, TEXT("ComputerWidget: constructed"));
}

FReply UComputerWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
    if (InKeyEvent.GetKey() == EKeys::Escape)
    {
        CloseComputer();
        return FReply::Handled();
    }
    return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UComputerWidget::CloseComputer()
{
    RemoveFromParent();

    if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
    {
        FInputModeGameOnly GameOnly;
        PC->SetInputMode(GameOnly);
        PC->bShowMouseCursor = false;
    }
}

void UComputerWidget::BuildHomeScreen()
{
    HomeScreen = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("HomeScreen"));
    ScreenSwitcher->AddChild(HomeScreen);
    OpenSumButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("OpenSumButton"));
    {
        UCanvasPanelSlot* CanvasSlot = HomeScreen->AddChildToCanvas(OpenSumButton);
        CanvasSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
        CanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
        CanvasSlot->SetPosition(FVector2D(0.f, -80.f));
        CanvasSlot->SetSize(FVector2D(380.f, 110.f));
        OpenSumButton->SetBackgroundColor(ColorPanel);

        UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("OpenSumLabel"));
        Label->SetText(FText::FromString(TEXT(" sum.cpp")));
        FSlateFontInfo Font = Label->GetFont(); Font.Size = 34; Label->SetFont(Font);
        Label->SetJustification(ETextJustify::Center);
        Label->SetColorAndOpacity(ColorLight);
        OpenSumButton->AddChild(Label);
    }

    OpenFibButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("OpenFibButton"));
    {
        UCanvasPanelSlot* CanvasSlot = HomeScreen->AddChildToCanvas(OpenFibButton);
        CanvasSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
        CanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
        CanvasSlot->SetPosition(FVector2D(0.f, 80.f));
        CanvasSlot->SetSize(FVector2D(380.f, 110.f));
        OpenFibButton->SetBackgroundColor(ColorPanel);

        UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("OpenFibLabel"));
        Label->SetText(FText::FromString(TEXT("fib.cpp")));
        FSlateFontInfo Font = Label->GetFont(); Font.Size = 34; Label->SetFont(Font);
        Label->SetJustification(ETextJustify::Center);
        Label->SetColorAndOpacity(ColorLight);
        OpenFibButton->AddChild(Label);
    }
}

void UComputerWidget::BuildEditorScreen()
{
    EditorScreen = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("EditorScreen"));
    ScreenSwitcher->AddChild(EditorScreen);
    EditorSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("EditorSizeBox"));
    {
        UCanvasPanelSlot* CanvasSlot = EditorScreen->AddChildToCanvas(EditorSizeBox);
        CanvasSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
        CanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
        CanvasSlot->SetPosition(FVector2D(0.f, 0.f));
        CanvasSlot->SetSize(FVector2D(1000.f, 700.f));

        EditorSizeBox->SetWidthOverride(1000.f);
        EditorSizeBox->SetHeightOverride(700.f);
    }

    EditorPanelBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("EditorPanelBorder"));
    EditorPanelBorder->SetBrushColor(ColorPanel);
    EditorPanelBorder->SetPadding(FMargin(16.f));
    EditorSizeBox->AddChild(EditorPanelBorder);

    UVerticalBox* VBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("EditorVBox"));
    EditorPanelBorder->SetContent(VBox);

    TitleBar = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("TitleBar"));
    {
        UVerticalBoxSlot* VSlot = VBox->AddChildToVerticalBox(TitleBar);
        VSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));
    }

    FileTitleText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("FileTitleText"));
    {
        UHorizontalBoxSlot* HSlot = TitleBar->AddChildToHorizontalBox(FileTitleText);
        HSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        FileTitleText->SetText(FText::FromString(TEXT("")));
        FSlateFontInfo Font = FileTitleText->GetFont(); Font.Size = 30; FileTitleText->SetFont(Font);
        FileTitleText->SetColorAndOpacity(ColorLight);
        FileTitleText->SetJustification(ETextJustify::Left);
    }

    ExitButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("ExitButton"));
    {
        UHorizontalBoxSlot* HSlot = TitleBar->AddChildToHorizontalBox(ExitButton);
        HSlot->SetPadding(FMargin(8.f, 0.f, 0.f, 0.f));
        HSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));

        ExitButton->SetBackgroundColor(ColorAccent);

        UTextBlock* ExitLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ExitLabel"));
        ExitLabel->SetText(FText::FromString(TEXT("Exit")));
        FSlateFontInfo Font = ExitLabel->GetFont(); Font.Size = 24; ExitLabel->SetFont(Font);
        ExitLabel->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
        ExitLabel->SetJustification(ETextJustify::Center);
        ExitButton->AddChild(ExitLabel);
    }

    CodeBgBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("CodeBgBorder"));
    {
        UVerticalBoxSlot* VSlot = VBox->AddChildToVerticalBox(CodeBgBorder);
        VSlot->SetPadding(FMargin(0.f));
        VSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        CodeBgBorder->SetBrushColor(ColorLight);
        CodeBgBorder->SetPadding(FMargin(16.f));
    }

    CodeScroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), TEXT("CodeScroll"));
    CodeBgBorder->SetContent(CodeScroll);

    FileBodyText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("FileBodyText"));
    {
        FileBodyText->SetAutoWrapText(false);
        FSlateFontInfo CodeFont = FileBodyText->GetFont();
        CodeFont.Size = 24;
        FileBodyText->SetFont(CodeFont);
        FileBodyText->SetJustification(ETextJustify::Left);
        FileBodyText->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
    }
    CodeScroll->AddChild(FileBodyText);
}

void UComputerWidget::ShowHome()
{
    if (ScreenSwitcher) { ScreenSwitcher->SetActiveWidgetIndex(0); }
    CurrentFile = EComputerFile::None;
}

void UComputerWidget::ShowEditor(EComputerFile FileToShow)
{
    LoadFile(FileToShow);
    if (ScreenSwitcher) { ScreenSwitcher->SetActiveWidgetIndex(1); }
    CurrentFile = FileToShow;
}

void UComputerWidget::LoadFile(EComputerFile FileToShow)
{
    if (!FileTitleText || !FileBodyText) return;

    if (FileToShow == EComputerFile::SumCpp)
    {
        FileTitleText->SetText(FText::FromString(TEXT("sum.cpp")));
        FileBodyText->SetText(FText::FromString(
            TEXT("#include <bits/stdc++.h>\n")
            TEXT("using namespace std;\n\n")
            TEXT("int main() {\n")
            TEXT("\tint x = 3;\n")
            TEXT("\tint y = 7;\n\n")
            TEXT("\tint answer = _______;\n\n")
            TEXT("\treturn 0;\n")
            TEXT("}\n")
        ));
    }
    else if (FileToShow == EComputerFile::FibCpp)
    {
        FileTitleText->SetText(FText::FromString(TEXT("fib.cpp")));
        FileBodyText->SetText(FText::FromString(
            TEXT("#include <bits/stdc++.h>\n")
            TEXT("using namespace std;\n\n")
            TEXT("int fib(int n) {\n")
            TEXT("\tif (n<=1) return n;\n")
            TEXT("\treturn ______;\n")
            TEXT("}\n\n")
            TEXT("int main() {\n")
            TEXT("\tint n = __;\n")
            TEXT("\tcout << fib(n);\n")
            TEXT("\treturn 0;\n")
            TEXT("}\n")
        ));
    }
}

void UComputerWidget::OnOpenSumClicked()
{
    ShowEditor(EComputerFile::SumCpp);
}

void UComputerWidget::OnOpenFibClicked()
{
    ShowEditor(EComputerFile::FibCpp);
}

void UComputerWidget::OnExitClicked()
{
    ShowHome();
}
