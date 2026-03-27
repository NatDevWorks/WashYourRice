// ComputerWidget_FileContent.cpp
#include "ComputerWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/EditableTextBox.h"
#include "Components/SizeBox.h"
#include "Components/ScaleBox.h"
#include "Components/UniformGridPanel.h"
#include "Components/Image.h"
#include "Components/Border.h"
#include "Components/UniformGridSlot.h"
#include "Styling/CoreStyle.h"

/* sum.cpp layout */
void UComputerWidget::BuildSumCpp(UVerticalBox* CodeVBox, bool bCompleted)
{
    if (FileTitleText) FileTitleText->SetText(FText::FromString(TEXT("sum.cpp")));

    AddCodeLine(CodeVBox, TEXT("#include <bits/stdc++.h>"));
    AddCodeLine(CodeVBox, TEXT("using namespace std;\n"));
    AddCodeLine(CodeVBox, TEXT("int main() {"));
    AddCodeLine(CodeVBox, TEXT("\tint x = 3;"));
    AddCodeLine(CodeVBox, TEXT("\tint y = 7;\n"));

    UHorizontalBox* AnswerLine = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
    CodeVBox->AddChildToVerticalBox(AnswerLine);
    AddCodeSegment(AnswerLine, TEXT("\tint answer = "));
    if (bCompleted)
    {
        AddCorrectAnswerSegment(AnswerLine, TEXT("x+y"));
    }
    else
    {
        UEditableTextBox* AnswerBox = AddAnswerBox(AnswerLine);
        AnswerBoxes.Add(AnswerBox);
    }
    AddCodeSegment(AnswerLine, TEXT(";"));

    AddCodeLine(CodeVBox, TEXT("\n\treturn 0;"));
    AddCodeLine(CodeVBox, TEXT("}"));
}


