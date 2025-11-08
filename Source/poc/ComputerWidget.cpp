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
#include "Components/EditableTextBox.h"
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
    if (CheckAnswerButton) { CheckAnswerButton->OnClicked.AddDynamic(this, &UComputerWidget::OnCheckAnswerClicked); }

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

    // Add the check answer button
    UHorizontalBox* BottomBar = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("BottomBar"));
    {
        UVerticalBoxSlot* VSlot = VBox->AddChildToVerticalBox(BottomBar);
        VSlot->SetPadding(FMargin(0.f, 12.f, 0.f, 0.f));
    }

    CheckAnswerButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("CheckAnswerButton"));
    {
        UHorizontalBoxSlot* HSlot = BottomBar->AddChildToHorizontalBox(CheckAnswerButton);
        HSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
        CheckAnswerButton->SetBackgroundColor(FLinearColor(0.2f, 0.8f, 0.3f, 1.f));

        UTextBlock* CheckLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("CheckLabel"));
        CheckLabel->SetText(FText::FromString(TEXT("Check Answer")));
        FSlateFontInfo Font = CheckLabel->GetFont(); Font.Size = 24; CheckLabel->SetFont(Font);
        CheckLabel->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
        CheckLabel->SetJustification(ETextJustify::Center);
        CheckAnswerButton->AddChild(CheckLabel);
    }

    FeedbackText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("FeedbackText"));
    {
        UHorizontalBoxSlot* HSlot = BottomBar->AddChildToHorizontalBox(FeedbackText);
        HSlot->SetPadding(FMargin(16.f, 0.f, 0.f, 0.f));
        HSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        FeedbackText->SetText(FText::FromString(TEXT("")));
        FSlateFontInfo Font = FeedbackText->GetFont(); Font.Size = 28; FeedbackText->SetFont(Font);
        FeedbackText->SetColorAndOpacity(ColorLight);
        FeedbackText->SetJustification(ETextJustify::Left);
    }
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
    if (!FileBodyText) return;
    
    // Clear previous answer boxes and feedback
    AnswerBoxes.Empty();
    if (FeedbackText) FeedbackText->SetText(FText::FromString(TEXT("")));
    
    if (CodeScroll)
    {
        CodeScroll->ClearChildren();
    }

    if (FileToShow == EComputerFile::SumCpp)
    {
        if (FileTitleText) FileTitleText->SetText(FText::FromString(TEXT("sum.cpp")));
        
        // Create vertical box for code lines
        UVerticalBox* CodeVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("CodeVBox"));
        CodeScroll->AddChild(CodeVBox);
        
        // Add code lines with embedded answer box
        AddCodeLine(CodeVBox, TEXT("#include <bits/stdc++.h>"));
        AddCodeLine(CodeVBox, TEXT("using namespace std;\n"));
        AddCodeLine(CodeVBox, TEXT("int main() {"));
        AddCodeLine(CodeVBox, TEXT("\tint x = 3;"));
        AddCodeLine(CodeVBox, TEXT("\tint y = 7;\n"));
        
        // Line with answer box
        UHorizontalBox* AnswerLine = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
        CodeVBox->AddChildToVerticalBox(AnswerLine);
        
        AddCodeSegment(AnswerLine, TEXT("\tint answer = "));
        UEditableTextBox* AnswerBox = AddAnswerBox(AnswerLine);
        AnswerBoxes.Add(AnswerBox);
        AddCodeSegment(AnswerLine, TEXT(";"));
        
        AddCodeLine(CodeVBox, TEXT("\n\treturn 0;"));
        AddCodeLine(CodeVBox, TEXT("}"));
    }
    else if (FileToShow == EComputerFile::FibCpp)
    {
        if (FileTitleText) FileTitleText->SetText(FText::FromString(TEXT("fib.cpp")));
        
        UVerticalBox* CodeVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("CodeVBox"));
        CodeScroll->AddChild(CodeVBox);
        
        AddCodeLine(CodeVBox, TEXT("#include <bits/stdc++.h>"));
        AddCodeLine(CodeVBox, TEXT("using namespace std;\n"));
        AddCodeLine(CodeVBox, TEXT("int fib(int n) {"));
        AddCodeLine(CodeVBox, TEXT("\tif (n<=1) return n;"));
        
        // First answer line
        UHorizontalBox* ReturnLine = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
        CodeVBox->AddChildToVerticalBox(ReturnLine);
        AddCodeSegment(ReturnLine, TEXT("\treturn "));
        UEditableTextBox* ReturnBox = AddAnswerBox(ReturnLine);
        AnswerBoxes.Add(ReturnBox);
        AddCodeSegment(ReturnLine, TEXT(";"));
        
        AddCodeLine(CodeVBox, TEXT("}\n"));
        AddCodeLine(CodeVBox, TEXT("int main() {"));
        
        // Second answer line
        UHorizontalBox* NLine = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
        CodeVBox->AddChildToVerticalBox(NLine);
        AddCodeSegment(NLine, TEXT("\tint n = "));
        UEditableTextBox* NBox = AddAnswerBox(NLine);
        AnswerBoxes.Add(NBox);
        AddCodeSegment(NLine, TEXT(";"));
        
        AddCodeLine(CodeVBox, TEXT("\tcout << fib(n);"));
        AddCodeLine(CodeVBox, TEXT("\treturn 0;"));
        AddCodeLine(CodeVBox, TEXT("}"));
    }
}