void UComputerWidget::BuildNight2MusicMemory(UVerticalBox* CodeVBox, bool bCompleted)
{
    static const TCHAR* NoteNames[9] = { TEXT("C"), TEXT("D"), TEXT("E"), TEXT("F"), TEXT("G"), TEXT("A"), TEXT("B"), TEXT("C5"), TEXT("D5") };

    if (FileTitleText)
    {
        FileTitleText->SetText(FText::FromString(TEXT("melody.exe")));
    }

    Night2MusicMemoryGrid = nullptr;
    Night2MusicMemoryButtons.Empty();
    Night2MusicMemoryButtonTexts.Empty();
    Night2MusicMemoryButtonBaseColors.Empty();
    Night2MusicMemoryStatusText = nullptr;
    Night2MusicMemoryInputText = nullptr;
    Night2MusicMemoryReplayButton = nullptr;
    Night2MusicMemoryClearButton = nullptr;
    Night2MusicMemoryBypassInput = nullptr;

    UTextBlock* Intro = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
    Intro->SetText(FText::FromString(TEXT("A corrupted melody keeps repeating. Listen to the six notes, watch the highlighted pad, then replay the pattern.")));
    Intro->SetAutoWrapText(true);
    {
        FSlateFontInfo IntroFont = Intro->GetFont();
        IntroFont.Size = 22;
        Intro->SetFont(IntroFont);
    }
    Intro->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
    {
        UVerticalBoxSlot* IntroSlot = CodeVBox->AddChildToVerticalBox(Intro);
        IntroSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 16.f));
    }

    UHorizontalBox* ContentRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Night2MusicMemoryRow"));
    {
        UVerticalBoxSlot* RowSlot = CodeVBox->AddChildToVerticalBox(ContentRow);
        RowSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 0.f));
    }

    USizeBox* GridWrapper = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("Night2MusicMemoryGridWrapper"));
    GridWrapper->SetWidthOverride(320.f);
    GridWrapper->SetHeightOverride(320.f);
    {
        UHorizontalBoxSlot* GridSlot = ContentRow->AddChildToHorizontalBox(GridWrapper);
        GridSlot->SetPadding(FMargin(0.f, 0.f, 18.f, 0.f));
        GridSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
        GridSlot->SetVerticalAlignment(VAlign_Top);
    }

    Night2MusicMemoryGrid = WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass(), TEXT("Night2MusicMemoryGrid"));
    GridWrapper->AddChild(Night2MusicMemoryGrid);

    for (int32 Index = 0; Index < 9; ++Index)
    {
        UButton* PadButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), *FString::Printf(TEXT("Night2MusicPad%d"), Index));
        const FLinearColor BaseColor(0.75f - (0.05f * (Index / 3)), 0.82f, 0.95f - (0.03f * (Index % 3)), 1.f);
        PadButton->SetBackgroundColor(BaseColor);
        Night2MusicMemoryButtonBaseColors.Add(BaseColor);

        USizeBox* ButtonSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
        ButtonSize->SetWidthOverride(94.f);
        ButtonSize->SetHeightOverride(94.f);

        UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
        Label->SetText(FText::FromString(NoteNames[Index]));
        Label->SetJustification(ETextJustify::Center);
        {
            FSlateFontInfo LabelFont = Label->GetFont();
            LabelFont.Size = 24;
            Label->SetFont(LabelFont);
        }
        Label->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
        ButtonSize->AddChild(Label);
        PadButton->AddChild(ButtonSize);

        switch (Index)
        {
        case 0: PadButton->OnClicked.AddDynamic(this, &UComputerWidget::OnNight2MusicMemoryButton0); break;
        case 1: PadButton->OnClicked.AddDynamic(this, &UComputerWidget::OnNight2MusicMemoryButton1); break;
        case 2: PadButton->OnClicked.AddDynamic(this, &UComputerWidget::OnNight2MusicMemoryButton2); break;
        case 3: PadButton->OnClicked.AddDynamic(this, &UComputerWidget::OnNight2MusicMemoryButton3); break;
        case 4: PadButton->OnClicked.AddDynamic(this, &UComputerWidget::OnNight2MusicMemoryButton4); break;
        case 5: PadButton->OnClicked.AddDynamic(this, &UComputerWidget::OnNight2MusicMemoryButton5); break;
        case 6: PadButton->OnClicked.AddDynamic(this, &UComputerWidget::OnNight2MusicMemoryButton6); break;
        case 7: PadButton->OnClicked.AddDynamic(this, &UComputerWidget::OnNight2MusicMemoryButton7); break;
        case 8: PadButton->OnClicked.AddDynamic(this, &UComputerWidget::OnNight2MusicMemoryButton8); break;
        default: break;
        }

        Night2MusicMemoryButtons.Add(PadButton);
        Night2MusicMemoryButtonTexts.Add(Label);

        if (UUniformGridSlot* ButtonSlot = Night2MusicMemoryGrid->AddChildToUniformGrid(PadButton, Index / 3, Index % 3))
        {
            ButtonSlot->SetHorizontalAlignment(HAlign_Fill);
            ButtonSlot->SetVerticalAlignment(VAlign_Fill);
        }
    }

    UVerticalBox* SidePanel = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Night2MusicMemorySidePanel"));
    {
        UHorizontalBoxSlot* SideSlot = ContentRow->AddChildToHorizontalBox(SidePanel);
        SideSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        SideSlot->SetVerticalAlignment(VAlign_Top);
    }

    Night2MusicMemoryStatusText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Night2MusicMemoryStatusText"));
    Night2MusicMemoryStatusText->SetAutoWrapText(true);
    {
        FSlateFontInfo StatusFont = Night2MusicMemoryStatusText->GetFont();
        StatusFont.Size = 22;
        Night2MusicMemoryStatusText->SetFont(StatusFont);
    }
    Night2MusicMemoryStatusText->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
    {
        UVerticalBoxSlot* StatusSlot = SidePanel->AddChildToVerticalBox(Night2MusicMemoryStatusText);
        StatusSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 14.f));
    }

    Night2MusicMemoryInputText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Night2MusicMemoryInputText"));
    Night2MusicMemoryInputText->SetAutoWrapText(true);
    {
        FSlateFontInfo InputFont = Night2MusicMemoryInputText->GetFont();
        InputFont.Size = 20;
        Night2MusicMemoryInputText->SetFont(InputFont);
    }
    Night2MusicMemoryInputText->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
    {
        UVerticalBoxSlot* InputSlot = SidePanel->AddChildToVerticalBox(Night2MusicMemoryInputText);
        InputSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 18.f));
    }

    Night2MusicMemoryReplayButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("Night2MusicMemoryReplayButton"));
    Night2MusicMemoryReplayButton->SetBackgroundColor(FLinearColor(0.68f, 0.85f, 0.98f, 1.f));
    {
        UTextBlock* ReplayLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
        ReplayLabel->SetText(FText::FromString(TEXT("Play sequence")));
        ReplayLabel->SetJustification(ETextJustify::Center);
        {
            FSlateFontInfo ReplayFont = ReplayLabel->GetFont();
            ReplayFont.Size = 20;
            ReplayLabel->SetFont(ReplayFont);
        }
        ReplayLabel->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
        Night2MusicMemoryReplayButton->AddChild(ReplayLabel);
    }
    Night2MusicMemoryReplayButton->OnClicked.AddDynamic(this, &UComputerWidget::OnNight2MusicMemoryReplayClicked);
    {
        UVerticalBoxSlot* ReplaySlot = SidePanel->AddChildToVerticalBox(Night2MusicMemoryReplayButton);
        ReplaySlot->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
    }

    Night2MusicMemoryClearButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("Night2MusicMemoryClearButton"));
    Night2MusicMemoryClearButton->SetBackgroundColor(FLinearColor(0.85f, 0.82f, 0.73f, 1.f));
    {
        UTextBlock* ClearLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
        ClearLabel->SetText(FText::FromString(TEXT("Clear input")));
        ClearLabel->SetJustification(ETextJustify::Center);
        {
            FSlateFontInfo ClearFont = ClearLabel->GetFont();
            ClearFont.Size = 20;
            ClearLabel->SetFont(ClearFont);
        }
        ClearLabel->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
        Night2MusicMemoryClearButton->AddChild(ClearLabel);
    }
    Night2MusicMemoryClearButton->OnClicked.AddDynamic(this, &UComputerWidget::OnNight2MusicMemoryClearClicked);
    {
        UVerticalBoxSlot* ClearSlot = SidePanel->AddChildToVerticalBox(Night2MusicMemoryClearButton);
        ClearSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 18.f));
    }

    UTextBlock* BypassLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
    BypassLabel->SetText(FText::FromString(TEXT("Optional debug bypass:")));
    BypassLabel->SetAutoWrapText(true);
    {
        FSlateFontInfo BypassFont = BypassLabel->GetFont();
        BypassFont.Size = 18;
        BypassLabel->SetFont(BypassFont);
    }
    BypassLabel->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
    {
        UVerticalBoxSlot* BypassLabelSlot = SidePanel->AddChildToVerticalBox(BypassLabel);
        BypassLabelSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 8.f));
    }

    Night2MusicMemoryBypassInput = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(), TEXT("Night2MusicMemoryBypassInput"));
    Night2MusicMemoryBypassInput->SetHintText(FText::FromString(TEXT("Type BYPASS and press Enter")));
    Night2MusicMemoryBypassInput->OnTextCommitted.AddDynamic(this, &UComputerWidget::OnNight2MusicMemoryBypassCommitted);
    {
        FEditableTextBoxStyle BypassStyle = Night2MusicMemoryBypassInput->WidgetStyle;
        FSlateFontInfo BypassTextFont = BypassStyle.TextStyle.Font;
        BypassTextFont.Size = 18;
        BypassStyle.TextStyle.SetFont(BypassTextFont);
        BypassStyle.TextStyle.SetColorAndOpacity(FSlateColor(ColorAnswerBoxText));
        Night2MusicMemoryBypassInput->WidgetStyle = BypassStyle;
    }
    {
        UVerticalBoxSlot* BypassInputSlot = SidePanel->AddChildToVerticalBox(Night2MusicMemoryBypassInput);
        BypassInputSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 0.f));
    }

    EnsureNight2MusicMemoryStateInitialized();
    UpdateNight2MusicMemoryButtonVisuals();
    RefreshNight2MusicMemoryText();

    if (!bCompleted)
    {
        QueueNight2MusicMemoryInitialPlayback();
    }
}


void UComputerWidget::BuildNight2Riddle(UVerticalBox* CodeVBox, bool bCompleted)
{
    if (FileTitleText)
    {
        FileTitleText->SetText(FText::FromString(TEXT("riddle.txt")));
    }

    UTextBlock* Intro = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
    Intro->SetText(FText::FromString(TEXT("An old text file contains a riddle. Study the image, then answer below.")));
    Intro->SetAutoWrapText(true);
    {
        FSlateFontInfo IntroFont = Intro->GetFont();
        IntroFont.Size = 22;
        Intro->SetFont(IntroFont);
    }
    Intro->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
    {
        UVerticalBoxSlot* IntroSlot = CodeVBox->AddChildToVerticalBox(Intro);
        IntroSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 14.f));
    }

    UScaleBox* ImageScaleBox = WidgetTree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass(), TEXT("Night2RiddleImageScaleBox"));
    ImageScaleBox->SetStretch(EStretch::ScaleToFit);
    ImageScaleBox->SetStretchDirection(EStretchDirection::Both);
    {
        UVerticalBoxSlot* ScaleSlot = CodeVBox->AddChildToVerticalBox(ImageScaleBox);
        ScaleSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 18.f));
        ScaleSlot->SetHorizontalAlignment(HAlign_Center);
    }

    USizeBox* ImageWrapper = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("Night2RiddleImageWrapper"));
    ImageWrapper->SetWidthOverride(640.f);
    ImageWrapper->SetHeightOverride(360.f);
    ImageScaleBox->AddChild(ImageWrapper);

    UBorder* ImageBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Night2RiddleImageBorder"));
    ImageBorder->SetBrushColor(FLinearColor(0.88f, 0.88f, 0.88f, 1.f));
    ImageBorder->SetPadding(FMargin(8.f));
    ImageWrapper->AddChild(ImageBorder);

    if (Night2RiddleImageTexture)
    {
        UImage* RiddleImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Night2RiddleImage"));
        RiddleImage->SetBrushFromTexture(Night2RiddleImageTexture, true);
        RiddleImage->SetColorAndOpacity(FLinearColor::White);
        ImageBorder->SetContent(RiddleImage);
    }
    else
    {
        UTextBlock* Placeholder = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Night2RiddleImagePlaceholder"));
        Placeholder->SetText(FText::FromString(TEXT("Image slot (16:9)\n\nreminder to add texture path in ComputerWidget.cpp\nusing Night2RiddleImageTexture")));
        Placeholder->SetJustification(ETextJustify::Center);
        Placeholder->SetAutoWrapText(true);
        {
            FSlateFontInfo PlaceholderFont = Placeholder->GetFont();
            PlaceholderFont.Size = 20;
            Placeholder->SetFont(PlaceholderFont);
        }
        Placeholder->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
        ImageBorder->SetContent(Placeholder);
    }

    const TArray<FString> RiddleLines = {
        TEXT("\"The man who devised it"),
        TEXT("Does not want it"),
        TEXT("The man who bought it"),
        TEXT("Does not use it"),
        TEXT("The man who used it"),
        TEXT("Does not realize it\"")
    };

    for (const FString& LineText : RiddleLines)
    {
        UTextBlock* Line = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
        Line->SetText(FText::FromString(LineText));
        Line->SetAutoWrapText(true);
        {
            FSlateFontInfo LineFont = Line->GetFont();
            LineFont.Size = 24;
            Line->SetFont(LineFont);
        }
        Line->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
        UVerticalBoxSlot* LineSlot = CodeVBox->AddChildToVerticalBox(Line);
        LineSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 4.f));
    }

    UTextBlock* Prompt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
    Prompt->SetText(FText::FromString(TEXT("\nWhat is the answer?")));
    Prompt->SetAutoWrapText(true);
    {
        FSlateFontInfo PromptFont = Prompt->GetFont();
        PromptFont.Size = 22;
        Prompt->SetFont(PromptFont);
    }
    Prompt->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
    {
        UVerticalBoxSlot* PromptSlot = CodeVBox->AddChildToVerticalBox(Prompt);
        PromptSlot->SetPadding(FMargin(0.f, 12.f, 0.f, 10.f));
    }

    UHorizontalBox* AnswerLine = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Night2RiddleAnswerLine"));
    {
        UVerticalBoxSlot* AnswerLineSlot = CodeVBox->AddChildToVerticalBox(AnswerLine);
        AnswerLineSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 0.f));
    }

    AddCodeSegment(AnswerLine, TEXT("Answer: "));
    if (bCompleted)
    {
        AddCorrectAnswerSegment(AnswerLine, TEXT("coffin"));
    }
    else
    {
        UEditableTextBox* AnswerBox = AddAnswerBox(AnswerLine);
        AnswerBoxes.Add(AnswerBox);
    }
}