// Changed TEXT -> AddCodeLine for function calling and more control over text
void UComputerWidget::AddCodeLine(UVerticalBox* Parent, const FString& Code)
{
    UTextBlock* Line = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
    Line->SetText(FText::FromString(Code));
    Line->SetAutoWrapText(false);
    FSlateFontInfo Font = Line->GetFont();
    Font.Size = 24;
    Line->SetFont(Font);
    Line->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
    Parent->AddChildToVerticalBox(Line);
}

// Similar to above but allows the text box to be inserted withen same line
void UComputerWidget::AddCodeSegment(UHorizontalBox* Parent, const FString& Code)
{
    UTextBlock* Segment = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
    Segment->SetText(FText::FromString(Code));
    Segment->SetAutoWrapText(false);
    FSlateFontInfo Font = Segment->GetFont();
    Font.Size = 24;
    Segment->SetFont(Font);
    Segment->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
    
    UHorizontalBoxSlot* HSlot = Parent->AddChildToHorizontalBox(Segment);
    HSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
}

// Sets up the blank fillable box
UEditableTextBox* UComputerWidget::AddAnswerBox(UHorizontalBox* Parent)
{
    UEditableTextBox* AnswerBox = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass());
    
    AnswerBox->SetHintText(FText::FromString(TEXT("???")));
    AnswerBox->SetJustification(ETextJustify::Center);
    
    UHorizontalBoxSlot* HSlot = Parent->AddChildToHorizontalBox(AnswerBox);
    HSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
    
    HSlot->SetPadding(FMargin(0.f));
    
    USizeBox* SizeWrapper = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
    SizeWrapper->SetMinDesiredWidth(150.f);
    
    Parent->RemoveChild(AnswerBox);
    SizeWrapper->AddChild(AnswerBox);
    Parent->AddChild(SizeWrapper);
    
    return AnswerBox;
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

// On button click check answer
void UComputerWidget::OnCheckAnswerClicked()
{
    bool bCorrect = ValidateAnswers();
    ShowFeedback(bCorrect);
}

// Validate the answer put in box
bool UComputerWidget::ValidateAnswers()
{
    if (CurrentFile == EComputerFile::SumCpp)
    {
        if (AnswerBoxes.Num() > 0 && AnswerBoxes[0])
        {
            FString UserAnswer = AnswerBoxes[0]->GetText().ToString().TrimStartAndEnd();
            UserAnswer = UserAnswer.Replace(TEXT(" "), TEXT("")); // Remove spaces so spaces don't matter
            
            return (UserAnswer.Equals(TEXT("x+y"), ESearchCase::IgnoreCase) || 
                    UserAnswer.Equals(TEXT("y+x"), ESearchCase::IgnoreCase));
        }
    }
    else if (CurrentFile == EComputerFile::FibCpp)
    {
        
        if (AnswerBoxes.Num() >= 2 && AnswerBoxes[0] && AnswerBoxes[1])
        {
            FString Answer1 = AnswerBoxes[0]->GetText().ToString().TrimStartAndEnd();
            Answer1 = Answer1.Replace(TEXT(" "), TEXT(""));
            
            FString Answer2 = AnswerBoxes[1]->GetText().ToString().TrimStartAndEnd();
            
            bool bFirstCorrect = (Answer1.Equals(TEXT("fib(n-1)+fib(n-2)"), ESearchCase::IgnoreCase) ||
                                 Answer1.Equals(TEXT("fib(n-2)+fib(n-1)"), ESearchCase::IgnoreCase));
            
            bool bSecondCorrect = Answer2.IsNumeric() && FCString::Atoi(*Answer2) > 0;
            
            return bFirstCorrect && bSecondCorrect;
        }
    }
    
    return false;
}

// The text that says correct/incorrect answer, just using an asic character for the checkmark and X
void UComputerWidget::ShowFeedback(bool bCorrect)
{
    if (!FeedbackText) return;
    
    if (bCorrect)
    {
        FeedbackText->SetText(FText::FromString(TEXT("✓ Correct!")));
        FeedbackText->SetColorAndOpacity(FLinearColor(0.2f, 1.f, 0.3f, 1.f)); // Green
    }
    else
    {
        FeedbackText->SetText(FText::FromString(TEXT("✗ Incorrect. Try again!")));
        FeedbackText->SetColorAndOpacity(FLinearColor(1.f, 0.3f, 0.3f, 1.f)); // Red
    }
}