void UComputerWidget::BuildNight2TrapHallway(UVerticalBox* CodeVBox, bool bCompleted)
{
    if (FileTitleText)
    {
        FileTitleText->SetText(FText::FromString(TEXT("hallway.exe")));
    }

    UTextBlock* Intro = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
    Intro->SetText(FText::FromString(TEXT("You find yourself in a booby-trapped hallway... Get to the exit door on the right in one run.")));
    Intro->SetAutoWrapText(true);
    {
        FSlateFontInfo IntroFont = Intro->GetFont();
        IntroFont.Size = 22;
        Intro->SetFont(IntroFont);
    }
    Intro->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
    {
        UVerticalBoxSlot* IntroSlot = CodeVBox->AddChildToVerticalBox(Intro);
        IntroSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 14.f));
    }

    Night2TrapHallwayStatusText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Night2TrapHallwayStatusText"));
    Night2TrapHallwayStatusText->SetAutoWrapText(true);
    {
        FSlateFontInfo StatusFont = Night2TrapHallwayStatusText->GetFont();
        StatusFont.Size = 20;
        Night2TrapHallwayStatusText->SetFont(StatusFont);
    }
    Night2TrapHallwayStatusText->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
    {
        UVerticalBoxSlot* StatusSlot = CodeVBox->AddChildToVerticalBox(Night2TrapHallwayStatusText);
        StatusSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 14.f));
    }

    UBorder* RenderBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Night2TrapHallwayRenderBorder"));
    RenderBorder->SetBrushColor(FLinearColor(0.92f, 0.95f, 0.99f, 1.f));
    RenderBorder->SetPadding(FMargin(16.f));
    {
        UVerticalBoxSlot* BorderSlot = CodeVBox->AddChildToVerticalBox(RenderBorder);
        BorderSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
    }

    Night2TrapHallwayRenderText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Night2TrapHallwayRenderText"));
    Night2TrapHallwayRenderText->SetAutoWrapText(false);
    Night2TrapHallwayRenderText->SetLineHeightPercentage(0.95f);
    Night2TrapHallwayRenderText->SetJustification(ETextJustify::Left);
    Night2TrapHallwayRenderText->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
    Night2TrapHallwayRenderText->SetFont(FCoreStyle::GetDefaultFontStyle("Mono", 18));
    RenderBorder->SetContent(Night2TrapHallwayRenderText);

    UTextBlock* Legend = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
    Legend->SetText(FText::FromString(TEXT("@ = you   ^ = active trap   . = hidden trap   > = exit")));
    Legend->SetAutoWrapText(true);
    {
        FSlateFontInfo LegendFont = Legend->GetFont();
        LegendFont.Size = 18;
        Legend->SetFont(LegendFont);
    }
    Legend->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
    {
        UVerticalBoxSlot* LegendSlot = CodeVBox->AddChildToVerticalBox(Legend);
        LegendSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
    }

    Night2TrapHallwayBypassInput = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(), TEXT("Night2TrapHallwayBypassInput"));
    Night2TrapHallwayBypassInput->SetHintText(FText::FromString(TEXT("Optional debug bypass: type BYPASS and press Enter")));
    Night2TrapHallwayBypassInput->OnTextCommitted.AddDynamic(this, &UComputerWidget::OnNight2TrapHallwayBypassCommitted);
    {
        FEditableTextBoxStyle BypassStyle = Night2TrapHallwayBypassInput->WidgetStyle;
        FSlateFontInfo BypassFont = BypassStyle.TextStyle.Font;
        BypassFont.Size = 18;
        BypassStyle.TextStyle.SetFont(BypassFont);
        BypassStyle.TextStyle.SetColorAndOpacity(FSlateColor(ColorAnswerBoxText));
        Night2TrapHallwayBypassInput->WidgetStyle = BypassStyle;
    }
    {
        UVerticalBoxSlot* BypassSlot = CodeVBox->AddChildToVerticalBox(Night2TrapHallwayBypassInput);
        BypassSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 0.f));
    }

    EnsureNight2TrapHallwayStateInitialized();
    RefreshNight2TrapHallwayText();

    if (!bCompleted)
    {
        SetKeyboardFocus();
    }
}

void UComputerWidget::BuildNight2RedLight(UVerticalBox* CodeVBox, bool bCompleted)
{
    if (FileTitleText)
    {
        FileTitleText->SetText(FText::FromString(TEXT("redlight.exe")));
    }

    UTextBlock* Intro = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
    Intro->SetText(FText::FromString(TEXT("Win the game of red light / green light. Press Space to toggle moving on and off, and reach the goal without moving while the light is red.")));
    Intro->SetAutoWrapText(true);
    {
        FSlateFontInfo IntroFont = Intro->GetFont();
        IntroFont.Size = 22;
        Intro->SetFont(IntroFont);
    }
    Intro->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
    {
        UVerticalBoxSlot* IntroSlot = CodeVBox->AddChildToVerticalBox(Intro);
        IntroSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 14.f));
    }

    Night2RedLightStatusText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Night2RedLightStatusText"));
    Night2RedLightStatusText->SetAutoWrapText(true);
    {
        FSlateFontInfo StatusFont = Night2RedLightStatusText->GetFont();
        StatusFont.Size = 20;
        Night2RedLightStatusText->SetFont(StatusFont);
    }
    Night2RedLightStatusText->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
    {
        UVerticalBoxSlot* StatusSlot = CodeVBox->AddChildToVerticalBox(Night2RedLightStatusText);
        StatusSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 14.f));
    }

    UBorder* RenderBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Night2RedLightRenderBorder"));
    RenderBorder->SetBrushColor(FLinearColor(0.92f, 0.95f, 0.99f, 1.f));
    RenderBorder->SetPadding(FMargin(16.f));
    {
        UVerticalBoxSlot* BorderSlot = CodeVBox->AddChildToVerticalBox(RenderBorder);
        BorderSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
    }

    Night2RedLightRenderText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Night2RedLightRenderText"));
    Night2RedLightRenderText->SetAutoWrapText(false);
    Night2RedLightRenderText->SetLineHeightPercentage(0.95f);
    Night2RedLightRenderText->SetJustification(ETextJustify::Left);
    Night2RedLightRenderText->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
    Night2RedLightRenderText->SetFont(FCoreStyle::GetDefaultFontStyle("Mono", 18));
    RenderBorder->SetContent(Night2RedLightRenderText);

    UTextBlock* Legend = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
    Legend->SetText(FText::FromString(TEXT("@ = you   S = start   G = goal   Space = move / stop")));
    Legend->SetAutoWrapText(true);
    {
        FSlateFontInfo LegendFont = Legend->GetFont();
        LegendFont.Size = 18;
        Legend->SetFont(LegendFont);
    }
    Legend->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
    {
        UVerticalBoxSlot* LegendSlot = CodeVBox->AddChildToVerticalBox(Legend);
        LegendSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
    }

    Night2RedLightBypassInput = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(), TEXT("Night2RedLightBypassInput"));
    Night2RedLightBypassInput->SetHintText(FText::FromString(TEXT("Optional debug bypass: type BYPASS and press Enter")));
    Night2RedLightBypassInput->OnTextCommitted.AddDynamic(this, &UComputerWidget::OnNight2RedLightBypassCommitted);
    {
        FEditableTextBoxStyle BypassStyle = Night2RedLightBypassInput->WidgetStyle;
        FSlateFontInfo BypassFont = BypassStyle.TextStyle.Font;
        BypassFont.Size = 18;
        BypassStyle.TextStyle.SetFont(BypassFont);
        BypassStyle.TextStyle.SetColorAndOpacity(FSlateColor(ColorAnswerBoxText));
        Night2RedLightBypassInput->WidgetStyle = BypassStyle;
    }
    {
        UVerticalBoxSlot* BypassSlot = CodeVBox->AddChildToVerticalBox(Night2RedLightBypassInput);
        BypassSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 0.f));
    }

    EnsureNight2RedLightStateInitialized();
    RefreshNight2RedLightText();

    if (!bCompleted)
    {
        SetKeyboardFocus();
    }
}


void UComputerWidget::BuildNight2Wordle(UVerticalBox* CodeVBox, bool bCompleted)
{
    if (FileTitleText)
    {
        FileTitleText->SetText(FText::FromString(TEXT("oracle.exe")));
    }

    Night2WordleStatusText = nullptr;
    Night2WordleGrid = nullptr;
    Night2WordleTileBorders.Empty();
    Night2WordleTileTexts.Empty();
    Night2WordleGuessInput = nullptr;
    Night2WordleBypassInput = nullptr;

    UTextBlock* Intro = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
    Intro->SetText(FText::FromString(TEXT("A corrupted terminal is hiding the final clue. Guess the 5-letter kill-word. Each row marks letters as exact, displaced, or dead until the pattern is recovered.")));
    Intro->SetAutoWrapText(true);
    {
        FSlateFontInfo IntroFont = Intro->GetFont();
        IntroFont.Size = 22;
        Intro->SetFont(IntroFont);
    }
    Intro->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
    {
        UVerticalBoxSlot* IntroSlot = CodeVBox->AddChildToVerticalBox(Intro);
        IntroSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 14.f));
    }

    Night2WordleStatusText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Night2WordleStatusText"));
    Night2WordleStatusText->SetAutoWrapText(true);
    {
        FSlateFontInfo StatusFont = Night2WordleStatusText->GetFont();
        StatusFont.Size = 20;
        Night2WordleStatusText->SetFont(StatusFont);
    }
    Night2WordleStatusText->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
    {
        UVerticalBoxSlot* StatusSlot = CodeVBox->AddChildToVerticalBox(Night2WordleStatusText);
        StatusSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 14.f));
    }

    USizeBox* BoardWrapper = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("Night2WordleBoardWrapper"));
    BoardWrapper->SetWidthOverride(360.f);
    BoardWrapper->SetHeightOverride(420.f);
    {
        UVerticalBoxSlot* BoardSlot = CodeVBox->AddChildToVerticalBox(BoardWrapper);
        BoardSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 16.f));
        BoardSlot->SetHorizontalAlignment(HAlign_Center);
    }

    Night2WordleGrid = WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass(), TEXT("Night2WordleGrid"));
    BoardWrapper->AddChild(Night2WordleGrid);

    for (int32 Row = 0; Row < 6; ++Row)
    {
        for (int32 Col = 0; Col < 5; ++Col)
        {
            UBorder* TileBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), *FString::Printf(TEXT("Night2WordleTileBorder_%d_%d"), Row, Col));
            TileBorder->SetBrushColor(FLinearColor(0.09f, 0.11f, 0.16f, 1.f));
            TileBorder->SetPadding(FMargin(3.f));

            USizeBox* TileSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
            TileSize->SetWidthOverride(62.f);
            TileSize->SetHeightOverride(62.f);

            UTextBlock* TileText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), *FString::Printf(TEXT("Night2WordleTileText_%d_%d"), Row, Col));
            TileText->SetJustification(ETextJustify::Center);
            {
                FSlateFontInfo TileFont = FCoreStyle::GetDefaultFontStyle("Mono", 28);
                TileText->SetFont(TileFont);
            }
            TileText->SetColorAndOpacity(FLinearColor(0.78f, 0.89f, 0.96f, 1.f));
            TileSize->AddChild(TileText);
            TileBorder->SetContent(TileSize);

            Night2WordleTileBorders.Add(TileBorder);
            Night2WordleTileTexts.Add(TileText);

            if (UUniformGridSlot* TileSlot = Night2WordleGrid->AddChildToUniformGrid(TileBorder, Row, Col))
            {
                TileSlot->SetHorizontalAlignment(HAlign_Fill);
                TileSlot->SetVerticalAlignment(VAlign_Fill);
            }
        }
    }

    Night2WordleGuessInput = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(), TEXT("Night2WordleGuessInput"));
    Night2WordleGuessInput->SetHintText(FText::FromString(TEXT("Enter a 5-letter guess and press Enter")));
    Night2WordleGuessInput->OnTextCommitted.AddDynamic(this, &UComputerWidget::OnNight2WordleGuessCommitted);
    {
        FEditableTextBoxStyle GuessStyle = Night2WordleGuessInput->WidgetStyle;
        FSlateFontInfo GuessFont = GuessStyle.TextStyle.Font;
        GuessFont.Size = 22;
        GuessStyle.TextStyle.SetFont(GuessFont);
        GuessStyle.TextStyle.SetColorAndOpacity(FSlateColor(FLinearColor(0.78f, 0.89f, 0.96f, 1.f)));
        GuessStyle.BackgroundImageNormal.TintColor = FSlateColor(FLinearColor(0.10f, 0.13f, 0.18f, 1.f));
        GuessStyle.BackgroundImageHovered.TintColor = FSlateColor(FLinearColor(0.12f, 0.16f, 0.22f, 1.f));
        GuessStyle.BackgroundImageFocused.TintColor = FSlateColor(FLinearColor(0.14f, 0.18f, 0.25f, 1.f));
        Night2WordleGuessInput->WidgetStyle = GuessStyle;
    }
    {
        UVerticalBoxSlot* GuessSlot = CodeVBox->AddChildToVerticalBox(Night2WordleGuessInput);
        GuessSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
    }

    UTextBlock* Legend = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
    Legend->SetText(FText::FromString(TEXT("Crimson = correct spot  Rust = wrong slot   Slate = dead letter")));
    Legend->SetAutoWrapText(true);
    {
        FSlateFontInfo LegendFont = Legend->GetFont();
        LegendFont.Size = 18;
        Legend->SetFont(LegendFont);
    }
    Legend->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
    {
        UVerticalBoxSlot* LegendSlot = CodeVBox->AddChildToVerticalBox(Legend);
        LegendSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
    }

    Night2WordleBypassInput = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(), TEXT("Night2WordleBypassInput"));
    Night2WordleBypassInput->SetHintText(FText::FromString(TEXT("Optional debug bypass: type BYPASS and press Enter")));
    Night2WordleBypassInput->OnTextCommitted.AddDynamic(this, &UComputerWidget::OnNight2WordleBypassCommitted);
    {
        FEditableTextBoxStyle BypassStyle = Night2WordleBypassInput->WidgetStyle;
        FSlateFontInfo BypassFont = BypassStyle.TextStyle.Font;
        BypassFont.Size = 18;
        BypassStyle.TextStyle.SetFont(BypassFont);
        BypassStyle.TextStyle.SetColorAndOpacity(FSlateColor(FLinearColor(0.78f, 0.89f, 0.96f, 1.f)));
        BypassStyle.BackgroundImageNormal.TintColor = FSlateColor(FLinearColor(0.10f, 0.13f, 0.18f, 1.f));
        BypassStyle.BackgroundImageHovered.TintColor = FSlateColor(FLinearColor(0.12f, 0.16f, 0.22f, 1.f));
        BypassStyle.BackgroundImageFocused.TintColor = FSlateColor(FLinearColor(0.14f, 0.18f, 0.25f, 1.f));
        Night2WordleBypassInput->WidgetStyle = BypassStyle;
    }
    {
        UVerticalBoxSlot* BypassSlot = CodeVBox->AddChildToVerticalBox(Night2WordleBypassInput);
        BypassSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 0.f));
    }

    EnsureNight2WordleStateInitialized();
    RefreshNight2WordleBoard();

    if (!bCompleted && Night2WordleGuessInput)
    {
        Night2WordleGuessInput->SetKeyboardFocus();
    }
}

/* helloworld.py layout (tutorial only) */
void UComputerWidget::BuildHelloWorldPy(UVerticalBox* CodeVBox, bool bCompleted)
{
    if (FileTitleText) FileTitleText->SetText(FText::FromString(TEXT("helloworld.py")));

    AddCodeLine(CodeVBox, TEXT("# helloworld.py"));
    AddCodeLine(CodeVBox, TEXT(""));

    UHorizontalBox* PrintLine = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
    CodeVBox->AddChildToVerticalBox(PrintLine);
    AddCodeSegment(PrintLine, TEXT("print(\"hello "));
    if (bCompleted)
    {
        AddCorrectAnswerSegment(PrintLine, TEXT("world"));
    }
    else
    {
        UEditableTextBox* AnswerBox = AddAnswerBox(PrintLine);
        AnswerBoxes.Add(AnswerBox);
    }
    AddCodeSegment(PrintLine, TEXT("\")"));

    AddCodeLine(CodeVBox, TEXT(""));

    UTextBlock* HintText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
    HintText->SetText(FText::FromString(TEXT("Hint: check the file name")));
    FSlateFontInfo HintFont = HintText->GetFont();
    HintFont.Size = 20;
    HintText->SetFont(HintFont);
    HintText->SetColorAndOpacity(FLinearColor(0.9f, 0.9f, 0.5f, 1.f));
    CodeVBox->AddChildToVerticalBox(HintText);
}

/* fib.cpp layout */
void UComputerWidget::BuildFibCpp(UVerticalBox* CodeVBox, bool bCompleted)
{
    if (FileTitleText) FileTitleText->SetText(FText::FromString(TEXT("fib.cpp")));

    AddCodeLine(CodeVBox, TEXT("#include <bits/stdc++.h>"));
    AddCodeLine(CodeVBox, TEXT("using namespace std;\n"));
    AddCodeLine(CodeVBox, TEXT("int fib(int n) {"));
    AddCodeLine(CodeVBox, TEXT("\tif (n<=1) return n;"));

    UHorizontalBox* ReturnLine = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
    CodeVBox->AddChildToVerticalBox(ReturnLine);
    AddCodeSegment(ReturnLine, TEXT("\treturn "));
    if (bCompleted)
    {
        AddCorrectAnswerSegment(ReturnLine, TEXT("fib(n-1)+fib(n-2)"));
    }
    else
    {
        UEditableTextBox* ReturnBox = AddAnswerBox(ReturnLine);
        AnswerBoxes.Add(ReturnBox);
    }
    AddCodeSegment(ReturnLine, TEXT(";"));

    AddCodeLine(CodeVBox, TEXT("}\n"));
    AddCodeLine(CodeVBox, TEXT("int main() {"));

    UHorizontalBox* NLine = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
    CodeVBox->AddChildToVerticalBox(NLine);
    AddCodeSegment(NLine, TEXT("\tint n = "));
    if (bCompleted)
    {
        AddCorrectAnswerSegment(NLine, TEXT("5"));
    }
    else
    {
        UEditableTextBox* NBox = AddAnswerBox(NLine);
        AnswerBoxes.Add(NBox);
    }
    AddCodeSegment(NLine, TEXT(";"));

    AddCodeLine(CodeVBox, TEXT("\tcout << fib(n);"));
    AddCodeLine(CodeVBox, TEXT("\treturn 0;"));
    AddCodeLine(CodeVBox, TEXT("}"));
}

/* Seventeen.c layout - hangman variant: seventeen in binary (10001), one answer box per digit */
void UComputerWidget::BuildSeventeenC(UVerticalBox* CodeVBox, bool bCompleted)
{
    if (FileTitleText) FileTitleText->SetText(FText::FromString(TEXT("Seventeen.c")));

    const int32 AsciiFontSize = 28;
    AddCodeLineWithFontSize(CodeVBox, TEXT("  +---+"), AsciiFontSize);
    AddCodeLineWithFontSize(CodeVBox, TEXT("  |   |"), AsciiFontSize);
    AddCodeLineWithFontSize(CodeVBox, TEXT("  |   O"), AsciiFontSize);
    AddCodeLineWithFontSize(CodeVBox, TEXT("  |  /|\\"), AsciiFontSize);
    AddCodeLineWithFontSize(CodeVBox, TEXT("  |  / \\"), AsciiFontSize);
    AddCodeLineWithFontSize(CodeVBox, TEXT("  +---+"), AsciiFontSize);

    AddCodeLine(CodeVBox, TEXT(""));
    AddCodeLine(CodeVBox, TEXT("Seventeen in binary:"));

    UHorizontalBox* AnswerRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
    CodeVBox->AddChildToVerticalBox(AnswerRow);

    const TCHAR* CorrectDigits[] = { TEXT("1"), TEXT("0"), TEXT("0"), TEXT("0"), TEXT("1") };
    for (int32 i = 0; i < 5; ++i)
    {
        UVerticalBox* BoxColumn = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());

        if (bCompleted)
        {
            UTextBlock* Digit = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
            Digit->SetText(FText::FromString(CorrectDigits[i]));
            Digit->SetJustification(ETextJustify::Center);
            FSlateFontInfo DigitFont = Digit->GetFont();
            DigitFont.Size = 24;
            Digit->SetFont(DigitFont);
            Digit->SetColorAndOpacity(FLinearColor(0.2f, 0.55f, 0.2f, 1.f));
            USizeBox* DigitSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
            DigitSize->SetMinDesiredWidth(60.f);
            DigitSize->AddChild(Digit);
            BoxColumn->AddChildToVerticalBox(DigitSize);
        }
        else
        {
            UEditableTextBox* Box = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass());
            Box->SetHintText(FText::FromString(TEXT("?")));
            Box->SetJustification(ETextJustify::Center);

            FEditableTextBoxStyle Style = Box->WidgetStyle;
            FSlateFontInfo FontInfo = Style.TextStyle.Font;
            FontInfo.Size = 24;
            Style.TextStyle.SetFont(FontInfo);
            Style.TextStyle.SetColorAndOpacity(FSlateColor(ColorAnswerBoxText));
            Box->WidgetStyle = Style;
            Box->OnTextChanged.AddDynamic(this, &UComputerWidget::OnSeventeenBoxTextChanged);

            USizeBox* SizeWrapper = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
            SizeWrapper->SetMinDesiredWidth(60.f);
            SizeWrapper->AddChild(Box);
            BoxColumn->AddChildToVerticalBox(SizeWrapper);

            UTextBlock* FeedbackIcon = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
            FeedbackIcon->SetText(FText::FromString(TEXT("")));
            FeedbackIcon->SetJustification(ETextJustify::Center);
            FSlateFontInfo IconFont = FeedbackIcon->GetFont();
            IconFont.Size = 28;
            FeedbackIcon->SetFont(IconFont);
            FeedbackIcon->SetVisibility(ESlateVisibility::Hidden);
            UVerticalBoxSlot* IconSlot = BoxColumn->AddChildToVerticalBox(FeedbackIcon);
            IconSlot->SetPadding(FMargin(0.f, 4.f, 0.f, 0.f));

            FeedbackIcons.Add(FeedbackIcon);
            AnswerBoxes.Add(Box);
        }

        UHorizontalBoxSlot* ColSlot = AnswerRow->AddChildToHorizontalBox(BoxColumn);
        ColSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
        ColSlot->SetPadding(FMargin(4.f, 0.f, 4.f, 0.f));
    }

    UButton* HintButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("SeventeenHintButton"));
    HintButton->SetBackgroundColor(FLinearColor(0.4f, 0.6f, 0.9f, 1.f));
    UTextBlock* HintLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("HintLabel"));
    HintLabel->SetText(FText::FromString(TEXT("Hint")));
    FSlateFontInfo HintFont = HintLabel->GetFont();
    HintFont.Size = 16;
    HintLabel->SetFont(HintFont);
    HintLabel->SetColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 1.f));
    HintLabel->SetJustification(ETextJustify::Center);
    HintButton->AddChild(HintLabel);
    HintButton->OnClicked.AddDynamic(this, &UComputerWidget::OnSeventeenHintClicked);
    CodeVBox->AddChildToVerticalBox(HintButton);
}

/* prime.cpp layout */
void UComputerWidget::BuildPrimeCpp(UVerticalBox* CodeVBox, bool bCompleted)
{
    if (FileTitleText) FileTitleText->SetText(FText::FromString(TEXT("prime.cpp")));

    AddCodeLine(CodeVBox, TEXT("#include <bits/stdc++.h>"));
    AddCodeLine(CodeVBox, TEXT("using namespace std;\n"));
    AddCodeLine(CodeVBox, TEXT("bool isPrime(int n) {"));
    AddCodeLine(CodeVBox, TEXT("\tif (n <= 1) return false;"));

    UHorizontalBox* ForLine = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
    CodeVBox->AddChildToVerticalBox(ForLine);
    AddCodeSegment(ForLine, TEXT("\tfor (int i=2; i < "));
    if (bCompleted)
    {
        AddCorrectAnswerSegment(ForLine, TEXT("n"));
    }
    else
    {
        UEditableTextBox* Box = AddAnswerBox(ForLine);
        AnswerBoxes.Add(Box);
    }
    AddCodeSegment(ForLine, TEXT("; i++) {"));
    AddCodeLine(CodeVBox, TEXT("\t\tif (n % i == 0) return false;"));
    AddCodeLine(CodeVBox, TEXT("\t}"));
    AddCodeLine(CodeVBox, TEXT("\treturn true;"));
    AddCodeLine(CodeVBox, TEXT("}\n"));
    AddCodeLine(CodeVBox, TEXT("int main() {"));
    AddCodeLine(CodeVBox, TEXT("\tint num = 17;"));
    AddCodeLine(CodeVBox, TEXT("\tif (isPrime(num)) cout << \"Prime\";"));
    AddCodeLine(CodeVBox, TEXT("\telse cout << \"Not Prime\";"));
    AddCodeLine(CodeVBox, TEXT("\treturn 0;"));
    AddCodeLine(CodeVBox, TEXT("}"));
}
